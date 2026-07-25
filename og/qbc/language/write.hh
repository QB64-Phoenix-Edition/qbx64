//$TOKEN        WRITE
//$STATEMENT    #N, +"\"" E +"\"" << ?, % +",\"" E +"\"" <<
//$NAME         GET_STREAM_OUTPUT($1) << $% << PrintCRLFtag{}

#include "macro/filedescriptor.hh"
#include "macro/print_methods.hh"

//$TOKEN        WRITE
//$STATEMENT       +"\"" E +"\"" << ?, % +",\"" E +"\"" <<
//$NAME         GET_STDOUT() << $% << PrintCRLFtag{}

#include "macro/stdout.hh"
#include "macro/print_methods.hh"
