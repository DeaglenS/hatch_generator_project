#pragma once
#include <atomic>
#include <chrono>

class HealthChecker {
public:
    std::atomic<bool> ready{false};
    
    void mark_ready() {
        ready.store(true, std::memory_order_release);
    }
    
    bool is_ready() const {
        return ready.load(std::memory_order_acquire);
    }
};
