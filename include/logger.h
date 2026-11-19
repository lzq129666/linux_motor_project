#pragma once
#include <string>
#include <fstream>

enum class LogLevel{ INFO, WANNER, ERROR };//枚举不定义默认0，1，2...

//inline 
std::string levelToString(LogLevel level);
// { //inline是防止重复编译
//     switch(level){
//         case LogLevel::INFO: return "INFO";
//         case LogLevel::WANNER: return "WANNER";
//         case LogLevel::ERROR: return "ERROR";
//         default: return "UNKNOWN";
//     }
// }

class Logger{
    public:
        Logger(const std::string& filename);
        // {
        //     file_.open(filename,std::ios::app); //追加模式
        // }
        ~Logger();
        // {
        //     if(file_.is_open()) file_.close(); //关闭文件
        // }
        void log(LogLevel level, const std::string& module, const std::string& msg);
        // {
        //     auto now = std::chrono::system_clock::now(); //获取当前时间戳纳秒
        //     std::time_t now_time = std::chrono::system_clock::to_time_t(now); //获取1970.1.1到当前时间戳的秒
        //     std::tm* local_time = std::localtime(&now_time); //换算成年月日 tm是结构体，tm类型指针接受值

        //     std::ostringstream oss;
        //     oss << std::put_time(local_time,"%Y-%m-%d, %H:%M:%S")
        //         << "|" << levelToString(level)
        //         << "|" << std::setw(10) << std::left << module
        //         << "|" << msg;
        //     std::cout << oss.str() << std::endl;
        //     if(file_.is_open()){
        //         file_ << oss.str() << std::endl;
        //     }
        // }
    private:
        std::ofstream file_;
};
