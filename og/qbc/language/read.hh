//$TOKEN        READ
//$STATEMENT    %V

#include "macro/data.hh"
#include "macro/readfrom.hh"

    static inline void B_StmtREAD() {}

    template<typename T, typename... Rest>
    void B_StmtREAD(std::string& target, Rest&&... rest)
    {
        if(unlikely( B_DataPtr >= DATA_COUNT)) { B_ERROR(4); } //OUT OF DATA
        target = DATA_TABLE[ B_DataPtr++ ];

        B_StmtREAD( std::forward<Rest>(rest)... );
    }

    template<typename T, typename... Rest>
    void B_StmtREAD(T& target, Rest&&... rest)
    {
        if(unlikely( B_DataPtr >= DATA_COUNT)) { B_ERROR(4); } //OUT OF DATA
        B_ReadGeneric<T,true>(target, DATA_TABLE[ B_DataPtr++ ]);

        B_StmtREAD( std::forward<Rest>(rest)... );
    }
