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
    bool connectToServer(); /*连接到服务端。创建套接字文件描述符，connect绑定服务端ip端口*/
    void sendData(const std::string& msg); /*发送数据。就一个send*/
    std::string receiveData();//接收数据。就一个read

};


