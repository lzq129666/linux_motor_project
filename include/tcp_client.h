#pragma once
#include <string>

class TcpClient
{

private:
    int sock_fd_;
    int port_;
    std::string ip_;

public:
    TcpClient(const std::string& ip, int port);
    ~TcpClient();
    bool connectToServer(); //连接到服务端
    void sendData(const std::string& msg); //发送数据
    std::string receiveData();//接收数据

};


