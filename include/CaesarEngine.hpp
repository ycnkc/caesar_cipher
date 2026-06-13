#ifndef CAESAR_ENGINE_HPP
#define CAREAR_ENGINE_HPP

#include <string>
#include <vector>
#include <atomic>

class CaesarEngine {
private:
    int shift_key;
    std::vector<std::string> job_queue;
    std::atomic<int> global_index;

    void process_file_v1(const std::string& file_path);
    void process_file_v2(const std::string& file_path);
    void process_file_v3(const std::string& file_path);
    void process_file_v4(const std::string& file_path);

    void worker_thread_v2();
    void worker_thread_v3();
    void worker_thread_v4();

    void encrypt_simd(char* data, size_t size);

public:
    CaesarEngine(int key);
    void loadFiles(const std::string& path);
    
    void run_v1();
    void run_v2(int num_threads);
    void run_v3(int num_threads);
    void run_v4(int num_threads);
};

#endif