#include "tcp_server.h"
#include "logger.h"
#include "shared_state.h"
#include "storage.h"

#include <thread>
#include <chrono>
#include <csignal>
#include <iostream>
#include <mutex>

#include "motor_io.h"
#include "sim_motor_io.h"

volatile std::sig_atomic_t g_stop_requested = 0;
void handleSignal(int){
    g_stop_requested = 1;
} 

void controlLoop(IMotorIO& motor, SharedState& state){
    Logger::getInstance().log(LogLevel::INFO, "ControlLoop", "后台控制线程启动");
    static int record_counter = 0;

    while(!g_stop_requested){//当没收到请求信号时
        double target = 0.0;//这三个变量不赋值也没影响，只是给个初值
        bool running = false;
        double current_load = 0.0;
        //加锁，从共享结构体读数据
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            target = state.target_rpm;
            running = state.is_running;
            current_load = state.load_rpm;
        }
        //用通用接口下发指令
        if (running) {
            motor.setTargetSpeed(target);
        } else {
            motor.stop();
        }
        
        //接下来是仿真电机接口 设置负载->（算pid、output封装到update了）->算转速
        ISimMotorIO* sim_io = dynamic_cast<ISimMotorIO*>(&motor);
        if(sim_io){
            sim_io->setLoad(current_load);
            sim_io->update(0.01);
        }
        
        double out = 0.0;
        if(sim_io){
            out = sim_io->getControlOutput();
        }

        double actual_speed = 0.0;
        sim_io->getActualSpeed(actual_speed);
        //加锁，写入共享结构体
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            state.actual_rpm = actual_speed;
            state.output = out;
        }

        if(++record_counter >= 10){
            record_counter = 0;
            if(running){
                MotorRecord rec;
                rec.timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>\
                (std::chrono::system_clock::now().time_since_epoch()).count();
                // 读共享状态
                {
                    std::lock_guard<std::mutex> lock(state.mtx);
                    rec.target_rpm = state.target_rpm;
                    rec.actual_rpm = state.actual_rpm;
                    rec.error = state.target_rpm - state.actual_rpm;
                    rec.output = state.output;
                    rec.load_rpm = state.load_rpm;
                }

                // 入队
                {
                    std::lock_guard<std::mutex> lock(state.queue_mtx);
                    state.record_queue.push(rec);
                }
                state.queue_cv.notify_one(); // 唤醒存储线程
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));//休眠10毫秒
        }
    }
    Logger::getInstance().log(LogLevel::INFO, "ControlLoop", "后台控制线程退出");
}

void storageLoop(Storage& storage, SharedState& state){
    Logger::getInstance().log(LogLevel::INFO, "StorageLoop", "存储线程启动");

    while(!g_stop_requested){
        MotorRecord rec;
        bool has_record = false;

        {
            std::unique_lock<std::mutex> lock(state.queue_mtx);
            state.queue_cv.wait(lock, [&]{
                return !state.record_queue.empty() || g_stop_requested;//返回给wait false解锁，返回true不解锁
            });

            if(g_stop_requested && state.record_queue.empty()){
                break;//停止且空就退出
            }

            if(!state.record_queue.empty()){  
                rec = state.record_queue.front();//取第一个值赋值给rec
                state.record_queue.pop();//删除第一个值
                has_record = true;
            }  
        }

        if (has_record) {
            storage.insertRecord(rec);
        }

        {
        std::lock_guard<std::mutex> lock(state.queue_mtx);
        while (!state.record_queue.empty()) {
            storage.insertRecord(state.record_queue.front());
            state.record_queue.pop();
        }
        }
    }
    Logger::getInstance().log(LogLevel::INFO, "StorageLoop", "存储线程退出"); 
}

int main(){
    Storage storage;
    if (!storage.init("logs/motor_data.db")) {
        return -1;
    }
    std::signal(SIGINT, handleSignal);//收到中断信号把停止运行标记为设置1

    SimMotorIO sim_io;
    IMotorIO& motor = sim_io;
    
    //连接失败报错
    if(!motor.connect()){
        std::cerr << "电机 IO 连接失败\n";
        return -1;
    }

    SharedState state;
    
    //std::ref()相当于&引用，一个个把参数传到controlLoop函数，std::thread control_thread相当于后台再开一个线程
    std::thread control_thread(controlLoop, std::ref(motor),  std::ref(state));
    
    std::thread storage_thread(storageLoop, std::ref(storage), std::ref(state));
    
    TcpServer server(9000, state, storage);
    if(server.start()){
        server.run();//进入死循环等待连接 开一个终端连一个
    }

    g_stop_requested = 1;//正常退出用不到，主要防止卡死等错误异常退出
    {
        std::lock_guard<std::mutex> lock(state.queue_mtx);
    }
    state.queue_cv.notify_all(); // 唤醒存储线程

    control_thread.join();//等待后台线程结束
    storage_thread.join();

    return 0;
}