#pragma once
#include<termios.h>
#include<fcntl.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<errno.h>
#include<string>
#include<cstdint>
#include"name.h"

namespace ne{

    class serialport{
        private:
            int fd_ = -1;
        
        public:
            //注意fd只能暴露给某些类型，谨慎使用
            int get_fd()const;

            int set_non_block();

            int set_block();

            ssize_t write(const void *__buf, size_t __n, int __flags = 0);

            ssize_t read(void *__buf, size_t __n, int __flags = 0);

            ssize_t read_all(bytes& meg, size_t num);

            ssize_t write_all(const bytes& meg, size_t num);

            int close();

            bool is_valid()const;

            void set_fd(int fd);
            
            int is_blocking()const;

            bool open(const std::string& path, int flags);

        public:
            serialport();

            serialport(int fd);

            ~serialport();

            serialport(const serialport& others) = delete;

            serialport(serialport&& others)noexcept;

            serialport& operator=(const serialport& others) = delete;

            serialport& operator=(serialport&& others)noexcept;

           











    };













}