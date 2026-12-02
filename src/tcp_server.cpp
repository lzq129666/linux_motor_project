#include <tcp_server.h>
#include <logger.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <iostream>
#include <cstring>
#include <sstream>

TcpServer::TcpServer(int port, MotorSimulator& sim, PID_Controller& pid):
                port_(port),server_fd_(-1), sim_(sim), pid_(pid){}

TcpServer::~TcpServer(){
    if(server_fd_ != -1)
    close(server_fd_);
}

bool TcpServer::start(){
    server_fd_ = socket(AF_INET,SOCK_STREAM,0);//AF_INET是ipv4,sock_stream是tcp，0代表默认设置
    if(server_fd_ = -1){
        Logger::getInstance().log(LogLevel::ERROR,"TcpServer","Socket创建失败");
        return false;
    }
    //设置端口复用权限
    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));//SOL_SOCKET,SO_REUSEADDR代表设置地址复用权限
    sockaddr_in address;
    address.sin_family = AF_INET;//告诉系统地址格式是ipv4
    address.sin_addr.s_addr = INADDR_ANY;//表明监听所有网卡
    address.sin_port = htons(port_);//电脑端字序转网络端
    
    //把套接字和ip端口对应绑定
    if(bind(server_fd_, (struct sockaddr*)&address, sizeof(address)) < 0){
        Logger::getInstance().log(LogLevel::ERROR, "TcpServer", "Bind失败");
        return false;
    }
    
    //开启监听
    if(listen(server_fd_, 3) < 0){
        Logger::getInstance().log(LogLevel::ERROR, "TcpServer", "listen失败");
        return false;
    }

    Logger::getInstance().log(LogLevel::INFO, "TcpServer", "服务端已启动，正在监听端口 " + std::to_string(port_));
    return true;
}

void TcpServer::handleCommand(const std::string& cmd, int client_fd){
    Logger::getInstance().log(LogLevel::INFO, "TcpServer", "收到指令" + cmd);

    //解析 SET_SPEED|800
    if(cmd.find("SET_SPEED|") == 0){
        std::string num_str = cmd.substr(10);
        try {
            double rpm = std::stod(num_str);
            if(rpm >= 0 && rpm <= 1500){
                target_rpm_ = rpm;
                std::string reply = "OK|target speed set to " + std::to_string(rpm) + "\n";
                send(client_fd, reply.c_str(), reply.length(), 0);
            }else{
                std::string reply = "ERROR|speed out of range\n";
                send(client_fd, reply.c_str(), reply.length(), 0);
            }
        } catch (...){
             std::string reply = "ERROR|invalid number format\n";
            send(client_fd, reply.c_str(), reply.length(), 0);
        }
    }
    else if(){

    }
}

void TcpServer::run(){
    while(true){
        //这里就是不断和客户端连接
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &client_len);

        //没连接成功就继续下一次
        if(client_fd < 0){
            continue;
        }

        Logger::getInstance().log(LogLevel::INFO, "TcpServer", "客户端已连接!");

        //连接成功现在开始接收数据
        char buffer[1024] = {0};
        int bytes_read = read(client_fd, buffer, sizeof(buffer)-1);
        if(bytes_read > 0){
            //打印收到的数据
            Logger::getInstance().log(LogLevel::INFO, "TcpServer", "收到数据 " + std::string(buffer));
            //回复一样的内容
            std::string echo_msg = "Echo: ";
            echo_msg += std::string(buffer);
            send(client_fd, echo_msg.c_str(), echo_msg.length(), 0);
        }
        //关闭客户端连接
        close(client_fd);
    }
}