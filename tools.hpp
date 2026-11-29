#pragma once

#include <chrono>
#include <iostream>

inline void measureOpsPerSecond() {
    using clock = std::chrono::steady_clock;

    uint64_t operations = 0;

    auto start = clock::now();
    auto deadline = start + std::chrono::seconds(1);

    uint64_t chunk_size = 1;

    while (clock::now() < deadline) {
        for(uint64_t i=0; i<chunk_size; i++) {
            ++operations;
        }

        double elapsed_sec = std::chrono::duration<double>(clock::now() - start).count();
        float speed = operations / elapsed_sec;
        
        // FIX: overflow
        if(elapsed_sec < 0.0000001 || chunk_size/speed * 2 < 1.0 - elapsed_sec) {
            chunk_size <<= 1;
        } else {
            while (chunk_size/speed * 2 > 1.0 - elapsed_sec) {
                chunk_size = chunk_size>>1 ^ 1;
            }
        }
    }

    auto end = clock::now();
    double elapsed_sec = std::chrono::duration<double>(end - start).count();

    std::cout << "Time: " << elapsed_sec << " s\n";
    std::cout << "Loop count: " << operations << "\n";
    std::cout << std::fixed << "Speed: " << (operations / elapsed_sec) << " ops/s\n";
}

inline void measureOpsPerSecond(void (*a)()) {
    using clock = std::chrono::steady_clock;

    uint64_t operations = 0;

    auto start = clock::now();
    auto deadline = start + std::chrono::seconds(1);

    uint64_t chunk_size = 1;

    while (clock::now() < deadline) {
        for(uint64_t i=0; i<chunk_size; i++) {
            a();
            ++operations;
        }

        double elapsed_sec = std::chrono::duration<double>(clock::now() - start).count();
        float speed = operations / elapsed_sec;
        
        // FIX: overflow
        if(elapsed_sec < 0.0000001 || chunk_size/speed * 2 < 1.0 - elapsed_sec) {
            chunk_size <<= 1;       
        } else {
            while (chunk_size/speed * 2 > 1.0 - elapsed_sec) {
                chunk_size = chunk_size>>1 ^ 1;
            }
        }
    }

    auto end = clock::now();
    double elapsed_sec = std::chrono::duration<double>(end - start).count();

    std::cout << "Time: " << elapsed_sec << " s\n";
    std::cout << "Loop count: " << operations << "\n";
    std::cout << std::fixed << "Speed: " << (operations / elapsed_sec) << " ops/s\n";
}