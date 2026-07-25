//$TOKEN        WIDTH
//$STATEMENT    # N,N
//$NAME         B_StmtWIDTH_file($1,$2)

#include "macro/filedescriptor.hh"

    void B_StmtWIDTH_file(int filenumber, int width)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        if(!r.writable) B_ERROR(54);      // bad file mode
        if(width < 1) B_ERROR(5);
        r.fpout->SetXsize(width);
    }

//$TOKEN        WIDTH
//$STATEMENT    <LPRINT> N
//$NAME         B_StmtWIDTH_LPRINT($1)

#include "macro/stream_printer.hh"

    void B_StmtWIDTH_LPRINT(int newwidth)
    {
        if(newwidth < 1) B_ERROR(5);
        GET_PRINTER()->SetXsize(newwidth);
    }

//$TOKEN        WIDTH
//$STATEMENT    S,N
//$NAME         B_StmtWIDTH_device($1,$2)

    void B_StmtWIDTH_device(const std::string& devname, int width)
    {
        #warning "FIXME: WIDTH_device is unimplemented"
    }

//$TOKEN        WIDTH
//$STATEMENT    N,N

#include "macro/screen.hh"

    void B_StmtWIDTH(int w,int h)
    {
        // TODO
    }

//$TOKEN        WIDTH
//$STATEMENT    N
//$NAME         B_StmtWIDTH_widthonly($1)

#include "macro/screen.hh"

    void B_StmtWIDTH_widthonly(int w)
    {
        // TODO
    }

//$TOKEN        WIDTH
//$STATEMENT    ,N
//$NAME         B_StmtWIDTH_heightonly($1)

#include "macro/screen.hh"

    void B_StmtWIDTH_heightonly(int h)
    {
        // TODO
    }
