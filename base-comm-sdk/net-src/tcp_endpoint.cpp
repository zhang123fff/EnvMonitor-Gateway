#include"../net-include/tcp_endpoint.h"
#include"../net-include/public_tool.h"
#include<stdexcept>

namespace ne{

    tcp_endpoint::tcp_endpoint() : sta_{false, 0}, recv_bytes(DEFAULT_MAX_RECV_BYTES){
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});
    }

    tcp_endpoint::tcp_endpoint(bool run) : sta_{false, 0}, recv_bytes(DEFAULT_MAX_RECV_BYTES){
        //channel的set只改function成员，不会失败，无需判断
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});

        if(!run) return;
        //创建socket，失败抛异常
        if(sock_.create_socket(AF_INET, SOCK_STREAM) == -1)
            throw std::runtime_error("tcp_endpoint::tcp_endpoint(bool run) : socket创建失败");
        //channel赋值fd
        ch_.set_fd(sock_.get_fd());
    }

    tcp_endpoint::~tcp_endpoint(){

    }

    //直接调用socket的bind/connect
    int tcp_endpoint::bind(const addr& ad){ 
        return sock_.bind(ad); 
    }

    int tcp_endpoint::connect(const addr& ad){ 
        return sock_.connect(ad); 
    }

    //加入事件循环
    int tcp_endpoint::add_to_eventloop(eventloop* lo){
        return ch_.add_to_eventloop(lo);
    }

    //关闭：从eventloop摘除，重置channel，关闭socket
    int tcp_endpoint::close(){
        if(ch_.detach_from_eventloop() == -1) return -1;
        ch_.init();
        return sock_.close();
    }

    void tcp_endpoint::reading_handle(){
        try{
            size_t res = 0;
            bool flag = false;
            std::vector<bytes> vec;
            std::vector<bytes> rec;

            if(!(bunpacker && reading && packer)) return;

            //每次recv最多读取recv_bytes字节，读取到空为止；recv_bytes为0则跳过读取
            size_t num = get_recv_bytes();
            if(num != 0){
                while(true){
                    size_t old = recv_buf.size();
                    recv_buf.resize(old + num);
                    ssize_t n = sock_.recv(recv_buf.data() + old, num, 0);
                    if(n == -1 && errno == EINTR){
                        recv_buf.resize(old);
                        continue;
                    }
                    if(n <= 0){
                        recv_buf.resize(old);
                        break;
                    }
                    recv_buf.resize(old + (size_t)n);
                }
            }

            //批量拆包
            res = bunpacker(recv_buf, vec);
            if(res == 0) return;

            //交上层
            reading(std::move(vec), rec);
            if(rec.empty()) return;

            for(auto& b : rec){
                //失败直接丢弃数据
                if(packer(b, send_buf)) flag = true;
            }
            if(flag) enable_write();
        }
        catch(...){
            //补上输出错误信息
        }

    }

    void tcp_endpoint::closing_handle(){
        //待完善要是失败了怎么办
        int res = ch_.detach_from_eventloop();
        if(res == -1) return;
        ch_.init();
        sock_.close();

        try{
            if(closing) closing();
        }
        catch(...){
            //补上错误输出
        }
    }

    void tcp_endpoint::writing_handle(){
        if(send_buf.empty()) {
            disable_write();
            return;
        }
        ssize_t res = sock_.send_all(send_buf);
        if(res <= 0) return;
        send_buf.erase(send_buf.begin(), send_buf.begin() + res);
        if(send_buf.empty()) disable_write();


    }

    void tcp_endpoint::error_handle(){
        //待完善要是失败了怎么办
        int res = ch_.detach_from_eventloop();
        if(res == -1) return;
        ch_.init();
        sock_.close();

        try{
            if(error) error();
        }
        catch(...){
            //补上错误输出
        }
    }

    //----- 事件/阻塞开关：不检查valid，直接调底层 -----
    int tcp_endpoint::enable_write(){ 
        return ch_.enable_write_event(); 
    }

    int tcp_endpoint::disable_write(){ 
        return ch_.disable_write_event(); 
    }

    int tcp_endpoint::enable_ET(){ 
        return ch_.enable_ET_event(); 
    }

    int tcp_endpoint::enable_unblock(){ 
        return sock_.set_non_block(); 
    }

    int tcp_endpoint::disable_unblock(){ 
        return sock_.set_block(); 
    }

    int tcp_endpoint::disable_ET(){ 
        return ch_.disable_ET_event(); 
    }

    int tcp_endpoint::enable_read(){ 
        return ch_.enable_read_event(); 
    }

    int tcp_endpoint::disable_read(){ 
        return ch_.disable_read_event(); 
    }

    bool tcp_endpoint::is_valid()const{ 
        return sock_.is_valid(); 
    }

    //重新合法化：socket无效则重建，不注入handle（注入在构造函数里做）
    bool tcp_endpoint::legalize(){
        if(sock_.is_valid()) return true;
        if(sock_.create_socket(AF_INET, SOCK_STREAM) == -1) return false;
        ch_.set_fd(sock_.get_fd());
        return true;
    }

    //function设置
    bool tcp_endpoint::set_reading(const deliver_upper& cb){ 
        return deliver_upper_copy(reading, cb); 
    }

    bool tcp_endpoint::set_closing(const call_back& cb){ 
        return call_back_copy(closing, cb); 
    }

    bool tcp_endpoint::set_writing(const call_back& cb){ 
        return call_back_copy(writing, cb); 
    }

    bool tcp_endpoint::set_error(const call_back& cb){ 
        return call_back_copy(error, cb); 
    }

    //设置单包拆包回调unpacker
    bool tcp_endpoint::set_unpacker(const data_unpacker& cb){
        return data_unpacker_copy(unpacker, cb);
    }

    //设置批量拆包回调bunpacker
    bool tcp_endpoint::set_bunpacker(const batch_data_unpacker& cb){
        return batch_data_unpacker_copy(bunpacker, cb);
    }

    //设置批量封包回调bpacker
    bool tcp_endpoint::set_bpacker(const batch_data_packer& cb){
        return batch_data_packer_copy(bpacker, cb);
    }

    //设置单包封包回调packer
    bool tcp_endpoint::set_packer(const data_packer& cb){
        return data_packer_copy(packer, cb);
    }

    //设置每次读取的字节数
    void tcp_endpoint::set_recv_bytes(size_t num){
        recv_bytes.store(num, std::memory_order_release);
    }

    //获取每次读取的字节数
    size_t tcp_endpoint::get_recv_bytes()const{
        return recv_bytes.load(std::memory_order_acquire);
    }

    channel* tcp_endpoint::get_channel(){ 
        return &ch_; 
    }

    int tcp_endpoint::get_fd(){ 
        return sock_.get_fd(); 
    }

}
