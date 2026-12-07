#pragma once
#include <mutex>

struct SharedState{
    std::mutex mtx;//互斥锁
    double target_rpm = 0.0;
    bool  is_running = false;
    double actual_rpm = 0.0;
    double output = 0.0;
    double load_rpm = 0.0;
};
