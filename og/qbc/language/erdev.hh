//$TOKEN        ERDEV
//$NUM_FUNCTION 

#include <errno.h>

    int FuncERDEV()
    {
        return 0;
        // TODO: Translate this error number into DOS-compatible
        //       error number. Low byte = error code, high byte = device attribute word.
        return errno;
    }

//$TOKEN        ERDEV$
//$STR_FUNCTION 

    std::string B_FuncERDEV_S()
    {
        #warning "FIXME: ERDEV_S is unimplemented"
    }
