#include "macro/stdin.hh"
#include "macro/stdout.hh"
#include "macro/print_methods.hh"
#include "macro/input_to.hh"

    template<typename...T>
    PrintStreamBase& B_StmtINPUT(const std::string& prompt, T&&... targets)
    {
        auto& i = GET_STDIN();
        auto& o = GET_STDOUT();
        for(;;)
        {
            o << prompt;
            i.BeginInput();
            B_InputTo(i, std::forward<T>(targets)...);
            if(i.EndInputOkp()) break;
            o << "\n? Redo from start\n";
        }
        return o;
    }
