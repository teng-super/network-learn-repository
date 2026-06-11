#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal> // signal / SIGCHLD
#include <cstring>
#include <cstdio>
#include <cstdlib>

void handle_client(int conn_fd){
    char buf[1024];
    for(;;){
        ssize_t n = read(conn_fd , buf , sizeof(buf));
        if(n > 0) write(conn_fd , buf , n);//注意这里必须写成n
        else break;
        /*
        read/write VS recv/send
        任意fd（文件/管道/socket）  只可用于socket
        无 flags 参数              有 flags 参数，支持：
          - MSG_NOSIGNAL：对端关闭时不触发 SIGPIPE，改为返回 EPIPE
          - MSG_WAITALL ：阻塞直到读满请求字节数，无需手动循环
          - MSG_PEEK    ：偷看数据但不从队列移除
          - MSG_DONTWAIT：本次调用临时非阻塞
        flags=0 时 recv/send 与 read/write 完全等价
        */
    }
}

int main(){
    signal(SIGCHLD , SIG_IGN);//用来注册信号处理函数的
    //子进程退出后，如果父进程不调用 wait/waitpid 读取退出状态，内核会保留一条进程表记录，形成僵尸进程。
    //SIGCHLD 是子进程退出时内核发给父进程的信号。

    int listen_fd = socket(AF_INET , SOCK_STREAM , 0);
    //SOCK_STREAM = TCP传输，DGRAM表示UDP传输，0是自动选协议
    int opt = 1;
    setsockopt(listen_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr , 0 , sizeof(addr));
    addr.sin_family = AF_INET;//地址族
    addr.sin_port = htons(9000);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if(bind(listen_fd , (struct sockaddr* )&addr , sizeof(addr)) < 0){
        perror("bind"); exit(1); 
    }
    if(listen(listen_fd , 128) < 0){
         perror("listen"); exit(1);
    }
    printf("fork echo server on :9000\n");

    for(;;){
        int conn_fd = accept(listen_fd , nullptr , nullptr); 
        if (conn_fd < 0) { perror("accept"); continue; }

        pid_t pid = fork();
        //fork()的作用是复制当前进程
        if(pid == 0) {
            close(listen_fd);//关闭当前进程手里这个 listen_fd 文件描述符
            handle_client(conn_fd);
            exit(0);
        }//说明是子进程
        else if(pid > 0) {
            close(conn_fd);
        }
        else {
            perror("fork");
            close(conn_fd);
        }
        //在这个案例里子进程用来服务客户端，父进程负责accept
        /*父进程 accept
            ↓
        获得 conn_fd
            ↓
        fork
            ↓
        ┌──────────────────────┬────────────────────────┐
        │ 父进程               │ 子进程                 │
        │ close(conn_fd)       │ close(listen_fd)       │
        │                      │                        │
        │ 保留 listen_fd       │ 保留 conn_fd           │
        │                      │                        │
        │ 继续 accept 客户端 B │ 服务客户端 A           │
        └──────────────────────┴────────────────────────┘*/
    }

    return 0;
}