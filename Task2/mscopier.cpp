#include <iostream>
#include <fstream>
#include <queue>
#include <pthread.h>
#include <string>
#include <vector>
#include <cerrno>
#include <cstring>

const int MAX_QUEUE_SIZE = 20;

std::queue<std::pair<int, std::string>> sharedQueue;
pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queueNotEmpty = PTHREAD_COND_INITIALIZER;
pthread_cond_t queueNotFull = PTHREAD_COND_INITIALIZER;

bool isReadingDone = false;

void errorAndExitLog(const std::string& message) {
    std::cerr << message << ": " << strerror(errno) << std::endl;
    exit(EXIT_FAILURE);
}

void* reader(void* arg) {
    std::ifstream* sourceFile = static_cast<std::ifstream*>(arg);
    std::string line;
    
    while (true) {
        pthread_mutex_lock(&queueMutex);

        // Wait until the queue is empty
        while (sharedQueue.size() == MAX_QUEUE_SIZE) {
            pthread_cond_wait(&queueNotFull, &queueMutex);
        }

        if (!std::getline(*sourceFile, line)) {
            isReadingDone = true;
            pthread_cond_broadcast(&queueNotEmpty);
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        sharedQueue.push({sharedQueue.size(), line});

        // If the queue is full, notify the writers
        if (sharedQueue.size() == MAX_QUEUE_SIZE) {
            pthread_cond_broadcast(&queueNotEmpty);
        }

        pthread_mutex_unlock(&queueMutex);
    }

    return nullptr;
}

void* writer(void* arg) {
    std::ofstream* targetFile = static_cast<std::ofstream*>(arg);

    while (true) {
        pthread_mutex_lock(&queueMutex);

        // Wait until the queue is full
        while (sharedQueue.empty() && !isReadingDone) {
            pthread_cond_wait(&queueNotEmpty, &queueMutex);
        }

        if (sharedQueue.empty() && isReadingDone) {
            pthread_mutex_unlock(&queueMutex);
            break;
        }

        auto linePair = sharedQueue.front();
        sharedQueue.pop();
        *targetFile << linePair.second << std::endl;

        // If the queue is empty, notify the readers
        if (sharedQueue.empty()) {
            pthread_cond_signal(&queueNotFull);
        }

        pthread_mutex_unlock(&queueMutex);
    }

    return nullptr;
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <n> <source_file> <destination_file>\n";
        return 1;
    }

    int numThreads = std::stoi(argv[1]);
    std::string sourceFileName = argv[2];
    std::string destFileName = argv[3];

    if (numThreads <= 0 || numThreads > 10) {
        std::cerr << "Number of threads should be between 1 and 10.\n";
        return 1;
    }

    std::ifstream sourceFile(sourceFileName);
    std::ofstream targetFile(destFileName);

    if (!sourceFile.is_open() || !targetFile.is_open()) {
        errorAndExitLog("Error opening file");
    }

    std::vector<pthread_t> readerThreads(numThreads);
    std::vector<pthread_t> writerThreads(numThreads);

    for (int i = 0; i < numThreads; ++i) {
        if (pthread_create(&readerThreads[i], nullptr, reader, &sourceFile) != 0) {
            errorAndExitLog("Error creating reader thread");
        }
    }

    for (int i = 0; i < numThreads; ++i) {
        if (pthread_create(&writerThreads[i], nullptr, writer, &targetFile) != 0) {
            errorAndExitLog("Error creating writer thread");
        }
    }

    for (int i = 0; i < numThreads; ++i) {
        if (pthread_join(readerThreads[i], nullptr) != 0) {
            errorAndExitLog("Error joining reader thread");
        }
    }

    for (int i = 0; i < numThreads; ++i) {
        if (pthread_join(writerThreads[i], nullptr) != 0) {
            errorAndExitLog("Error joining writer thread");
        }
    }

    return 0;
}
