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
#include <map>
#include <poll.h>
#include <vector>
#include <iomanip>

extern volatile std::sig_atomic_t g_stop_requested;

TcpServer::TcpServer(int port, SharedState& state, Storage& storage):
                port_(port),server_fd_(-1), state_(state), storage_(storage){}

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
    poll_fds_.clear();
    poll_fds_.push_back({server_fd_, POLLIN, 0});
    while(!g_stop_requested){
        int poll_ret = poll(poll_fds_.data(), poll_fds_.size(), 100);//从首地址开始监听size个fd，等待100秒
        if(poll_ret < 0){//poll出错了
            if(g_stop_requested) break;//如果CTRL C了就停下
            continue;//如果是被信号中断的致命错误可以重试
        }
        else if(poll_ret == 0){//只是超时，没事件发生，回去检查 g_stop_requested
            continue;
        }
        else{
            for(size_t i = 0; i < poll_fds_.size(); ++i){
                int current_fd = poll_fds_[i].fd;
                short revents = poll_fds_[i].revents;

                if(revents == 0) continue;//当前fd无事发生，继续查下一个
                
                if(current_fd == server_fd_){//是服务端fd的话就是判断有没有客户端连接
                    //这里就是不断和客户端连接
                    if(revents & POLLIN){
                    sockaddr_in client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    //client_addr是用来接收（出参）的，从listen队列里取出填进来
                    int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &client_len);

                    //没连接成功就继续下一次
                        if(client_fd < 0){
                            continue;
                        }else{
                            //把新客户端加入 poll 监控列表
                            poll_fds_.push_back({client_fd, POLLIN, 0});
                            recv_buffers_[client_fd] = "";//初始化独立缓存区，用的map
                            Logger::getInstance().log(LogLevel::INFO, "TcpServer", "新客户端连接，fd=" + std::to_string(client_fd));
                        }
                    }
                }else{//不是服务端fd的时间就是客户端发消息了
                    if(revents & POLLIN){
                        char buffer[1024] = {0};
                        int bytes_read = read(current_fd, buffer, sizeof(buffer) - 1);
                        if(bytes_read > 0){
                            // 追加到该客户端专属的缓冲区
                            recv_buffers_[current_fd].append(buffer, bytes_read);
                            size_t pos;
                            //处理粘包，半包
                            while((pos = recv_buffers_[current_fd].find("\n")) != std::string::npos){
                                std::string cmd = recv_buffers_[current_fd].substr(0, pos);
                                recv_buffers_[current_fd].erase(0,pos+1);
                                if(!cmd.empty()){
                                    handleCommand(cmd, current_fd);
                                }
                            }
                            }else if(bytes_read <= 0){
                                // 客户端断开连接
                                Logger::getInstance().log(LogLevel::INFO, "TcpServer", "客户端断开，fd=" + std::to_string(current_fd));
                                close(current_fd);
                                recv_buffers_.erase(current_fd);
                                poll_fds_.erase(poll_fds_.begin()+i); // 从监控列表剔除
                                --i;// 因为删除了元素，索引要回退一步
                            }
                        }
                    }
                }
            }
             
        }
        Logger::getInstance().log(LogLevel::INFO, "TcpServer", "网络服务端安全退出");
        for(auto& pfd : poll_fds_){
            if(pfd.fd != server_fd_) close(pfd.fd);//关掉所有存活的客户端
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
    //查最近n条数据记录
    else if(cmd.find("GET_HISTORY|") == 0){
        try{
            int count = std::stoi(cmd.substr(12));
            if(count <= 0 || count >= 1000){
                std::string reply = "ERROR|history count must be in [1, 1000]\n";
                send(client_fd, reply.c_str(), reply.length(), 0);
                return;
            }
            auto records = storage_.queryLatest(count);
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(2);
            ss << "HISTORY|count=" << records.size() << "\n";
            for (const auto& r : records) {
                ss << "REC|"
                << r.timestamp_ms << "|"
                << r.target_rpm   << "|"
                << r.actual_rpm   << "|"
                << r.error        << "|"
                << r.output       << "|"
                << r.load_rpm     << "\n";
            }
            std::string reply = ss.str();
            send(client_fd, reply.c_str(), reply.length(), 0);
        }catch(...){
            std::string reply = "ERROR|invalid history count\n";
            send(client_fd, reply.c_str(), reply.length(), 0);
        }
    }
    //收到未知指令
    else{
        std::string reply = "ERROR|unknown command\n";
        send(client_fd, reply.c_str(), reply.length(), 0);
    }
}
