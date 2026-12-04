#include "tcp_client.h"
#include <iostream>
#include <string>

int main(){
    TcpClient client("127.0.0.1",9000);
    if(!client .connectToServer()){
        std::cout << "连接服务端失败！请先启动 motor_server\n";
        return -1;
    }
    std::cout << "已连接服务端。请输入消息 (输入 quit 退出):\n";
    std::string input;
    while (true)
    {
        getline(std::cin, input);
        if(input == "quit") break;

        input += "\n";//命令间用换行分开

        client.sendData(input);
        std::cout << "服务端回复: " << client.receiveData() << std::endl;
    }

    return 0;
}