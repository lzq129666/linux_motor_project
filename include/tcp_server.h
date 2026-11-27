#pragma once
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

class  TcpServer
{
private:
    int port_;
    int server_fd_;

public:
    TcpServer(int port);
    ~TcpServer();

    bool start(); //启动监听
    void run(); //进入主循环接收数据
};

