//$TOKEN        GET
//$STATEMENT    [<STEP>](N,N) - [<STEP>](N,N), A

    template<typename Data>
    void B_StmtGET(bool step1, double x1,double y1,
                   bool step2, double x2,double y2, Data& data)
    {
        #warning "FIXME: GET (graphics) is not implemented"
    }

//$TOKEN        GET
//$STATEMENT    F?,n?,V

#include <assert.h>
#include "macro/filedescriptor.hh"

    void B_StmtGET(BAS_INT filenumber, BAS_LNG recnumber=-1)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        if(!r.readable) B_ERROR(54);      // bad file mode
        if(r.fields.empty()) B_ERROR(40); // variable required

        // TODO: If file is open in INPUT mode, "bad file mode"
        if(recnumber < -1 || recnumber == 0) B_ERROR(63); // bad record number

        if(recnumber > 0) std::fseek(r.fpin.fp, (recnumber-1) * r.record_width, SEEK_SET);

        std::vector<char> buffer(r.record_width);

        if(std::fread(&buffer[0], 1, buffer.size(), r.fpin.fp) == 0)
        {
            if(std::ferror(r.fpin.fp))
                B_ERROR_Errno();
            else
                B_ERROR(62); // input past end of file
        }

        for(const auto& field: r.fields)
        {
            /*fprintf(stderr, "Field offset %u, width %u, buffer is %u, target (%p) is %u(%s)\n",
                (unsigned)field.offset, (unsigned)field.width,
                (unsigned)buffer.size(), field.target, (unsigned)field.target->size(), field.target->c_str());*/

            assert(field.offset + field.width <= buffer.size());
            assert(field.width <= field.target->size());
            field.target->assign( &buffer[field.offset], field.width );
        }
    }

    void B_StmtGET(BAS_INT filenumber, BAS_LNG recnumber, void* target, std::size_t bytes)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        if(!r.readable) B_ERROR(54);      // bad file mode

        if(!r.fields.empty()) B_ERROR(56); // field statement active

        // TODO: If file is open in INPUT or RANDOM mode, "bad file mode"

        if(recnumber < -1 || recnumber == 0) B_ERROR(63); // bad record number
        if(recnumber > 0) std::fseek(r.fpin.fp, (recnumber-1) * r.record_width, SEEK_SET);

        // TODO: If file is open in RANDOM mode and bytes doesn't match record_width, error

        if(std::fread(target, 1, bytes, r.fpin.fp) == 0)
        {
            if(std::ferror(r.fpin.fp))
                B_ERROR_Errno();
            else
                B_ERROR(62); // input past end of file
        }
    }

    static inline void B_StmtGET(BAS_INT filenumber, BAS_LNG recnumber, std::string& target)
        { B_StmtGET(filenumber,recnumber, target.empty() ? nullptr : (void*)&target[0], target.size()); }

    template<typename T>
    static inline void B_StmtGET(BAS_INT filenumber, BAS_LNG recnumber, T& target)
        { B_StmtGET(filenumber,recnumber,(void*)&target, sizeof(target)); }
