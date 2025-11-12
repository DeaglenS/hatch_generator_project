#pragma once
#include <atomic>
#include <chrono>

class MetricsRegistry {
public:
    std::atomic<long long> lines_generated_total{0};
    std::atomic<double> generation_duration_seconds{0.0};

    void add_lines(long long n) {
        lines_generated_total.fetch_add(n, std::memory_order_relaxed);
    }
    
    void set_duration(double s) {
        generation_duration_seconds.store(s, std::memory_order_relaxed);
    }
};
