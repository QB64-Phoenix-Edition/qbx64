//$TOKEN        INPUT
//$STATEMENT    ; P ; +"? " << %V
//$NAME         B_StmtINPUT($*)
// Keep cursor on same line; print question mark after prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    ; P , %V
//$NAME         B_StmtINPUT($*)
// Keep cursor on same line; do not print question mark after prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    P ; +"? " << %V
//$NAME         B_StmtINPUT($*).DoCRLF()
// Do not keep cursor on same line; print question mark after prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    P , %V
//$NAME         B_StmtINPUT($*).DoCRLF()
// Do not keep cursor on same line; do not print question mark after prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    ; +"? " << %V
//$NAME         B_StmtINPUT($*)
// Keep cursor on same line; use "?" as prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    +"? " << %V
//$NAME         B_StmtINPUT($*).DoCRLF()
// Do not keep cursor on same line; use "?" as prompt
#include "macro/input.hh"

//$TOKEN        INPUT
//$STATEMENT    #N , %V 
//$NAME         B_StmtINPUT_f($*)
// Input from file

#include "macro/filedescriptor.hh"
#include "macro/stream_input.hh"
#include "macro/input_to.hh"

    template<typename...T>
    void B_StmtINPUT_f(int filenumber, T&&... targets)
    {
        auto& i = GET_STREAM_INPUT(filenumber);
        i.BeginInput();
        B_InputTo(i, std::forward<T>(targets)...);
        if(!i.EndInputOkp()) B_ERROR(62);
    }

//$TOKEN        LINE
//$STATEMENT    <INPUT> ; P ; V
// Keep cursor on same line; read entire line into string var
//$NAME         B_StmtLINEINPUT_keep($*)
#include "macro/stdin.hh"
#include "macro/stdout.hh"
#include "macro/print_methods.hh"

    void B_StmtLINEINPUT_keep(const std::string& prompt, std::string& target)
    {
        GET_STDOUT() << prompt;
        GET_STDIN().ReadLine(target);
    }

//$TOKEN        LINE
//$STATEMENT    <INPUT> P ; V
//$NAME         B_StmtLINEINPUT($*)
// Do not keep cursor on same line; read entire line into string var
#include "macro/stdin.hh"
#include "macro/stdout.hh"
#include "macro/print_methods.hh"

    void B_StmtLINEINPUT(const std::string& prompt, std::string& target)
    {
        auto& o = GET_STDOUT();
        o << prompt;
        GET_STDIN().ReadLine(target);
        o.DoCRLF();
    }

//$TOKEN        LINE
//$STATEMENT    <INPUT> ; V
// Keep cursor on same line; read entire line into string var
//$NAME         B_StmtLINEINPUT_keep($*)
#include "macro/stdin.hh"

    void B_StmtLINEINPUT_keep(std::string& target)
    {
        GET_STDIN().ReadLine(target);
    }

//$TOKEN        LINE
//$STATEMENT    <INPUT> V
//$NAME         B_StmtLINEINPUT($*)
// Do not keep cursor on same line; read entire line into string var
#include "macro/stdin.hh"
#include "macro/stdout.hh"
#include "macro/print_methods.hh"

    void B_StmtLINEINPUT(std::string& target)
    {
        GET_STDIN().ReadLine(target);
        GET_STDOUT().DoCRLF();
    }

//$TOKEN        LINE
//$STATEMENT    <INPUT> #N , V
//$NAME         B_StmtLINEINPUT_f($*)
// Input a line from file into string var

#include "macro/filedescriptor.hh"

    void B_StmtLINEINPUT_f(int filenumber, std::string& target)
    {
        GET_STREAM_INPUT(filenumber).ReadLine(target);
    }
