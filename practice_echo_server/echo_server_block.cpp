// echo_server_block.cpp —— 阻塞式 echo server（一次只能服务一个客户端）
#include <sys/socket.h> // socket / bind / listen / accept / setsockopt
#include <netinet/in.h> // sockaddr_in / htons / htonl / INADDR_ANY
#include <arpa/inet.h> // inet_ntop（把 IP 数字转成可打印字符串）
#include <unistd.h> // read / write / close
#include <cstring> // memset
#include <cstdio> // printf / perror
#include <cstdlib>

int main(){
    int listen_fd = socket(AF_INET,SOCK_STREAM,0);
    //AF_INET ipv4 , SOCK_STREAM = TCP传输，DGRAM表示UDP传输，0是自动选协议
    if (listen_fd < 0) { perror("socket"); exit(1); }
    //perror,exit(1)表示异常退出，exit(0)表示正常退出

    int opt = 1;
    setsockopt(listen_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt));
    //SOL_SOCKET表示在socket这一层做选择，SO_REUSEADDR表示time_wait情况下也可以用bind连接
    //opt是一，传进去表示把linsten_fd的SO_REUSEADDR打开

    struct sockaddr_in addr;
    memset(&addr , 0 , sizeof(addr));
    addr.sin_family = AF_INET;//地址族，socket的第一个参数也是同类型，AF_INET表示ipv4，AF_INET6->ipv6
    addr.sin_addr.s_addr = htonl(INADDR_ANY);//要绑定的 IP 地址，INADDR_ANY 的含义是绑定本机所有网卡
    addr.sin_port = htons(9000);//端口号一定要htons，意思是host（本地）to network（网络）
    //short（端口是短整型，16位）htonl的话就是ip了

    if(bind(listen_fd , (struct sockaddr*) &addr , sizeof(addr)) < 0){
        //这里的强制类型转换是因为老旧函数设计时需要同时兼顾ipv4和ipv6，但是实际用的时候
        //还是要换成ipv4的sockaddr_in，或者sockaddr_in6，然后里面的函数会按sin_family具体判断
        perror("bind"); exit(1); 
    }

    if(listen(listen_fd , 128)){ //128是等待队列长度
        perror("listen"); exit(1);
    }
    printf( "echo sever listening on 0.0.0.0 : 9000 \n");

    for(;;){
        struct sockaddr_in cli_addr;
        //准备一个接受客户端ip和端口的盒子
        socklen_t cli_len = sizeof(cli_addr);
        //socklen_t专门用来表示 socket 地址结构体长度的数据类型
        int conn_fd = accept(listen_fd , (struct sockaddr*)&cli_addr , &cli_len);
        //accept会额外申请一个fd，这个负责和客户端对接，而之前的socket带来的那个fd是单纯用来accept的
        //后面的两个参数表示接受客户端的地址信息的盒子和盒子的长度，之所以加&是因为要给值的同时这个值也可能被修改

        if(conn_fd < 0){ perror("accept"); continue;}
        //收发数据永远在conn_fd上

        char ip[INET_ADDRSTRLEN];//刚好够装下一个ipv4的缓冲区长度
        inet_ntop(AF_INET , &cli_addr.sin_addr , ip , sizeof(ip));
        //把网络字节序翻译成127.0.0.1的这种形式而不是一串01010
        printf("客户端连接至: %s:%d\n", ip, ntohs(cli_addr.sin_port));

        char buf[1024];
        for(;;){
            //重点：read的三种返回值
            ssize_t n = read(conn_fd , buf , sizeof(buf));
            if(n > 0) { write(conn_fd , buf , n); } //读到了
            else if(n == 0) { printf("连接终端已断开"); break;} //关闭了
            else { perror("read") ; break; }
        }
        close(conn_fd);
    }
    close(listen_fd);
    return 0;
}