// mscopier: copies a text file line by line using n reader threads and
// n writer threads that share a bounded queue of at most 20 lines.
//
// Synchronisation
//   queueMutex     guards the queue, both file streams and readingDone.
//                  A reader reads a line and pushes it while holding the lock,
//                  and a writer pops a line and writes it while holding the
//                  lock, so lines go through the queue, and into the output
//                  file, in the same order they were read.
//   queueNotEmpty  writers wait on it while the queue is empty;
//                  a reader signals it after every push.
//   queueNotFull   readers wait on it while the queue is full;
//                  a writer signals it after every pop.
//   When the input runs out, the reader that notices sets readingDone and
//   broadcasts both conditions, so every waiting reader and writer wakes up.
//   Readers then exit, and writers exit once the queue is drained.
#include <pthread.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

namespace {

constexpr std::size_t MAX_QUEUE_SIZE = 20;
constexpr long MIN_THREADS = 1;
constexpr long MAX_THREADS = 10;

struct Line {
    std::string text;
    bool endsWithNewline;  // false only for a last line with no trailing '\n'
};

std::queue<Line> sharedQueue;
pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queueNotEmpty = PTHREAD_COND_INITIALIZER;
pthread_cond_t queueNotFull = PTHREAD_COND_INITIALIZER;
bool readingDone = false;

// Marks the input as finished and wakes every thread waiting on the queue.
// Caller must hold queueMutex.
void finishReading() {
    readingDone = true;
    pthread_cond_broadcast(&queueNotEmpty);
    pthread_cond_broadcast(&queueNotFull);
}

void* reader(void* arg) {
    auto* source = static_cast<std::ifstream*>(arg);

    while (true) {
        pthread_mutex_lock(&queueMutex);

        while (sharedQueue.size() >= MAX_QUEUE_SIZE && !readingDone) {
            pthread_cond_wait(&queueNotFull, &queueMutex);
        }

        if (readingDone) {
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        std::string text;
        if (!std::getline(*source, text)) {
            finishReading();
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        // getline sets eof only when the line was not terminated by '\n'
        sharedQueue.push({std::move(text), !source->eof()});
        pthread_cond_signal(&queueNotEmpty);

        pthread_mutex_unlock(&queueMutex);
    }

    return nullptr;
}

void* writer(void* arg) {
    auto* target = static_cast<std::ofstream*>(arg);

    while (true) {
        pthread_mutex_lock(&queueMutex);

        while (sharedQueue.empty() && !readingDone) {
            pthread_cond_wait(&queueNotEmpty, &queueMutex);
        }

        // Input finished and nothing left to write
        if (sharedQueue.empty()) {
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        const Line& line = sharedQueue.front();
        *target << line.text;
        if (line.endsWithNewline) {
            *target << '\n';
        }
        sharedQueue.pop();
        pthread_cond_signal(&queueNotFull);

        pthread_mutex_unlock(&queueMutex);
    }

    return nullptr;
}

bool parseThreadCount(const char* text, int& count) {
    char* end = nullptr;
    errno = 0;
    const long value = std::strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value < MIN_THREADS || value > MAX_THREADS) {
        return false;
    }
    count = static_cast<int>(value);
    return true;
}

// Stops the copy after a thread could not be created: wakes the threads that
// did start so they finish, then waits for them.
void abortAndJoin(std::vector<pthread_t>& started) {
    pthread_mutex_lock(&queueMutex);
    finishReading();
    pthread_mutex_unlock(&queueMutex);
    for (pthread_t thread : started) {
        pthread_join(thread, nullptr);
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <n> <source_file> <destination_file>\n"
                  << "  n: number of reader threads and of writer threads ("
                  << MIN_THREADS << "-" << MAX_THREADS << ")\n";
        return EXIT_FAILURE;
    }

    int numThreads = 0;
    if (!parseThreadCount(argv[1], numThreads)) {
        std::cerr << "n must be a whole number from " << MIN_THREADS << " to " << MAX_THREADS
                  << ", got '" << argv[1] << "'\n";
        return EXIT_FAILURE;
    }

    std::ifstream sourceFile(argv[2], std::ios::binary);
    if (!sourceFile) {
        std::cerr << "Cannot open source file '" << argv[2] << "': " << std::strerror(errno) << '\n';
        return EXIT_FAILURE;
    }

    std::ofstream targetFile(argv[3], std::ios::binary | std::ios::trunc);
    if (!targetFile) {
        std::cerr << "Cannot open destination file '" << argv[3] << "': " << std::strerror(errno) << '\n';
        return EXIT_FAILURE;
    }

    std::vector<pthread_t> threads;
    threads.reserve(2 * static_cast<std::size_t>(numThreads));

    for (int i = 0; i < 2 * numThreads; ++i) {
        const bool isReader = i < numThreads;
        pthread_t thread;
        const int rc = isReader ? pthread_create(&thread, nullptr, reader, &sourceFile)
                                : pthread_create(&thread, nullptr, writer, &targetFile);
        if (rc != 0) {
            std::cerr << "Cannot create " << (isReader ? "reader" : "writer")
                      << " thread: " << std::strerror(rc) << '\n';
            abortAndJoin(threads);
            return EXIT_FAILURE;
        }
        threads.push_back(thread);
    }

    for (pthread_t thread : threads) {
        pthread_join(thread, nullptr);
    }

    if (sourceFile.bad()) {
        std::cerr << "Error reading '" << argv[2] << "'\n";
        return EXIT_FAILURE;
    }
    targetFile.flush();
    if (!targetFile) {
        std::cerr << "Error writing '" << argv[3] << "'\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
