#include "CaesarEngine.hpp"
#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <immintrin.h>

CaesarEngine::CaesarEngine(int key) : shift_key(key), global_index(0) {}

void CaesarEngine::loadFiles(const std::string& path) {
    if (!std::filesystem::exists(path)) return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) job_queue.push_back(entry.path().string());
    }
}

void CaesarEngine::encrypt_simd(char* data, size_t size) {
    size_t simdBlocks = size / 32;
    size_t remainder = size % 32;
    __m256i shift_vector = _mm256_set1_epi8(static_cast<char>(shift_key));

    for (size_t i = 0; i < simdBlocks; ++i) {
        size_t offset = i * 32;
        __m256i current_chunk = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + offset));
        __m256i encrypted_chunk = _mm256_add_epi8(current_chunk, shift_vector);
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + offset), encrypted_chunk);
    }
    for (size_t i = size - remainder; i < size; ++i) {
        data[i] = data[i] + static_cast<char>(shift_key);
    }
}

void CaesarEngine::process_file_v4(const std::string& file_path) {
    int fd = open(file_path.c_str(), O_RDWR);
    if (fd < 0) return;
    struct stat sb;
    if (fstat(fd, &sb) == -1 || sb.st_size == 0) { close(fd); return; }

    char* file_data = static_cast<char*>(mmap(nullptr, sb.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (file_data == MAP_FAILED) { close(fd); return; }

    for(int i = 0; i < 50; i++) {
        auto t_start = std::chrono::high_resolution_clock::now();
        encrypt_simd(file_data, sb.st_size);
        auto t_end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::micro> active_time = t_end - t_start;
        double sleep_target = active_time.count() * (15.0 / 85.0);
        std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int>(sleep_target)));
    }

    msync(file_data, sb.st_size, MS_SYNC);
    munmap(file_data, sb.st_size);
    close(fd);
}

void CaesarEngine::worker_thread_v4() {
    int total_files = job_queue.size();
    while (true) {
        int current_idx = global_index.fetch_add(1);
        if (current_idx >= total_files) break;
        process_file_v4(job_queue[current_idx]);
    }
}

void CaesarEngine::run_v4(int num_threads) {
    std::vector<std::thread> thread_pool;
    for (int i = 0; i < num_threads; ++i) thread_pool.push_back(std::thread(&CaesarEngine::worker_thread_v4, this));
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
    engine.run_v4(std::atoi(argv[2]));
    auto end = std::chrono::high_resolution_clock::now();
    
    std::cout << "V4 Execution Time: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";
    return 0;
}