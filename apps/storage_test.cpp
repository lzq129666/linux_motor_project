//数据库独立测试代码
#include "storage.h"
#include "logger.h"
#include <iostream>
#include <chrono>

int main() {
    Logger::getInstance(); // 初始化日志（注意：如果你之前的 Logger 需要 init 文件名，请按之前的写法来）
    Storage db;
    if (!db.init("logs/motor_data.db")) {
        return -1;
    }

    // 插入一条假数据
    MotorRecord rec;
    rec.timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    rec.target_rpm = 800.0;
    rec.actual_rpm = 796.5;
    rec.error = 3.5;
    rec.output = 0.532;
    rec.load_rpm = 0.0;

    if (db.insertRecord(rec)) {
        std::cout << "插入成功！\n";
    }

    // 查一下最近的数据
    auto records = db.queryLatest(5);
    for (const auto& r : records) {
        std::cout << "查到数据: 目标=" << r.target_rpm << ", 实际=" << r.actual_rpm << "\n";
    }

    return 0;
}