#pragma once
#include<vector>
#include<functional>
#include<map>
#include<iostream>
#include"channel.h"
#include"name.h"
#include"endpoint.h"
#include"socket.h"
#include"struct.h"
#include<atomic>


namespace ne{

    class tcp_endpoint : public endpoint{
            static constexpr size_t DEFAULT_MAX_RECV_BYTES = 100;
        private:
            socket sock_;
            channel ch_;

            bytes recv_buf;
            recv_stage sta_;
            std::atomic<size_t> recv_bytes;
            bytes send_buf;

            deliver_upper reading;
            call_back writing;
            call_back closing;
            call_back error;

            data_packer packer;
            data_unpacker unpacker;
            batch_data_packer bpacker;
            batch_data_unpacker bunpacker;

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

            void set_recv_bytes(size_t num);

            size_t get_recv_bytes()const;

            int close()override;

            int add_to_eventloop(eventloop* lo)override;

            //直接调用socket的bind/connect
            int bind(const addr& ad);

            int connect(const addr& ad);

        public:
            tcp_endpoint();

            tcp_endpoint(bool run);

            ~tcp_endpoint()override;

            tcp_endpoint(const tcp_endpoint& others) = delete;

            tcp_endpoint& operator=(const tcp_endpoint& others) = delete;

            tcp_endpoint(tcp_endpoint&& others) = delete;

            tcp_endpoint& operator=(tcp_endpoint&& others) = delete;

    };

}
