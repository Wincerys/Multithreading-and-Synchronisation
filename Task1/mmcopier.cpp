#include <iostream>
#include <fstream>
#include <pthread.h>
#include <filesystem>
#include <vector>
#include <string>

namespace fs = std::filesystem;

// Structure to hold arguments for each thread
struct ThreadArgs {
    std::string sourceFile;
    std::string destFile;
};

// Function to copy a file (executed by each thread)
void* copyFile(void* args) {
    ThreadArgs* threadArgs = static_cast<ThreadArgs*>(args);
    std::ifstream src(threadArgs->sourceFile, std::ios::binary);
    std::ofstream dest(threadArgs->destFile, std::ios::binary);
    dest << src.rdbuf();
    std::cout << "Copied " << threadArgs->sourceFile << " to " << threadArgs->destFile << "\n";
    return nullptr;
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " n source_dir destination_dir\n";
        return 1;
    }

    int n = std::stoi(argv[1]);
    std::string sourceDir = argv[2];
    std::string destinationDir = argv[3];

    if (!fs::exists(sourceDir) || !fs::is_directory(sourceDir)) {
        std::cerr << "Source directory does not exist or is not a directory.\n";
        return 1;
    }

    if (!fs::exists(destinationDir)) {
        fs::create_directories(destinationDir);
    }

    std::vector<pthread_t> threads(n);
    std::vector<ThreadArgs> threadArgs(n);
    int fileCount = 0;

    for (const auto& entry : fs::directory_iterator(sourceDir)) {
        if (fileCount >= n) break;

        std::string sourceFile = entry.path().string();
        std::string destFile = destinationDir + "/" + entry.path().filename().string();

        threadArgs[fileCount] = {sourceFile, destFile};

        if (pthread_create(&threads[fileCount], nullptr, copyFile, &threadArgs[fileCount]) != 0) {
            std::cerr << "Error creating thread for file " << sourceFile << "\n";
            return 1;
        }

        fileCount++;
    }

    // Join threads
    for (int i = 0; i < fileCount; ++i) {
        pthread_join(threads[i], nullptr);
    }

    return 0;
}
