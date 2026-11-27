#include "motor_simulator.h"
#include "pid_controller.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <fstream>
#include <csignal>
#include "logger.h"
#include <map>

volatile std::sig_atomic_t g_stop_requested = 0;
void handleSignal(int){
    g_stop_requested = 1;
}

int main()
{   
    //Logger logger("logs/motor.log");
    Logger::getInstance().log(LogLevel::INFO, "Main", "程序启动，开始仿真测试");
    std::map<std::string, std::string> config;//map容器
    std::ifstream config_file("config/motor.config");//建立一个管道读配置
    std::string line;//读数据的容器

    while(std::getline(config_file,line)){
        if(line.empty() || line[0] == '#') continue;
        std::size_t pos = line.find('=');
        if(pos != std::string::npos){
            std::string key = line.substr(0,pos);
            std::string value = line.substr(pos+1);
            config[key] = std::stod(value);
        }
    }
    //从配置读参数
    double max_rpm = std::stod(config["max_rpm"]);
    double tau = std::stod(config["tau"]);
    double target_rpm = std::stod(config["target_rpm"]);
    double kp = std::stod(config["kp"]);
    double ki = std::stod(config["ki"]);
    double kd = std::stod(config["kd"]);
    Logger::getInstance().log(LogLevel::INFO, "Config", "配置文件加载成功");

    std::signal(SIGINT,handleSignal);
    std::signal(SIGTERM,handleSignal);
   // std::ofstream csv_file("logs/motor_test.csv");
   // csv_file << "time,target,actual,output,load\n";//创建csv文件并写入表头
    // 1. 创建电机模型和 PID 控制器
    MotorSimulator sim(1500.0, 0.5); // 最大 1500 转，惯性 0.5 秒
    //  Kp, Ki, Kd 
    PID_Controller pid(0.02, 0.01, 0.0); 

    //double target_rpm = 800.0; // 目标转速
    double dt = 0.01;          // 每步 10 毫秒

    std::cout << "=== 阶段 3：PID 闭环控制测试 ===\n";
    std::cout << "目标转速: " << target_rpm << " rpm\n\n";

    // 模拟 500 个时间步（总共 5 秒）
    for (int i = 0; i <= 1000; ++i)
    {   
        if(g_stop_requested == 1)
        {
            Logger::getInstance().log(LogLevel::INFO, "Main", "程序启动，开始仿真测试");
            //替换std::cout << "\n[安全警告] 收到 Ctrl+C，正在停止电机并保存数据...\n";
            break;
        }
        double Feedforward;
        Feedforward = target_rpm/1500; //前馈算油门
        if(i == 500){
            sim.setLoad(300);//突然加负载扰动
            Logger::getInstance().log(LogLevel::INFO, "Simulator", "受到300rpm外部负载扰动");
        }
        
        // A. 获取电机的实际转速
        double actual_rpm = sim.getSpeed();

        // B. 把目标转速和实际转速交给 PID 算一算，得到新的“油门”
        double output = pid.update(target_rpm, actual_rpm, dt);
        
        //前馈加pid就是总输出
        double total_output = Feedforward + pid.update(target_rpm, actual_rpm, dt);
        total_output = std::clamp(total_output, 0.0, 1.0);
        
        // C. 把算出来的油门，塞给电机模型
        sim.setControlOutput(total_output);

        // D. 推演一步物理时间（电机转速发生变化）
        sim.update(dt);

        // csv_file << std::fixed << std::setprecision(2);
        // csv_file << (i * dt) << "," 
        //     << target_rpm << "," 
        //     << actual_rpm << "," 
        //     << output << "," 
        //     << (i >= 500 ? 300.0 : 0.0) << "\n"; //这里的300是负载转速

        // 每隔 0.5 秒（50步）打印一次状态
        if (i % 50 == 0)
        {
            std::cout << "时间: " << std::fixed << std::setprecision(1) << (i * dt) << " 秒 | "
                      << "实际转速: " << std::setprecision(1) << actual_rpm << " rpm | "
                      << "PID输出(油门): " << std::setprecision(3) << output << "\n";
        }
    }
    // if(csv_file.is_open()){
    //     csv_file.close();
    //     logger.log(LogLevel::INFO, "Main", "仿真结束，程序正常退出");
    //     std::cout << "csv文件已安全保存。程序安全退出...\n";
    // }
    Logger::getInstance().log(LogLevel::INFO, "Main", "仿真结束，程序正常退出");
    return 0;
}