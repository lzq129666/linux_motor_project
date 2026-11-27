#include "logger.h"
#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

std::string levelToString(LogLevel level) { 
    switch(level){
        case LogLevel::INFO: return "INFO";
        case LogLevel::WANNER: return "WANNER";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

// Logger::Logger(const std::string& filename){
//     file_.open(filename, std::ios::app);
//     if (!file_.is_open()) {
//         std::cerr << "警告: 无法打开日志文件 " << filename << std::endl;
//     }
// }

Logger& Logger::getInstance(){
    static Logger instance;
    return instance;
}

Logger::Logger(){
    file_.open("logs/motor.log",std::ios::app);
    if(!file_.is_open()){
        std::cerr << "警告: 无法打开日志文件 logs/motor.log" << std::endl;
    }
}

Logger::~Logger() {
    if (file_.is_open()) {
        file_.close();
    }
}



void Logger::log(LogLevel level, const std::string& module, const std::string& msg) {
    // 获取当前时间
    auto now = std::chrono::system_clock::now();//获取当前时间戳纳秒
    std::time_t now_time = std::chrono::system_clock::to_time_t(now); //获取1970.1.1到当前时间戳的秒
    std::tm* local_time = std::localtime(&now_time); //换算成年月日 tm是结构体，tm类型指针接受值

    // 格式化拼接：时间 | 级别 | 模块 | 内容
    std::ostringstream oss;
    oss << std::put_time(local_time, "%Y-%m-%d %H:%M:%S")
        << " | " << levelToString(level)
        << " | " << std::setw(10) << std::left << module
        << " | " << msg;

    // 输出到终端屏幕
    std::cout << oss.str() << std::endl;

    // 输出到文件
    if (file_.is_open()) {
        file_ << oss.str() << std::endl;
    }
}
