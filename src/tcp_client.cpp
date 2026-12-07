#include "tcp_client.h"
//#include "logger.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

TcpClient::TcpClient(const std::string& ip, int port) : ip_(ip), port_(port), sock_fd_(-1)
{
}

TcpClient::~TcpClient()
{
    if(sock_fd_ != -1)
    close(sock_fd_);
}

bool TcpClient::connectToServer(){
    sock_fd_ = socket(AF_INET, SOCK_STREAM, 0);//AF_INET是ipv4,sock_stream是tcp，0代表默认设置
    if(sock_fd_ == -1){
        //Logger::getInstance().log(LogLevel::ERROR,"TcpClient","Socket创建失败");
        return false;
    }
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_);//这句和下句就是为了绑定ip和端口
    if(inet_pton(AF_INET, ip_.c_str(), &server_addr.sin_addr) <= 0){
        return false;
    }
    
    //连接服务端
    if(connect(sock_fd_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0){
        return false;
    }
    return true;
}

void TcpClient::sendData(const std::string& msg) {
    send(sock_fd_, msg.c_str(), msg.length(), 0);
}

std::string TcpClient::receiveData() {
    char buffer[1024] = {0};
    int bytes = read(sock_fd_, buffer, sizeof(buffer) - 1);//这是读到的字节数量
    if (bytes > 0) {
        return std::string(buffer, bytes); //读到什么会返回什么
    }
    return "";//没读到就返回空字符串
}