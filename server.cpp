#include <stdio.h>      // printf, perror
#include <stdlib.h>     // exit
#include <string.h>     // strlen, memset
#include <unistd.h>     // read, write, close
#include <sys/socket.h> // socket, bind, listen, accept, connect
#include <netinet/in.h> // sockaddr_in, INADDR_*

static void process_conn(int connfd);


int main(void) {

    //create a socket handle
    int protocol = 0;
    int fd = socket(AF_INET, SOCK_STREAM, protocol);

    //set socket parameters
    int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    //set the IP address and port no. to bind to in the sockadd_in struct
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234); //port in big-endian
    addr.sin_addr.s_addr = htonl(0); // wildcard IP: 0.0.0.0 
    
    //bind
    int rv = bind(fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv) {
        perror("bind()");
        exit(1);
    }
    
    //listen
    rv = listen(fd, SOMAXCONN); // 2nd param: Size of the queue
    if(rv) {
        perror("listen()");
        exit(1);
    }

    //wait for clients
    while(1) {
        //create a struct for socket address, filled in by the Kernel
        struct sockaddr_in client_addr = {};
        socklen_t addrlen = sizeof(client_addr);  //size of the client address struct, info for Kernel

        //wait to accept a client connection
        printf("Listening on port: %d\n", 1234);
        int connfd = accept(fd, (struct sockaddr*)&client_addr, &addrlen);

        if(connfd < 0) {
            continue; //error
        }
        process_conn(connfd);

        close(connfd);
    }

}


static void process_conn(int connfd) {
    char rbuf[64] = {};

    ssize_t n = read(connfd, rbuf, sizeof(rbuf) - 1);
    if(n < 0) {
        perror("read()");
        return;
    }
    printf("Client says: %s\n", rbuf);

    char wbuf[] = "Hello world";

    write(connfd, wbuf, strlen(wbuf));
}