#pragma once
#include <string>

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

