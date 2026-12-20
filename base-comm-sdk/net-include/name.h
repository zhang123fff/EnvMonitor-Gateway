#pragma once
#include<sys/socket.h>
#include<fcntl.h>
#include<sys/epoll.h>
#include<netdb.h>
#include<errno.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<iostream>
#include<vector>
#include<unistd.h>
#include<memory>
#include<functional>
#include<map>

namespace ne{

    class socket;
    class udpsocket;
    struct recv_stage;

    using byte = uint8_t;
    using bytes = std::vector<byte>;
    using call_back = std::function<void()>;
    
    //批量拆包：从 bytes& 里按协议拆出所有完整包，拆出的数据从 bytes& 里移除并放到第二个参数，
    //返回值是成功拆出的包数
    using batch_data_unpacker = std::function<size_t(bytes&, std::vector<bytes>&)>;

    using data_unpacker = std::function<bool(bytes&, std::vector<bytes>&)>;

    //数据投递：把拆好的应用层包（vector<bytes>）交上层，上层把处理结果放到第二个参数，
    //异步时第二个参数为空，目前不考虑失败
    using deliver_upper = std::function<void(std::vector<bytes>&&, std::vector<bytes>&)>;

    //协议接收：按协议（配合 recv_stage 状态）从 socket 接收协议数据到第一个参数(bytes&)，
    //返回本次接收的字节数（0表示没读到）
    //默认socket接收
    using pack_recv = std::function<size_t(bytes&, socket&, recv_stage&)>;

    //报文封装：把一个 bytes 数据整体按传输协议封装成一个报文，追加到第二个参数(bytes&)后面，
    //返回是否成功
    using data_packer = std::function<bool(const bytes&, bytes&)>;

    using batch_data_packer = std::function<size_t(const bytes&, bytes&)>;

    using pack_udpsocket_recv = std::function<size_t(std::vector<bytes>&, udpsocket&)>;

    using batch_data_udpsocket_packer = std::function<size_t(const std::vector<bytes>&, std::vector<bytes>&)>; 

    using batch_data_udpsocket_unpacker = std::function<size_t(std::vector<bytes>&)>;

}
