#include"../net-include/public_tool.h"

namespace ne{

    bool call_back_copy(call_back& func1, const call_back& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::call_back_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool batch_data_unpacker_copy(batch_data_unpacker& func1, const batch_data_unpacker& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::handle_package_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool deliver_upper_copy(deliver_upper& func1, const deliver_upper& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::deliver_upper_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool pack_recv_copy(pack_recv& func1, const pack_recv& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::pack_recv_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool data_packer_copy(data_packer &func1, const data_packer &func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::data_packer_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool pack_udpsocket_recv_copy(pack_udpsocket_recv& func1, const pack_udpsocket_recv& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::pack_udpsocket_recv_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool batch_data_udpsocket_packer_copy(batch_data_udpsocket_packer& func1, const batch_data_udpsocket_packer& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::batch_data_udpsocket_packer_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool batch_data_udpsocket_unpacker_copy(batch_data_udpsocket_unpacker& func1, const batch_data_udpsocket_unpacker& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::batch_data_udpsocket_unpacker_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool data_unpacker_copy(data_unpacker& func1, const data_unpacker& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::data_unpacker_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

    bool batch_data_packer_copy(batch_data_packer& func1, const batch_data_packer& func2){
        try{
            func1 = func2;
            return true;
        }
        catch(std::exception& ex){
            fprintf(stderr, "ne::batch_data_packer_copy : function赋值抛出异常\n");
            fprintf(stderr, "%s\n", ex.what());
            return false;
        }
    }

}
