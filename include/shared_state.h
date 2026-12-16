#pragma once
#include <mutex>
#include <queue>
#include <condition_variable>
#include <storage.h>

struct SharedState{
    std::mutex mtx;//互斥锁
    double target_rpm = 0.0;
    bool  is_running = false;
    double actual_rpm = 0.0;
    double output = 0.0;
    double load_rpm = 0.0;
    std::mutex queue_mtx;
    std::condition_variable queue_cv;
    std::queue<MotorRecord> record_queue;
};
