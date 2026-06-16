#include <sys/socket.h>
#include <poll.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(){
    int listen_fd = socket(AF_INET , SOCK_STREAM , 0);
    int opt = 1;
    setsockopt(listen_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt));

    sockaddr_in addr;
    //为什么需要上面这个结构体？
    //bind需要知道端口和ip到那时
    memset(&addr , 0 , sizeof(addr));
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8848);
    if(bind(listen_fd , (sockaddr*)& addr , sizeof(addr)) <0){
        perror("bind"); 
        exit(1);
    }
    if (listen(listen_fd, 128) < 0) { perror("listen"); exit(1); }
    printf("poll echo server on :8848\n");

    std::vector<pollfd> fds;//pollfd结构体，用于存储三个变量
    /*struct pollfd {
        int fd;         // 你要监听哪个 fd
        short events;  // 你关心这个 fd 的什么事件
        short revents; // poll 返回后，内核告诉你实际发生了什么事件
    };*/
    fds.push_back(pollfd{listen_fd, POLLIN, 0});

    for(;;){
        int nready = poll(fds.data() , fds.size() , -1);//-1表示一直阻塞,这个地方填的是等待的值
        //内核，请你帮我盯着 fds 这张表里所有 fd，只要其中任意一个 fd 出现我关心的事件，就返回。
        if (nready < 0) { perror("poll"); break; }
        
        if (fds[0].revents & POLLIN) {
            int conn_fd = accept(listen_fd , nullptr , nullptr);
            if(conn_fd >= 0){
                fds.push_back(pollfd{conn_fd , POLLIN , 0});
                printf("new client fd=%d\n", conn_fd);
            }
        }

        for(size_t i = 1 ; i < fds.size() ; i++){//从1开始监听，因为0是一直存在的监听连接的fd
            if(fds[i].revents & POLLIN){
                char buf[1024];
                ssize_t n = read(fds[i].fd , buf , sizeof(buf));
                if(n > 0) write(fds[i].fd , buf , n);
                else{
                    close(fds[i].fd);
                    printf("client fd=%d closed\n", fds[i].fd);
                    fds.erase(fds.begin() + i);
                    i--;//抵消掉循环末尾的 i++，让下次循环还指向同一个位置
                }
            }
        }
    }
    return 0;
}