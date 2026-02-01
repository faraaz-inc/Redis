#include <stdio.h>      // printf, perror
#include <stdlib.h>     // exit
#include <string.h>     // strlen, memset
#include <unistd.h>     // read, write, close
#include <sys/socket.h> // socket, bind, listen, accept, connect
#include <netinet/in.h> // sockaddr_in, INADDR_*
#include <cstdint>      //int_32_t
#include<errno.h>       //errno
#include<assert.h>

static int32_t one_request(int connfd);
static int32_t read_full(int connfd, char *rbuf, size_t n);
static int32_t write_all(int connfd, char *wbuf, size_t n);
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

        //handle multiple requests in a loop
        while(true) {
            int32_t err = one_request(connfd);
            if(err)
                break;
        }
        close(connfd);
    }

}

const size_t k_max_msg = 4096;

static int32_t one_request(int connfd) {
    //read buffer
    char rbuf[4 + k_max_msg];

    //read 4-byte header to determine the message size
    
    errno = 0; //reset errno as it doesnt set to 0 if the syscalls succeed
    int32_t err = read_full(connfd, rbuf, 4);   //read 4-bytes from the start
    if(err) {
        perror(errno == 0 ? "EOF\n" : "read() error\n");
        return err;
    }
    //copy the 4-bytes from buffer to a variable to check the size 
    uint32_t len = 0;
    memcpy(&len, rbuf, 4);

    //throw error if msg size > buffer size
    if(len > k_max_msg) {
        perror("Buffer overflow\n");
        return -1;
    }

    //request body
    err = read_full(connfd, &rbuf[4], len); //send the address after 4th byte (start of the message)
    if(err) {
        perror("read() error\n");
        return err;
    }
    //do something
    printf("Client says: %.*s\n", len, &rbuf[4]);

    //reply using same protocol
    
    const char reply[] = "Hi from server\n";
    
    //create a write buffer
    char wbuf[4 + sizeof(reply)];
    //get the length of msg
    len = (uint32_t)strlen(reply);
    //copy the header(size of msg) in first 4 bytes of write buffer
    memcpy(wbuf, &len, 4);
    //copy the message after
    memcpy(&wbuf[4], reply, len);

    return write_all(connfd, wbuf, 4 + len);
}

static int32_t read_full(int connfd, char *rbuf, size_t n) {
    size_t len = 0; // no of bytes read
    while(len < n) {
        ssize_t rv = read(connfd, rbuf, n - len);
        if(rv == -1) {
            if(errno == EINTR)  //if read was interrupted
                continue;  //retry the read
            else
                return -1; //fatal error
        }
        //make sure bytes read is <= n
        assert((size_t)rv <= n);
        //increment len
        len += (size_t)rv;
        //increment buffer pointer
        rbuf += rv;
    }
    return 0;
}

static int32_t write_all(int connfd, char *wbuf, size_t n) { 
    size_t len = 0; //no. of bytes written
    while(len < n) {
        ssize_t rv = write(connfd, wbuf, n - len);
        if(rv <= 0)
            return -1; //error
        //make sure no of bytes written is <= n
        assert((size_t)rv <= n);
        //increment len
        len += rv;
        //increment buffer pointer
        wbuf += rv;
    }
    return 0;
}

//redundant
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