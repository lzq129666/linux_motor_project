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
        std::this_thread::sleep_for(std::chrono::milliseconds(10));//休眠10毫秒
    }
    Logger::getInstance().log(LogLevel::INFO, "ControlLoop", "后台控制线程退出");
}

int main(){
    std::signal(SIGINT, handleSignal);//收到中断信号把停止运行标记为设置1

    MotorSimulator sim(1500.0, 0.5);
    PID_Controller pid(0.02, 0.1, 0.01);
    SharedState state;
    //std::ref()相当于&引用，一个个把参数传到controlLoop函数，std::thread control_thread相当于后台再开一个线程
    std::thread control_thread(controlLoop, std::ref(sim), std::ref(pid), std::ref(state));

    TcpServer server(9000, state);
    if(server.start()){
        server.run();//进入死循环等待连接 开一个终端连一个
    }

    g_stop_requested = 1;//正常退出用不到，主要防止卡死等错误异常退出
    control_thread.join();//等待后台线程结束

    return 0;
}