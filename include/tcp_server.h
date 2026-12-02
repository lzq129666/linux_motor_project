#pragma once
#include <string>
#include "motor_simulator.h"
#include "pid_controller.h"

class  TcpServer
{
private:
    int port_;
    int server_fd_;
    MotorSimulator& sim_;//引用电机
    PID_Controller& pid_;//引用pid
    double target_rpm_ = 0.0;

    void handleCommand(const std::string& cmd, int client_fd);

public:
    TcpServer(int port, MotorSimulator& sim, PID_Controller& pid);
    ~TcpServer();

    bool start(); /*启动监听 这个函数做的事情是创建一个套接字的文件描述符并设置权限，
    然后把这个文件描述符绑定到对应网卡和端口，然后开始listen就开始建立连接了，listen还有等待区就是排队连接*/
    void run(); /*进入主循环接收数据。start函数中listen建立连接之后，accept创建一个clientfd和客户端通信
    可以理解为是电话的两端，listen获得了电话的另一端，现在拿起这一端和对方通话，然后就是建一个缓存区获取内容
    再send回复内容*/

};

