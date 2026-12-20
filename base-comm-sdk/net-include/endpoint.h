#pragma once
#include<vector>
#include<functional>
#include<map>
#include<iostream>
#include"channel.h"
#include"name.h"

namespace ne{

    class endpoint{
        protected:
            virtual void reading_handle() = 0;

            virtual void closing_handle() = 0;

            virtual void writing_handle() = 0;

            virtual void error_handle() = 0;

            //!!!注意要谨慎使用，channel所有权属于acceptor
            virtual channel* get_channel() = 0;

            //!!!注意要谨慎使用，fd所有权属于acceptor
            virtual int get_fd() = 0;

        public:
            virtual int enable_write() = 0;

            virtual int disable_write() = 0;

            virtual int enable_ET() = 0;

            virtual int enable_unblock() = 0;

            virtual int disable_unblock() = 0;

            virtual int disable_ET() = 0;

            virtual int enable_read() = 0;

            virtual int disable_read() = 0;

            virtual bool is_valid()const = 0;

            virtual bool legalize() = 0;

            virtual bool set_reading(const deliver_upper& cb) = 0;

            virtual bool set_closing(const call_back& cb) = 0;

            virtual bool set_writing(const call_back& cb) = 0;

            virtual bool set_error(const call_back& cb) = 0;

            virtual int add_to_eventloop(eventloop* lo) = 0;

            virtual int close() = 0;

        public:
            virtual ~endpoint() = 0;

    };

}
