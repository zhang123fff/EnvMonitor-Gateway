#pragma once
#include<vector>
#include<functional>
#include<map>
#include<iostream>
#include"channel.h"
#include"name.h"
#include"endpoint.h"
#include"udpsocket.h"

namespace ne{

    class udp_endpoint : public endpoint{
        private:
            udpsocket sock_;
            channel ch_;

            sockaddr* ad_buf;
            socklen_t len_;

            std::vector<addr> recv_ad;
            std::vector<addr> send_ad;
            std::vector<bytes> recv_buf;
            std::vector<bytes> send_buf;

            deliver_upper reading;
            call_back writing;
            call_back closing;
            call_back error;

            //pack_udpsocket_recv prec;
            //batch_data_udpsocket_unpacker unpacker;
            //batch_data_udpsocket_packer packer;
            data_packer packer;
            data_unpacker unpacker;
            batch_data_packer bpacker;
            batch_data_unpacker bunpacker;

        private:
            bool push_addr_and_bytes_into_send_buf(addr&& ad, bytes&& bys);

            bool pop_addr_and_bytes_out_of_send_buf(addr& ad, bytes& bys);

            bool push_addr_and_bytes_into_recv_buf(addr&& ad, bytes&& bys);

            bool pop_addr_and_bytes_out_of_recv_buf(addr& ad, bytes& bys);

        protected:
            void reading_handle()override;

            void closing_handle()override;

            void writing_handle()override;

            void error_handle()override;

            //!!!注意要谨慎使用，channel所有权属于acceptor
            channel* get_channel()override;

            //!!!注意要谨慎使用，fd所有权属于acceptor
            int get_fd()override;

        public:
            int enable_write()override;

            int disable_write()override;

            int enable_ET()override;

            int enable_unblock()override;

            int disable_unblock()override;

            int disable_ET()override;

            int enable_read()override;

            int disable_read()override;

            bool is_valid()const override;

            bool legalize()override;

            bool set_reading(const deliver_upper& cb)override;

            bool set_closing(const call_back& cb)override;

            bool set_writing(const call_back& cb)override;

            bool set_error(const call_back& cb)override;

            bool set_unpacker(const data_unpacker& cb);

            bool set_bunpacker(const batch_data_unpacker& cb);

            bool set_bpacker(const batch_data_packer& cb);

            bool set_packer(const data_packer& cb);

            int bind(const addr& ad);

            int close()override;

            int add_to_eventloop(eventloop* lo)override;

            int get_termio(termios& t)const;

            int set_termio(const termios& t);

        public:
            udp_endpoint();

            udp_endpoint(bool run);

            udp_endpoint(const udp_endpoint& others) = delete;

            udp_endpoint& operator=(const udp_endpoint& others) = delete;

            udp_endpoint(udp_endpoint&& others) = delete;

            udp_endpoint& operator=(udp_endpoint&& others) = delete;

            ~udp_endpoint()override;

    };

}
