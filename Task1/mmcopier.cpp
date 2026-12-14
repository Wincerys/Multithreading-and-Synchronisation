// mmcopier: copies up to n files from source_dir into destination_dir,
// using one thread per file.
//
// Synchronisation
//   Each thread copies its own file, so the copies share no data and need no
//   locking. The only shared resource is the console: outputMutex stops one
//   thread's progress line from being interleaved with another's.
#include <pthread.h>

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

constexpr long MIN_THREADS = 1;
constexpr long MAX_THREADS = 10;

pthread_mutex_t outputMutex = PTHREAD_MUTEX_INITIALIZER;

struct CopyJob {
    fs::path source;
    fs::path destination;
    bool succeeded = false;
};

void* copyFile(void* arg) {
    auto* job = static_cast<CopyJob*>(arg);

    std::error_code error;
    fs::copy_file(job->source, job->destination, fs::copy_options::overwrite_existing, error);
    job->succeeded = !error;

    pthread_mutex_lock(&outputMutex);
    if (job->succeeded) {
        std::cout << "Copied " << job->source.string() << " to " << job->destination.string() << '\n';
    } else {
        std::cerr << "Failed to copy " << job->source.string() << ": " << error.message() << '\n';
    }
    pthread_mutex_unlock(&outputMutex);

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

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <n> <source_dir> <destination_dir>\n"
                  << "  n: number of files to copy, one thread each ("
                  << MIN_THREADS << "-" << MAX_THREADS << ")\n";
        return EXIT_FAILURE;
    }

    int n = 0;
    if (!parseThreadCount(argv[1], n)) {
        std::cerr << "n must be a whole number from " << MIN_THREADS << " to " << MAX_THREADS
                  << ", got '" << argv[1] << "'\n";
        return EXIT_FAILURE;
    }

    const fs::path sourceDir = argv[2];
    const fs::path destinationDir = argv[3];
    std::error_code error;

    if (!fs::is_directory(sourceDir, error)) {
        std::cerr << "Source directory '" << sourceDir.string() << "' does not exist or is not a directory\n";
        return EXIT_FAILURE;
    }

    fs::create_directories(destinationDir, error);
    if (error) {
        std::cerr << "Cannot create destination directory '" << destinationDir.string()
                  << "': " << error.message() << '\n';
        return EXIT_FAILURE;
    }

    // Regular files only, sorted so the same n files are picked on every run
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(sourceDir, error)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path());
        }
    }
    if (error) {
        std::cerr << "Cannot read source directory '" << sourceDir.string() << "': " << error.message() << '\n';
        return EXIT_FAILURE;
    }
    std::sort(files.begin(), files.end());
    if (files.size() > static_cast<std::size_t>(n)) {
        files.resize(static_cast<std::size_t>(n));
    }

    // Build every job before starting any thread: threads hold pointers into this vector
    std::vector<CopyJob> jobs;
    jobs.reserve(files.size());
    for (const fs::path& file : files) {
        jobs.push_back({file, destinationDir / file.filename(), false});
    }

    std::vector<pthread_t> threads;
    threads.reserve(jobs.size());
    bool allSucceeded = true;

    for (CopyJob& job : jobs) {
        pthread_t thread;
        const int rc = pthread_create(&thread, nullptr, copyFile, &job);
        if (rc != 0) {
            std::cerr << "Cannot create thread for " << job.source.string() << ": " << std::strerror(rc) << '\n';
            allSucceeded = false;
            break;
        }
        threads.push_back(thread);
    }

    for (pthread_t thread : threads) {
        pthread_join(thread, nullptr);
    }

    for (const CopyJob& job : jobs) {
        allSucceeded = allSucceeded && job.succeeded;
    }

    return allSucceeded ? EXIT_SUCCESS : EXIT_FAILURE;
}
