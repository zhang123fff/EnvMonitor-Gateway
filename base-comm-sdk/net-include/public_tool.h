#pragma once
#include"name.h"

namespace ne{

    //吞掉异常转成bool的function拷贝
    bool call_back_copy(call_back& func1, const call_back& func2);

    bool batch_data_unpacker_copy(batch_data_unpacker& func1, const batch_data_unpacker& func2);

    bool deliver_upper_copy(deliver_upper& func1, const deliver_upper& func2);

    bool pack_recv_copy(pack_recv& func1, const pack_recv& func2);

    bool data_packer_copy(data_packer& func1, const data_packer& func2);

    bool pack_udpsocket_recv_copy(pack_udpsocket_recv& func1, const pack_udpsocket_recv& func2);

    bool batch_data_udpsocket_packer_copy(batch_data_udpsocket_packer& func1, const batch_data_udpsocket_packer& func2);

    bool batch_data_udpsocket_unpacker_copy(batch_data_udpsocket_unpacker& func1, const batch_data_udpsocket_unpacker& func2);

    bool data_unpacker_copy(data_unpacker& func1, const data_unpacker& func2);

    bool batch_data_packer_copy(batch_data_packer& func1, const batch_data_packer& func2);

}
