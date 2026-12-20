#pragma once
#include<sys/socket.h>
#include<sys/types.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<unistd.h>
#include<fcntl.h>
#include<termios.h>
#include<errno.h>
#include<string>
#include<cstdint>
#include"name.h"
#include"addr.h"

namespace ne{

    class udpsocket{
        private:
            int fd_ = -1;

        public:
            //注意fd只能暴露给某些类型，谨慎使用
            int get_fd()const;

            int bind(const sockaddr* ad, socklen_t len);

            int connect(const sockaddr* ad, socklen_t len);

            int bind(const addr& ad);

            int connect(const addr& ad);

            //ssize_t sendto(const bytes& meg, size_t num, const sockaddr* ad, socklen_t len);

            ssize_t sendto(const void* buf, size_t num, int flags, const sockaddr* ad, socklen_t len);

            int set_non_block();

            int set_block();

            //ssize_t recvfrom(bytes& meg, addr& ad);

            ssize_t recvfrom(void* buf, size_t num, int flags, sockaddr* ad, socklen_t* len);

            ssize_t send(const void* buf, size_t num, int flags);

            ssize_t recv(void* buf, size_t num, int flags);

            int close();

            bool is_valid()const;

            void set_fd(int fd);
            
            int is_blocking()const;

            int create_socket(sa_family_t fa);
            
            int get_socket_error(int& res);

            int get_termio(termios& t)const;

            int set_termio(const termios& t);

        public:
            udpsocket();

            udpsocket(int fd);

            udpsocket(sa_family_t fa);

            udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num);

            udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num, bool is_acc);

            udpsocket(const addr& ad, bool is_acc);

            udpsocket(const addr& ad);

            ~udpsocket();

            udpsocket(const udpsocket& others) = delete;

            udpsocket(udpsocket&& others)noexcept;

            udpsocket& operator=(const udpsocket& others) = delete;

            udpsocket& operator=(udpsocket&& others)noexcept;


    };

}