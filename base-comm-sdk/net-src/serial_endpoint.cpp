#include"serial_endpoint.h"
#include"public_tool.h"
#include<stdexcept>

namespace ne{

    //默认构造：不打开串口，只把本层handle注入channel
    serial_endpoint::serial_endpoint()
        : sta_{false, 0}, 
        recv_bytes(DEFAULT_MAX_RECV_BYTES){
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});
    }

    //带路径构造：先注入本层handle，再打开串口并把fd赋给channel
    serial_endpoint::serial_endpoint(const std::string& path) 
        : path_(path), 
        sta_{false, 0}, 
        recv_bytes(DEFAULT_MAX_RECV_BYTES){
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});

        //打开串口，失败抛异常
        if(!por_.open(path_, O_RDWR | O_NOCTTY | O_NONBLOCK))
            throw std::runtime_error("serial_endpoint::serial_endpoint(const std::string& path) : 串口打开失败");
        //channel赋值fd
        ch_.set_fd(por_.get_fd());
    }

    serial_endpoint::~serial_endpoint(){

    }

    //加入事件循环
    int serial_endpoint::add_to_eventloop(eventloop* lo){
        return ch_.add_to_eventloop(lo);
    }

    //关闭：从eventloop摘除，重置channel，关闭串口
    int serial_endpoint::close(){
        if(ch_.detach_from_eventloop() == -1) return -1;
        ch_.init();
        return por_.close();
    }

    void serial_endpoint::reading_handle(){
        try{
            size_t res = 0;
            bool flag = false;
            std::vector<bytes> vec;
            std::vector<bytes> rec;

            if(!(bunpacker && reading && packer)) return;

            //每次read最多读取recv_bytes字节，读取到空为止；recv_bytes为0则跳过读取
            size_t num = get_recv_bytes();
            if(num != 0){
                while(true){
                    size_t old = recv_buf.size();
                    recv_buf.resize(old + num);
                    ssize_t n = por_.read(recv_buf.data() + old, num, 0);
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

    void serial_endpoint::closing_handle(){
        //待完善要是失败了怎么办
        int res = ch_.detach_from_eventloop();
        if(res == -1) return;
        ch_.init();
        por_.close();

        try{
            if(closing) closing();
        }
        catch(...){
            //补上错误输出
        }
    }

    void serial_endpoint::writing_handle(){
        if(send_buf.empty()){
            disable_write();
            return;
        }
        ssize_t res = por_.write_all(send_buf, send_buf.size());
        if(res <= 0) return;
        send_buf.erase(send_buf.begin(), send_buf.begin() + res);
        if(send_buf.empty()) disable_write();
    }

    void serial_endpoint::error_handle(){
        //待完善要是失败了怎么办
        int res = ch_.detach_from_eventloop();
        if(res == -1) return;
        ch_.init();
        por_.close();

        try{
            if(error) error();
        }
        catch(...){
            //补上错误输出
        }
    }

    //开启channel写事件
    int serial_endpoint::enable_write(){
        return ch_.enable_write_event();
    }

    //关闭channel写事件
    int serial_endpoint::disable_write(){
        return ch_.disable_write_event();
    }

    //开启channel边缘触发
    int serial_endpoint::enable_ET(){
        return ch_.enable_ET_event();
    }

    //设置串口非阻塞
    int serial_endpoint::enable_unblock(){
        return por_.set_non_block();
    }

    //设置串口阻塞
    int serial_endpoint::disable_unblock(){
        return por_.set_block();
    }

    //关闭channel边缘触发
    int serial_endpoint::disable_ET(){
        return ch_.disable_ET_event();
    }

    //开启channel读事件
    int serial_endpoint::enable_read(){
        return ch_.enable_read_event();
    }

    //关闭channel读事件
    int serial_endpoint::disable_read(){
        return ch_.disable_read_event();
    }

    //串口是否有效
    bool serial_endpoint::is_valid()const{
        return por_.is_valid();
    }

    //重新合法化：串口无效时用保存的path重新打开
    bool serial_endpoint::legalize(){
        if(por_.is_valid()) return true;
        if(!por_.open(path_, O_RDWR | O_NOCTTY | O_NONBLOCK)) return false;
        ch_.set_fd(por_.get_fd());
        return true;
    }

    //设置上层数据投递回调reading
    bool serial_endpoint::set_reading(const deliver_upper& cb){
        return deliver_upper_copy(reading, cb);
    }

    //设置上层关闭回调closing
    bool serial_endpoint::set_closing(const call_back& cb){
        return call_back_copy(closing, cb);
    }

    //设置上层写回调writing
    bool serial_endpoint::set_writing(const call_back& cb){
        return call_back_copy(writing, cb);
    }

    //设置上层错误回调error
    bool serial_endpoint::set_error(const call_back& cb){
        return call_back_copy(error, cb);
    }

    //设置单包拆包回调unpacker
    bool serial_endpoint::set_unpacker(const data_unpacker& cb){
        return data_unpacker_copy(unpacker, cb);
    }

    //设置批量拆包回调bunpacker
    bool serial_endpoint::set_bunpacker(const batch_data_unpacker& cb){
        return batch_data_unpacker_copy(bunpacker, cb);
    }

    //设置批量封包回调bpacker
    bool serial_endpoint::set_bpacker(const batch_data_packer& cb){
        return batch_data_packer_copy(bpacker, cb);
    }

    //设置单包封包回调packer
    bool serial_endpoint::set_packer(const data_packer& cb){
        return data_packer_copy(packer, cb);
    }

    //设置每次读取的字节数
    void serial_endpoint::set_recv_bytes(size_t num){
        recv_bytes.store(num, std::memory_order_release);
    }

    //获取每次读取的字节数
    size_t serial_endpoint::get_recv_bytes()const{
        return recv_bytes.load(std::memory_order_acquire);
    }

    //设置串口路径
    bool serial_endpoint::set_path(const std::string& path){
        try{
            path_ = path;
            return true;
        }
        catch(std::exception& ex){
            //补上错误输出
            return false;
        }
    }

    //获取串口路径
    const std::string& serial_endpoint::get_path()const noexcept{
        return path_;
    }

    //获取channel指针（谨慎使用）
    channel* serial_endpoint::get_channel(){
        return &ch_;
    }

    //获取串口的fd（谨慎使用）
    int serial_endpoint::get_fd(){
        return por_.get_fd();
    }

}
