//$TOKEN	RUN
//$STATEMENT	L
//$NAME		B_StmtRUN(&&$1)
#include "language/clear.hh"

    template<bool insub>
    extern void B_StmtRUN(void* label) __attribute__((noreturn));

    template<bool insub>
    void B_StmtRUN(void* label)
    {
        B_StmtCLEAR<insub>(-1,-1,-1);
        goto *label;
    }

//$TOKEN	RUN
//$STATEMENT	S
//$NAME		B_StmtRUN($1)

    template<bool insub>
    extern void B_StmtRUN(const std::string&) __attribute__((noreturn));

    template<bool insub>
    void B_StmtRUN(const std::string& filename)
    {
        #warning "FIXME: RUN unimplemented"
    }

//$TOKEN	RUN
//$STATEMENT
//$NAME		B_StmtRUN
#include "language/clear.hh"
#include "language/system.hh"

    template<bool insub>
    extern void B_StmtRUN() __attribute__((noreturn));
    extern void QBmain();

    template<bool insub>
    void B_StmtRUN()
    {
        B_StmtCLEAR<insub>(-1,-1,-1);
        QBmain();
        B_StmtSYSTEM();
    }
