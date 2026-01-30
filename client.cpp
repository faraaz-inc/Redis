#include <stdio.h>      // printf, perror
#include <stdlib.h>     // exit
#include <string.h>     // strlen, memset
#include <unistd.h>     // read, write, close
#include <sys/socket.h> // socket, bind, listen, accept, connect
#include <netinet/in.h> // sockaddr_in, INADDR_*


int main(void) {
    
    //create a socket
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if(fd < 0) {
        perror("socket()");
        exit(1);
    }

    //prepare server address
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK); // 127.0.0.1 (localhost)
    addr.sin_port = ntohs(1234);

    //connect to the server
    int rv = connect(fd, (const struct sockaddr*)&addr, sizeof(addr));
    if(rv) {
        perror("connect()");
        exit(1);
    }

    //send a message on the socket
    char msg[] = "hello";
    write(fd, msg, strlen(msg));

    char rbuf[64] = {};
    ssize_t n = read(fd, rbuf, sizeof(rbuf) - 1);

    if(n < 0){
        perror("read()");
        exit(1);
    }
    printf("server says: %s\n", rbuf);
    
    close(fd);
}