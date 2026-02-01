#include <stdio.h>      // printf, perror
#include <stdlib.h>     // exit
#include <string.h>     // strlen, memset
#include <unistd.h>     // read, write, close
#include <sys/socket.h> // socket, bind, listen, accept, connect
#include <netinet/in.h> // sockaddr_in, INADDR_*
#include<assert.h>
#include<errno.h>

static int32_t query(int fd, const char* text);
static int32_t read_full(int connfd, char *rbuf, size_t n);
static int32_t write_all(int connfd, char *wbuf, size_t n);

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
        perror("connect() error");
        exit(1);
    }

    //send multiple requests (queries)
    int32_t err = query(fd, "First message");
    if(err)
        goto L_DONE;
    
    
    err = query(fd, "Second message");
    if(err)
        goto L_DONE;

L_DONE:
    close(fd);
    return 0;
}

const size_t k_max_msg = 4096;

static int32_t query(int fd, const char* text) {
    //create a write buffer
    char wbuf[4 + k_max_msg];
    
    //get the size of msg
    uint32_t len = (uint32_t)strlen(text);
    if(len >= k_max_msg) {
        perror("Message too long");
        return -1;
    }

    //store the 4-byte header first
    memcpy(wbuf, &len, 4); //assume little endian

    //copy the text in write buffer
    memcpy(wbuf + 4, text, len);

    //write the message
    ssize_t rv = write_all(fd, wbuf, 4 + len);
    if(rv == -1) {
        perror("write error()");
        return rv;
    }

    //receive response

    //create read buffer
    char rbuf[4 + k_max_msg];

    //4-byte header
    errno = 0;
    int32_t err = read_full(fd, rbuf, 4);
    if(err) {
        perror(errno == 0 ? "EOF" : "read() error");
        return err;
    }
    len = 0;
    memcpy(&len, rbuf, 4);

    //if incoming msg is too long for buffer
    if(len > k_max_msg) {
        perror("Too long");
        return -1;
    }

    //response body
    err = read_full(fd, &rbuf[4], len);
    if(err) {
        perror("read() error");
        return err;
    }

    //do something
    printf("Server says: %.*s", len, &rbuf[4]);
    
    return 0;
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