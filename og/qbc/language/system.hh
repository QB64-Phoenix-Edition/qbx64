//$TOKEN        SYSTEM
//$STATEMENT    ?N
    void B_LibDone();

    void B_StmtSYSTEM(int code = 0) __attribute__((noreturn));
    void B_StmtSYSTEM(int code)
    {
        B_LibDone();
        std::exit(code);
    }
