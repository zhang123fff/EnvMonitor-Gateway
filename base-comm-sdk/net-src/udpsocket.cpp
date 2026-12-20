#include"../net-include/udpsocket.h"
#include<stdexcept>
#include<cstring>

namespace ne{

    //一次接收缓冲的默认大小：UDP 单个数据报理论上限 65507 字节
    static constexpr size_t UDP_RECV_MAX = 65536;

    udpsocket::udpsocket(){

    }

    //注意这是fd的所有权转移
    udpsocket::udpsocket(int fd){
        fd_ = fd;
    }

    udpsocket::udpsocket(sa_family_t fa){
        fd_ = ::socket(fa, SOCK_DGRAM, 0);
    }

    //默认bind
    udpsocket::udpsocket(const addr& ad){
        fd_ = ::socket(ad.get_fa_(), SOCK_DGRAM, 0);
        if(fd_ == -1) throw std::runtime_error(
            "udpsocket::udpsocket(const addr& ad) : fd为-1");

        sockaddr_in tmp;
        bool got = ad.write_all_info_into_sockaddr(tmp);
        int res = got ? ::bind(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in)) : -1;

        if(res == -1){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(const addr& ad) : socket bind失败");
        }
    }

    udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num){
        fd_ = ::socket(fa, SOCK_DGRAM, 0);
        if(fd_ == -1) throw std::runtime_error(
            "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num) : fd为-1");

        addr ad;
        if(!ad.write_all_info_into_addr(ip, port_num, fa, SOCK_DGRAM)){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num) : ip信息写入失败");
        }

        sockaddr_in tmp;
        bool got = ad.write_all_info_into_sockaddr(tmp);
        int res = got ? ::bind(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in)) : -1;

        if(res == -1){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num) : socket bind失败");
        }
    }

    //is_acc为true：bind（本端监听）；为false：connect（连上对端）
    udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num, bool is_acc){
        fd_ = ::socket(fa, SOCK_DGRAM, 0);
        if(fd_ == -1) throw std::runtime_error(
            "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num, bool is_acc) : fd为-1");

        addr ad;
        if(!ad.write_all_info_into_addr(ip, port_num, fa, SOCK_DGRAM)){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num, bool is_acc) : ip信息写入失败");
        }

        sockaddr_in tmp;
        bool got = ad.write_all_info_into_sockaddr(tmp);
        int res = got ? (is_acc ? ::bind(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in))
                                : ::connect(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in))) : -1;

        if(res == -1){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(sa_family_t fa, const std::string& ip, in_port_t port_num, bool is_acc) : bind/connect失败");
        }
    }

    udpsocket::udpsocket(const addr& ad, bool is_acc){
        fd_ = ::socket(ad.get_fa_(), SOCK_DGRAM, 0);
        if(fd_ == -1) throw std::runtime_error(
            "udpsocket::udpsocket(const addr& ad, bool is_acc) : fd为-1");

        sockaddr_in tmp;
        bool got = ad.write_all_info_into_sockaddr(tmp);
        int res = got ? (is_acc ? ::bind(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in))
                                : ::connect(fd_, (sockaddr*)&tmp, sizeof(sockaddr_in))) : -1;

        if(res == -1){
            ::close(fd_);
            fd_ = -1;
            throw std::runtime_error(
                "udpsocket::udpsocket(const addr& ad, bool is_acc) : bind/connect失败");
        }
    }

    udpsocket::~udpsocket(){
        if(fd_ != -1) ::close(fd_);
    }

    udpsocket::udpsocket(udpsocket&& others)noexcept{
        fd_ = others.fd_;
        others.fd_ = -1;
    }

    udpsocket& udpsocket::operator=(udpsocket&& others)noexcept{
        if(this == &others) return *this;
        if(fd_ != -1) ::close(fd_);
        fd_ = others.fd_;
        others.fd_ = -1;
        return *this;
    }

    int udpsocket::get_fd()const{
        return fd_;
    }

    //底层接口：参数合法性全部交给 ::bind
    int udpsocket::bind(const sockaddr* ad, socklen_t len){
        return ::bind(fd_, ad, len);
    }

    //底层接口：参数合法性全部交给 ::connect
    int udpsocket::connect(const sockaddr* ad, socklen_t len){
        return ::connect(fd_, ad, len);
    }

    int udpsocket::bind(const addr& ad){
        sockaddr_in tmp;
        if(!ad.write_all_info_into_sockaddr(tmp)) return -1;
        return bind((sockaddr*)&tmp, sizeof(sockaddr_in));
    }

    //addr参数：转成sockaddr_in后调用原生connect
    int udpsocket::connect(const addr& ad){
        sockaddr_in tmp;
        if(!ad.write_all_info_into_sockaddr(tmp)) return -1;
        return connect((sockaddr*)&tmp, sizeof(sockaddr_in));
    }

    /*废弃函数



    //发送一个 UDP 数据报，num == 0 时发空包
    //返回值：实际发送的字节数；-1 出错，具体看 errno
    ssize_t udpsocket::sendto(const bytes& meg, size_t num, const addr& ad){
        if(!is_valid() || num > meg.size()) return -1;

        sockaddr* tmp = nullptr;
        socklen_t len = 0;
        if(!ad.get_sockaddr(&tmp, &len)) return -1;

        ssize_t res = ::sendto(fd_, meg.data(), num, 0, tmp, len);
        free(tmp);
        return res;
    }
    //接收一个 UDP 数据报，并把来源地址写进 ad
    //返回>0：收到的字节数；返回0：收到空数据报；返回-1：出错，具体看 errno
    ssize_t udpsocket::recvfrom(bytes& meg, addr& ad){
        if(!is_valid()) return -1;

        try{
            meg.resize(UDP_RECV_MAX);
        }
        catch(std::exception& ex){
            //补上错误输出
            return -1;
        }

        sockaddr_storage src;
        socklen_t src_len = sizeof(src);
        ssize_t res = ::recvfrom(fd_, meg.data(), meg.size(), 0,
                                 (sockaddr*)&src, &src_len);
        if(res < 0){
            meg.clear();
            return -1;
        }
        meg.resize((size_t)res);

        //回填来源地址
        if(src.ss_family == AF_INET){
            const sockaddr_in* sin = (const sockaddr_in*)&src;
            char ip[INET_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET, &sin->sin_addr, ip, sizeof(ip));
            ad.set_ip(ip);
            ad.set_port_num(ntohs(sin->sin_port));
            ad.set_sa_family(AF_INET);
            ad.set_socktype(SOCK_DGRAM);
        }
        else if(src.ss_family == AF_INET6){
            const sockaddr_in6* sin6 = (const sockaddr_in6*)&src;
            char ip[INET6_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET6, &sin6->sin6_addr, ip, sizeof(ip));
            ad.set_ip(ip);
            ad.set_port_num(ntohs(sin6->sin6_port));
            ad.set_sa_family(AF_INET6);
            ad.set_socktype(SOCK_DGRAM);
        }
        return res;
    }

    */
   
    //底层接口：参数合法性全部交给 ::sendto（num == 0 会发空数据报）
    ssize_t udpsocket::sendto(const void* buf, size_t num, int flags, const sockaddr* ad, socklen_t len){
        return ::sendto(fd_, buf, num, flags, ad, len);
    }

    //底层接口：参数合法性全部交给 ::recvfrom
    ssize_t udpsocket::recvfrom(void* buf, size_t num, int flags, sockaddr* ad, socklen_t* len){
        return ::recvfrom(fd_, buf, num, flags, ad, len);
    }

    //底层接口：参数合法性全部交给 ::send（num == 0 相当于发空数据报）
    ssize_t udpsocket::send(const void* buf, size_t num, int flags){
        return ::send(fd_, buf, num, flags);
    }

    //底层接口：参数合法性全部交给 ::recv
    ssize_t udpsocket::recv(void* buf, size_t num, int flags){
        return ::recv(fd_, buf, num, flags);
    }

    int udpsocket::set_non_block(){
        int flag = fcntl(fd_, F_GETFL, 0);
        if(flag == -1) return -1;
        return fcntl(fd_, F_SETFL, flag | O_NONBLOCK);
    }

    int udpsocket::set_block(){
        int flag = fcntl(fd_, F_GETFL, 0);
        if(flag == -1) return -1;
        return fcntl(fd_, F_SETFL, flag & ~O_NONBLOCK);
    }

    int udpsocket::close(){
        int res = ::close(fd_);
        fd_ = -1;
        return res;
    }

    bool udpsocket::is_valid()const{
        return fd_ != -1;
    }

    //不管fd是什么都直接赋值
    //外部保证fd为-1或者有效的fd
    void udpsocket::set_fd(int fd){
        if(fd_ != -1) ::close(fd_);
        fd_ = fd;
    }

    int udpsocket::is_blocking()const{
        int flag = fcntl(fd_, F_GETFL, 0);
        if(flag == -1) return -1;
        return (flag & O_NONBLOCK) == 0;
    }

    int udpsocket::create_socket(sa_family_t fa){
        if(!is_valid()){
            fd_ = ::socket(fa, SOCK_DGRAM, 0);
        }
        return fd_;
    }

    int udpsocket::get_socket_error(int& res){
        socklen_t len = sizeof(res);
        return getsockopt(fd_, SOL_SOCKET, SO_ERROR, &res, &len);
    }

    //获取termios
    int udpsocket::get_termio(termios& t)const{
        return tcgetattr(fd_, &t);
    }

    //设置termios
    int udpsocket::set_termio(const termios& t){
        return tcsetattr(fd_, TCSANOW, &t);
    }

}
