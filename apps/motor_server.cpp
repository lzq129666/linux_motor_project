#include "tcp_server.h"
#include "motor_simulator.h"
#include "pid_controller.h"
#include "logger.h"

int main(){
    MotorSimulator sim(1500.0, 0.5);
    PID_Controller pid(0.02, 0.1, 0.01);
    TcpServer server(9000, sim, pid);

    if(server.start()){
        server.run();//进入死循环等待连接 开一个终端连一个
    }

    return 0;
}