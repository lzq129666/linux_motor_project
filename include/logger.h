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
        //Logger(const std::string& filename);
        // {
        //     file_.open(filename,std::ios::app); //追加模式
        // }
        //~Logger();
        // {
        //     if(file_.is_open()) file_.close(); //关闭文件
        // }
        void log(LogLevel level, const std::string& module, const std::string& msg);
        static Logger& getInstance();
        
    private:
        std::ofstream file_;
        Logger();
        ~Logger();
};
