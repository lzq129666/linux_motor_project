#include <tcp_server.h>
#include <logger.h>

TcpServer::TcpServer(int port):port_(port),server_fd_(-1){}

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
    setsockopt(server_fd_,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));//SOL_SOCKET,SO_REUSEADDR代表设置地址复用权限
    sockaddr_in address;
    address.sin_family = AF_INET;//告诉系统地址格式是ipv4
    address.sin_addr.s_addr = INADDR_ANY;//表明监听所有网卡
    address.sin_port = htons(port_);//电脑端字序转网络端
    
    //绑定套接字
    if(bind(server_fd_, (struct sockaddr*)&address, sizeof(address)) < 0){
        Logger::getInstance().log(LogLevel::ERROR, "TcpServer", "Bind失败");
        return false;
    }
    

}