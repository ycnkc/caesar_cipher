#include "CaesarEngine.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>

CaesarEngine::CaesarEngine(int key) : shift_key(key), global_index(0) {}

void CaesarEngine::loadFiles(const std::string& path) {
    if (!std::filesystem::exists(path)) return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) job_queue.push_back(entry.path().string());
    }
}

void CaesarEngine::process_file_v1(const std::string& file_path) {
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

void CaesarEngine::run_v1() {
    for (const auto& file : job_queue) {
        process_file_v1(file);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <folder_path> <shift_key>\n";
        return 1;
    }
    CaesarEngine engine(std::atoi(argv[2]));
    engine.loadFiles(argv[1]);

    auto start = std::chrono::high_resolution_clock::now();
    engine.run_v1();
    auto end = std::chrono::high_resolution_clock::now();
    
    std::cout << "V1 Execution Time: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";
    return 0;
}