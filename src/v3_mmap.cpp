#include "CaesarEngine.hpp"
#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

CaesarEngine::CaesarEngine(int key) : shift_key(key), global_index(0) {}

void CaesarEngine::loadFiles(const std::string& path) {
    if (!std::filesystem::exists(path)) return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) job_queue.push_back(entry.path().string());
    }
}

void CaesarEngine::process_file_v3(const std::string& file_path) {
    int fd = open(file_path.c_str(), O_RDWR);
    if (fd < 0) return;
    struct stat sb;
    if (fstat(fd, &sb) == -1 || sb.st_size == 0) { close(fd); return; }

    char* file_data = static_cast<char*>(mmap(nullptr, sb.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (file_data == MAP_FAILED) { close(fd); return; }

    for (size_t i = 0; i < static_cast<size_t>(sb.st_size); ++i) {
        file_data[i] = file_data[i] + static_cast<char>(shift_key);
    }

    msync(file_data, sb.st_size, MS_SYNC);
    munmap(file_data, sb.st_size);
    close(fd);
}

void CaesarEngine::worker_thread_v3() {
    int total_files = job_queue.size();
    while (true) {
        int current_idx = global_index.fetch_add(1);
        if (current_idx >= total_files) break;
        process_file_v3(job_queue[current_idx]);
    }
}

void CaesarEngine::run_v3(int num_threads) {
    std::vector<std::thread> thread_pool;
    for (int i = 0; i < num_threads; ++i) thread_pool.push_back(std::thread(&CaesarEngine::worker_thread_v3, this));
    for (auto& th : thread_pool) if (th.joinable()) th.join();
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <folder_path> <num_threads> <shift_key>\n";
        return 1;
    }
    CaesarEngine engine(std::atoi(argv[3]));
    engine.loadFiles(argv[1]);

    auto start = std::chrono::high_resolution_clock::now();
    engine.run_v3(std::atoi(argv[2]));
    auto end = std::chrono::high_resolution_clock::now();
    
    std::cout << "V3 Execution Time: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";
    return 0;
}