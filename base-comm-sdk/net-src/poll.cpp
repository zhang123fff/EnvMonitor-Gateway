#include "poll.h"


namespace ne{

    
    int poll::poll_(pollfd* fds, nfds_t nfds, int timeout){
        return ::poll(fds, nfds, timeout);
    }

  

}
