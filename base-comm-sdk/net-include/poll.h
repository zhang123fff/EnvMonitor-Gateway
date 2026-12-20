#pragma once
#include<sys/socket.h>
#include<fcntl.h>
#include<sys/epoll.h>
#include<sys/poll.h>
#include<netdb.h>
#include<errno.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<iostream>
#include<vector>
#include<unistd.h>
#include<memory>
#include<cstring>
#include<map>

namespace ne{

    class poll{    
        private:
            std::map<int, pollfd> fds_;    

        public:
            static int poll_(pollfd* fds, nfds_t nfds, int timeout);

            int poll_wait(int timeout);

            bool add_pollfd(int fd);

            bool remove_pollfd(int fd);

            void clear();




    };


















}