#include "tcp_server.h"
#include "motor_simulator.h"
#include "pid_controller.h"
#include "logger.h"
#include "shared_state.h"

#include "thread"
#include "chrono"
#include "atomic"
#include "csignal"

volatile std::sig_atomic_t g_stop_requested = 0;
void handleSignal(int){
    g_stop_requested = 1;
} 

void controlLoop(MotorSimulator& sim, PID_Controller& pid, SharedState& state){
    Logger::getInstance().log(LogLevel::INFO, "ControlLoop", "后台控制线程启动");
    static int record_counter = 0;

    while(!g_stop_requested){//当没收到请求信号时
        double target = 0.0;
        bool running = false;
        double current_load = 0.0;
        //加锁，从共享结构体读数据
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            target = state.target_rpm;
            running = state.is_running;
            current_load = state.load_rpm;
        }
        //设置负载->算pid->算转速
        sim.setLoad(current_load);
        double out = 0.0;
        if(running){
            out = pid.update(target, sim.getSpeed(), 0.01);//这里0.01感觉可以getDt更好
        }else{
            out = 0.0;//没运行油门就回0
            pid.reset();//pid积分状态清零
        }

        sim.setControlOutput(out);
        sim.update(0.01);
        //加锁，写入共享结构体
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            state.actual_rpm = sim.getSpeed();
            state.output = out;
        }

        if(++record_counter >= 10){
            record_counter = 0;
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

    Logger::getInstance().log(LogLevel::INFO, "StorageLoop", "存储线程退出");
    }
}

int main(){
    Storage storage;
    if (!storage.init("logs/motor_data.db")) {
        return -1;
    }
    std::signal(SIGINT, handleSignal);//收到中断信号把停止运行标记为设置1

    MotorSimulator sim(1500.0, 0.5);
    PID_Controller pid(0.02, 0.1, 0.01);
    SharedState state;
    
    //std::ref()相当于&引用，一个个把参数传到controlLoop函数，std::thread control_thread相当于后台再开一个线程
    std::thread control_thread(controlLoop, std::ref(sim), std::ref(pid), std::ref(state));
    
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