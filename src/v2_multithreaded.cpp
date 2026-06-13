#include "CaesarEngine.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <thread>
#include <chrono>

CaesarEngine::CaesarEngine(int key) : shift_key(key), global_index(0) {}

void CaesarEngine::loadFiles(const std::string& path) {
    if (!std::filesystem::exists(path)) return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) job_queue.push_back(entry.path().string());
    }
}

void CaesarEngine::process_file_v2(const std::string& file_path) {
    std::ifstream infile(file_path, std::ios::binary);
    if (!infile.is_open()) return;
    std::vector<char> buffer((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
    infile.close();

    for (size_t i = 0; i < buffer.size(); ++i) {
        buffer[i] = buffer[i] + static_cast<char>(shift_key);
    }

    std::ofstream outfile(file_path, std::ios::binary | std::ios::trunc);
    if (outfile.is_open()) {
        outfile.write(buffer.data(), buffer.size());
        outfile.close();
    }
}

void CaesarEngine::worker_thread_v2() {
    int total_files = job_queue.size();
    while (true) {
        int current_idx = global_index.fetch_add(1);
        if (current_idx >= total_files) break;
        process_file_v2(job_queue[current_idx]);
    }
}

void CaesarEngine::run_v2(int num_threads) {
    std::vector<std::thread> thread_pool;
    for (int i = 0; i < num_threads; ++i) thread_pool.push_back(std::thread(&CaesarEngine::worker_thread_v2, this));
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
    engine.run_v2(std::atoi(argv[2]));
    auto end = std::chrono::high_resolution_clock::now();
    
    std::cout << "V2 Execution Time: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";
    return 0;
}