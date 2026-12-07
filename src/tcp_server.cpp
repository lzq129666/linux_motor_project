#include <tcp_server.h>
#include <logger.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <iostream>
#include <cstring>
#include <sstream>
#include <mutex>
#include <csignal>

extern volatile std::sig_atomic_t g_stop_requested;

TcpServer::TcpServer(int port, SharedState& state):
                port_(port),server_fd_(-1), state_(state){}

TcpServer::~TcpServer(){
    if(server_fd_ != -1)
    close(server_fd_);
}

bool TcpServer::start(){
    server_fd_ = socket(AF_INET,SOCK_STREAM,0);//AF_INET是ipv4,sock_stream是tcp，0代表默认设置
    if(server_fd_ == -1){
        int saved_errno = errno;
        fprintf(stderr, "socket create failed: %s\n", strerror(saved_errno));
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

void TcpServer::run(){
    while(!g_stop_requested){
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

        std::string recv_buffer;

        while(true){
        int bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
            if(bytes_read <= 0) break;
            recv_buffer.append(buffer, bytes_read);//追加到缓存区
            size_t pos;
            if((pos = recv_buffer.find("\n")) != std::string::npos){//以\n为分界线
                std::string cmd = recv_buffer.substr(0, pos);//获取一条指令
                recv_buffer.erase(0, pos + 1);//清除刚才那条指令
                if(!cmd.empty()){
                    handleCommand(cmd, client_fd);
                }
            }
                /*打印收到的数据
                Logger::getInstance().log(LogLevel::INFO, "TcpServer", "收到数据 " + std::string(buffer));
                //回复一样的内容
                std::string echo_msg = "Echo: ";
                echo_msg += std::string(buffer);
                send(client_fd, echo_msg.c_str(), echo_msg.length(), 0);*/
            
        }
        //关闭客户端连接
        close(client_fd);
        Logger::getInstance().log(LogLevel::INFO, "TcpServer", "客户端断开连接");
    }
}

void TcpServer::handleCommand(const std::string& cmd, int client_fd){
    Logger::getInstance().log(LogLevel::INFO, "TcpServer", "收到指令" + cmd);

    //解析 SET_SPEED|800
    if(cmd.find("SET_SPEED|") == 0){
        std::string num_str = cmd.substr(10);
        try {
            double rpm = std::stod(num_str);
            if(rpm >= 0 && rpm <= 1500){
                state_.target_rpm = rpm;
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
    //启动电机
    else if (cmd == "START") {
        // 单线程下的妥协：其实我们可以用一个 bool 变量记录运行状态
        // 这里先简单回个 OK
        std::lock_guard<std::mutex> lock(state_.mtx);
        state_.is_running = true;
        std::string reply = "OK|started\n";
        send(client_fd, reply.c_str(), reply.length(), 0);
    } 
    //关闭电机
    else if (cmd == "STOP") {
        std::lock_guard<std::mutex> lock(state_.mtx);
        state_.target_rpm = 0.0; // 停止时把目标设为0
        // 强制电机转速归零（或者通过PID慢慢降，为了测试简单直接重置）
        state_.is_running = false; 
        std::string reply = "OK|stopped\n";
        send(client_fd, reply.c_str(), reply.length(), 0);
    } 
    //设置负载
    else if (cmd.find("SET_LOAD|") == 0) {
        try {
            std::lock_guard<std::mutex> lock(state_.mtx);
            double load = std::stod(cmd.substr(9));
            state_.load_rpm = load;;
            std::string reply = "OK|load set to " + std::to_string(load) + "\n";
            send(client_fd, reply.c_str(), reply.length(), 0);
        } catch (...) {
            std::string reply = "ERROR|invalid load format\n";
            send(client_fd, reply.c_str(), reply.length(), 0);
        }
    } 
    //获取状态
    else if(cmd.find("GET_STATUS") == 0){
        std::stringstream ss;
        ss << "STATUS|" << state_.target_rpm << "|" << state_.actual_rpm 
        << "|" << state_.output << "\n" ;
        std::string reply = ss.str();
        //std::string reply = "STATUS|" + target_rpm_ + "|" + sim_.getSpeed() 
        //+ "|" + sim_.getControlOutput() + "\n" ;这个不行，因为+只能把字符串拼起来
        send(client_fd, reply.c_str(), reply.length(), 0);
    }
    //收到未知指令
    else{
        std::string reply = "ERROR|unknown command\n";
        send(client_fd, reply.c_str(), reply.length(), 0);
    }
}