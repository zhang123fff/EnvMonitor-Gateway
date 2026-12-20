#include "serialport.h"

namespace ne{

    int serialport::get_fd()const{
        return fd_;
    }

    int serialport::set_non_block(){
        int res = fcntl(fd_, F_GETFL);
        if(res == -1) return -1;
        res = fcntl(fd_, F_SETFL, res | O_NONBLOCK);
        return res;

    }

    int serialport::set_block(){
        int res = fcntl(fd_, F_GETFL);
        if(res == -1) return -1;
        res = fcntl(fd_, F_SETFL, res & ~O_NONBLOCK);
        return res;
    }

    ssize_t serialport::write(const void *__buf, size_t __n, int __flags){
        return ::write(fd_, __buf, __n);
    }

    ssize_t serialport::read(void *__buf, size_t __n, int __flags){
        return ::read(fd_, __buf, __n);
    }

    //返回0代表对端关闭
    //返回-1代表参数错误，fd非法，resize抛出异常，第一次调用::read()失败
    //大于0代表读取了res个字节，但无法知道最后一次调用::read()返回什么值
    ssize_t serialport::read_all(bytes& meg, size_t num){
        if(!is_valid() || num == 0) return -1;
        try{
            meg.resize(num);
        }
        catch(std::exception& ex){
            //补上错误输出
            return -1;
        }
        ssize_t res = 0;
        ssize_t flag = 0;
        bool fir = false;
        while((size_t)res != num){
            flag = ::read(fd_, (void*)(meg.data() + res), num - res);
            if(flag <= 0){
                if(flag == -1 && errno == EINTR) continue;
                if(!fir) return flag;

                return res;
            }
            res += flag;
            fir = true;
        }
        return res;
    }

    //返回值代表实际发送，成功时为num
    //非阻塞，写失败则返回已写入的字节数
    ssize_t serialport::write_all(const bytes& meg, size_t num){
        if(!is_valid() || num == 0) return -1;
        if(num > meg.size()) return -1;
        ssize_t res = 0;
        ssize_t flag = 1;
        while((size_t)res != num){
            flag = ::write(fd_, (const void*)(meg.data() + res), num - res);
            if(flag <= 0){
                //补上错误输出
                if(flag == -1 && errno == EINTR) continue;
                return res;
            }
            res += flag;
        }
        return res;
    }

    int serialport::close(){
        int res = ::close(fd_);
        fd_ = -1;
        return res;
    }

    bool serialport::is_valid()const{
        return fd_ != -1;
    }

    void serialport::set_fd(int fd){
        if(is_valid())::close(fd_);
        fd_ = fd;
    }

    int serialport::is_blocking()const{
        int flag = fcntl(fd_, F_GETFL, 0);
        if(flag == -1) return -1;

        return (flag & O_NONBLOCK) == 0;
    }

    bool serialport::open(const std::string& path, int flags){
        if(fd_ != -1) return false;                 // 已经打开了
        fd_ = ::open(path.c_str(), flags);
        return fd_ != -1;                           // 失败时 ::open 返回 -1
    }

    serialport::serialport(){
        fd_ = -1;
    }

    serialport::serialport(int fd){
        fd_ = fd;
    }

    serialport::~serialport(){
        if(fd_ != -1) ::close(fd_);
    }

    serialport::serialport(serialport&& others)noexcept{
        fd_ = others.fd_;
        others.fd_ = -1;
    }

    serialport& serialport::operator=(serialport&& others)noexcept{
        if(this == &others) return *this;
        if(fd_ != -1) ::close(fd_);
        fd_ = others.fd_;
        others.fd_ = -1;
        return *this;
    }

}
