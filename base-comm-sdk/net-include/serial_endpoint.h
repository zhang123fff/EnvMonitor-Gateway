#pragma once
#include<vector>
#include<functional>
#include<map>
#include<iostream>
#include"channel.h"
#include"name.h"
#include"endpoint.h"
#include"serialport.h"
#include"public_tool.h"
#include<atomic>
#include"struct.h"

namespace ne{

    class serial_endpoint : public endpoint{
            static constexpr size_t DEFAULT_MAX_RECV_BYTES = 100;
        private:
            serialport por_;
            channel ch_;

            std::string path_;

            bytes recv_buf;
            bytes send_buf;
            recv_stage sta_;
            std::atomic<size_t> recv_bytes;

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

            bool set_path(const std::string& path);

            const std::string& get_path()const noexcept;

            int close()override;

            int add_to_eventloop(eventloop* lo)override;

        public:
            serial_endpoint();

            serial_endpoint(const std::string& path);

            serial_endpoint(const serial_endpoint& others) = delete;

            serial_endpoint& operator=(const serial_endpoint& others) = delete;

            serial_endpoint(serial_endpoint&& others) = delete;

            serial_endpoint& operator=(serial_endpoint&& others) = delete;


            ~serial_endpoint()override;

    };

}
