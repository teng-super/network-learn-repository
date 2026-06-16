#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
//在 echo server 里，我们最关心“可读”。
//listen_fd 可读 = 有新客户端连接来了，可以 accept()
//conn_fd 可读 = 这个客户端发数据来了，或者对端关闭了

int main() {
    int listen_fd = socket(AF_INET , SOCK_STREAM , 0);
    int opt = 1;
    setsockopt(listen_fd ,  SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    //允许复用此端口

    sockaddr_in addr;//专门表示ipv4socket地址的结构体

    memset(&addr , 0 , sizeof(addr));

    addr.sin_family = AF_INET;//地址族，表示ipv
    addr.sin_addr.s_addr = htonl(INADDR_ANY);//要绑定的IP地址，但是需要先换成网络字节序
    addr.sin_port = htons(9000);

    if(bind(listen_fd , (sockaddr*) &addr , sizeof(addr)) < 0){
        perror("bind"); 
        exit(1);
    }
    if(listen(listen_fd , 128) < 0){
        perror("listen"); 
        exit(1);
    }

    printf("select echo server on :9000\n");

    fd_set allset;//每轮拷贝一份给select
    //select 返回时会改写你传进去的集合——把它从"我关⼼
    //这些"改成"这些⾥只有这⼏个就绪"。也就是说传进去的 
    //rset 出来后内容变了，原来关⼼的信息被覆盖丢失了。
    FD_ZERO(&allset);
    FD_SET(listen_fd , &allset);//先只关注
    int max_fd = listen_fd;

    for(;;){
        fd_set rset = allset;
        int nready = select(max_fd + 1 , &rset , nullptr , nullptr ,nullptr);
        //返回值 nready 表示有几个fd就绪了，但是只告知数量，还需要FD_ISSET去判断
        if (nready < 0) { perror("select"); break; }

        if (FD_ISSET(listen_fd , &rset) > 0){
            int conn_fd = accept(listen_fd , nullptr , nullptr);
            if(conn_fd >= 0){
                FD_SET(conn_fd , &allset);
                if (conn_fd > max_fd) max_fd = conn_fd;
                printf("new client fd=%d\n", conn_fd);
            }
            if(--nready <= 0){//这个是在处理listen_fd
                continue;
            }
        }
        //O(n) 扫描——连接越多越慢。这是
        //select/poll 共同的硬伤，也是 epoll 要解决的核⼼问题
        for(int fd = listen_fd + 1 ; fd <= max_fd ; fd++){
                if(!FD_ISSET(fd , &rset)) continue;
                char buf[1024];
                ssize_t n = read(fd, buf, sizeof(buf));
                if (n > 0) { write(fd, buf, n); }
                else {
                    close(fd);
                    FD_CLR(fd, &allset); // ★ 关闭后从关心集合移除
                    printf("client fd=%d closed\n", fd);
                }
                if (--nready <= 0) break;//这个是在处理conn_fd
        }
    }
    return 0;
}