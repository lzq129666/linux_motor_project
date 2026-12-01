#include "tcp_server.h"

int main(){
    TcpServer server(9000);

    if(server.start()){
        server.run();//进入死循环等待连接 开一个终端连一个
    }

    return 0;
}