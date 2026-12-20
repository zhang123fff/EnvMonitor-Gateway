#include"udp_endpoint.h"
#include"public_tool.h"
#include<stdexcept>
#include<cstdlib>
#include<cstring>

namespace ne{


    //默认构造：不创建socket，只把本层handle注入channel
    udp_endpoint::udp_endpoint() : ad_buf(nullptr), len_(0){
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});
    }

    //带参构造：先注入本层handle（不管fd是否合法），run为true时创建socket并把fd赋给channel
    udp_endpoint::udp_endpoint(bool run) : ad_buf(nullptr), len_(0){
        ch_.set_reading([this](){reading_handle();});
        ch_.set_writing([this](){writing_handle();});
        ch_.set_closing([this](){closing_handle();});
        ch_.set_error([this](){error_handle();});

        if(!run) return;
        //创建socket，失败抛异常
        sa_family_t fa = AF_INET;
        if(sock_.create_socket(fa) == -1)
            throw std::runtime_error("udp_endpoint::udp_endpoint(bool run) : socket创建失败");
        //channel赋值fd
        ch_.set_fd(sock_.get_fd());
        //根据地址族创建sockaddr空间并初始化
        if(fa == AF_INET){
            ad_buf = (sockaddr*)malloc(sizeof(sockaddr_in));
            len_ = sizeof(sockaddr_in);
        }
        else{
            ad_buf = (sockaddr*)malloc(sizeof(sockaddr_in6));
            len_ = sizeof(sockaddr_in6);
        }
        if(!ad_buf)
            throw std::runtime_error("udp_endpoint::udp_endpoint(bool run) : sockaddr空间分配失败");
        memset(ad_buf, 0, len_);
    }

    udp_endpoint::~udp_endpoint(){
        free(ad_buf);
    }

    //绑定：已绑定直接返回-1，成功则设置binding
    int udp_endpoint::bind(const addr& ad){
        return sock_.bind(ad);
    }

    //关闭：从eventloop摘除，重置channel，关闭socket，复位binding
    int udp_endpoint::close(){
        if(ch_.detach_from_eventloop() == -1) return -1;
        ch_.init();
        return sock_.close();
    }

    //加入事件循环
    int udp_endpoint::add_to_eventloop(eventloop* lo){
        return ch_.add_to_eventloop(lo);
    }

    //获取termios（转调sock_）
    int udp_endpoint::get_termio(termios& t)const{
        return sock_.get_termio(t);
    }

    //设置termios（转调sock_）
    int udp_endpoint::set_termio(const termios& t){
        return sock_.set_termio(t);
    }

    //把addr和bytes成对压入send_buf
    bool udp_endpoint::push_addr_and_bytes_into_send_buf(addr&& ad, bytes&& bys){
        try{
            send_ad.push_back(std::move(ad));
        }
        catch(std::exception& ex){
            fprintf(stderr, "udp_endpoint::push_addr_and_bytes_into_send_buf : send_ad入队抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
        try{
            send_buf.push_back(std::move(bys));
        }
        catch(std::exception& ex){
            send_ad.pop_back();
            fprintf(stderr, "udp_endpoint::push_addr_and_bytes_into_send_buf : send_buf入队抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
        return true;
    }

    //从send_buf尾部弹出成对的addr和bytes
    bool udp_endpoint::pop_addr_and_bytes_out_of_send_buf(addr& ad, bytes& bys){
        if(send_ad.empty() || send_buf.empty()) return false;
        ad = std::move(send_ad.back());
        bys = std::move(send_buf.back());
        send_ad.pop_back();
        send_buf.pop_back();
        return true;
    }

    //把addr和bytes成对压入recv_buf
    bool udp_endpoint::push_addr_and_bytes_into_recv_buf(addr&& ad, bytes&& bys){
        try{
            recv_ad.push_back(std::move(ad));
        }
        catch(std::exception& ex){
            fprintf(stderr, "udp_endpoint::push_addr_and_bytes_into_recv_buf : recv_ad入队抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
        try{
            recv_buf.push_back(std::move(bys));
        }
        catch(std::exception& ex){
            recv_ad.pop_back();
            fprintf(stderr, "udp_endpoint::push_addr_and_bytes_into_recv_buf : recv_buf入队抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
        return true;
    }

    //从recv_buf尾部弹出成对的addr和bytes
    bool udp_endpoint::pop_addr_and_bytes_out_of_recv_buf(addr& ad, bytes& bys){
        if(recv_ad.empty() || recv_buf.empty()) return false;
        ad = std::move(recv_ad.back());
        bys = std::move(recv_buf.back());
        recv_ad.pop_back();
        recv_buf.pop_back();
        return true;
    }

    void udp_endpoint::reading_handle(){
        try{
            std::vector<bytes> rec;

            if(!(reading && unpacker && packer)) return;

            //循环探测并接收数据报
            while(true){
                //先探测数据报长度
                ssize_t len = sock_.recvfrom(nullptr, 0, MSG_PEEK | MSG_TRUNC, nullptr, nullptr);
                if(len <= 0) break;

                //按探测到的长度扩展缓冲
                bytes buf;
                buf.resize((size_t)len);

                //接收数据与来源地址
                ssize_t got = sock_.recvfrom(buf.data(), buf.size(), 0, ad_buf, &len_);
                if(got <= 0) break;
                buf.resize((size_t)got);

                //把来源sockaddr翻译进addr，失败也没关系
                addr from;
                from.write_sockaddr_into_addr(*ad_buf, len_);

                //加入recv_buf与recv_ad，失败则丢弃该包与addr
                if(!push_addr_and_bytes_into_recv_buf(std::move(from), std::move(buf))) continue;
            }

            //处理收到的数据报：拆包，交上层，封包，放入发送队列
            while(true){
                addr to;
                bytes bys;
                if(!pop_addr_and_bytes_out_of_recv_buf(to, bys)) break;

                std::vector<bytes> vec;
                if(!unpacker(bys, vec)) continue;
                if(vec.empty()) continue;

                rec.clear();
                reading(std::move(vec), rec);
                if(rec.empty()) continue;

                bytes out;
                for(auto& b : rec){
                    if(!packer(b, out)) continue;
                }
                if(out.empty()) continue;

                push_addr_and_bytes_into_send_buf(std::move(to), std::move(out));
                enable_write();
            }
        }
        catch(...){
            //补上错误信息输出
        }

    }

    void udp_endpoint::closing_handle(){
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

    void udp_endpoint::writing_handle(){
        try{
            while(!send_buf.empty()){
                addr to;
                bytes bys;
                if(!pop_addr_and_bytes_out_of_send_buf(to, bys)) break;

                //把目标地址写进ad_buf
                if(to.get_fa_() == AF_INET){
                    if(!to.write_all_info_into_sockaddr(*(sockaddr_in*)ad_buf)) break;
                }
                else if(to.get_fa_() == AF_INET6){
                    sockaddr_in6* tmp = (sockaddr_in6*)ad_buf;
                    memset(tmp, 0, sizeof(sockaddr_in6));
                    tmp->sin6_family = AF_INET6;
                    tmp->sin6_port = htons(to.get_ports());
                    if(inet_pton(AF_INET6, to.get_ip().c_str(), &tmp->sin6_addr) != 1) break;
                }
                else break;

                ssize_t res = sock_.sendto(bys.data(), bys.size(), 0, ad_buf, len_);
                if(res < 0){
                    //发送失败（含EAGAIN），放回队列等下次写事件
                    push_addr_and_bytes_into_send_buf(std::move(to), std::move(bys));
                    break;
                }
            }
            if(send_buf.empty()) disable_write();
        }
        catch(...){
            //补上错误输出
        }
    }

    void udp_endpoint::error_handle(){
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

    //开启channel写事件
    int udp_endpoint::enable_write(){
        return ch_.enable_write_event();
    }

    //关闭channel写事件
    int udp_endpoint::disable_write(){
        return ch_.disable_write_event();
    }

    //开启channel边缘触发
    int udp_endpoint::enable_ET(){
        return ch_.enable_ET_event();
    }

    //设置socket非阻塞
    int udp_endpoint::enable_unblock(){
        return sock_.set_non_block();
    }

    //设置socket阻塞
    int udp_endpoint::disable_unblock(){
        return sock_.set_block();
    }

    //关闭channel边缘触发
    int udp_endpoint::disable_ET(){
        return ch_.disable_ET_event();
    }

    //开启channel读事件
    int udp_endpoint::enable_read(){
        return ch_.enable_read_event();
    }

    //关闭channel读事件
    int udp_endpoint::disable_read(){
        return ch_.disable_read_event();
    }

    //socket是否有效
    bool udp_endpoint::is_valid()const{
        return sock_.is_valid();
    }

    //重新合法化：socket无效则重建socket并把fd赋给channel，并重新分配sockaddr空间
    bool udp_endpoint::legalize(){
        if(sock_.is_valid()) return true;
        sa_family_t fa = AF_INET;
        if(sock_.create_socket(fa) == -1) return false;
        ch_.set_fd(sock_.get_fd());
        free(ad_buf);
        ad_buf = nullptr;
        if(fa == AF_INET){
            ad_buf = (sockaddr*)malloc(sizeof(sockaddr_in));
            len_ = sizeof(sockaddr_in);
        }
        else{
            ad_buf = (sockaddr*)malloc(sizeof(sockaddr_in6));
            len_ = sizeof(sockaddr_in6);
        }
        if(!ad_buf){
            len_ = 0;
            return false;
        }
        memset(ad_buf, 0, len_);
        return true;
    }

    //设置上层数据投递回调reading
    bool udp_endpoint::set_reading(const deliver_upper& cb){
        return deliver_upper_copy(reading, cb);
    }

    //设置上层关闭回调closing
    bool udp_endpoint::set_closing(const call_back& cb){
        return call_back_copy(closing, cb);
    }

    //设置上层写回调writing
    bool udp_endpoint::set_writing(const call_back& cb){
        return call_back_copy(writing, cb);
    }

    //设置上层错误回调error
    bool udp_endpoint::set_error(const call_back& cb){
        return call_back_copy(error, cb);
    }

    //设置单包拆包回调unpacker
    bool udp_endpoint::set_unpacker(const data_unpacker& cb){
        return data_unpacker_copy(unpacker, cb);
    }

    //设置批量拆包回调bunpacker
    bool udp_endpoint::set_bunpacker(const batch_data_unpacker& cb){
        return batch_data_unpacker_copy(bunpacker, cb);
    }

    //设置批量封包回调bpacker
    bool udp_endpoint::set_bpacker(const batch_data_packer& cb){
        return batch_data_packer_copy(bpacker, cb);
    }

    //设置单包封包回调packer
    bool udp_endpoint::set_packer(const data_packer& cb){
        return data_packer_copy(packer, cb);
    }

    //获取channel指针（谨慎使用）
    channel* udp_endpoint::get_channel(){
        return &ch_;
    }

    //获取socket的fd（谨慎使用）
    int udp_endpoint::get_fd(){
        return sock_.get_fd();
    }

}
