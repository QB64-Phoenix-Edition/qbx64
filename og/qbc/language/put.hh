//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A, <XOR>
//$NAME         B_StmtPUT_XOR($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_XOR(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT ..., XOR is not implemented"

//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A, <AND>
//$NAME         B_StmtPUT_AND($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_AND(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT ..., AND is not implemented"

//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A, <OR>
//$NAME         B_StmtPUT_OR($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_OR(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT ..., OR is not implemented"

//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A, <PSET>
//$NAME         B_StmtPUT_PSET($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_PSET(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT ..., PSET is not implemented"

//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A, <PRESET>
//$NAME         B_StmtPUT_PRESET($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_PRESET(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT ..., PRESET is not implemented"

//$TOKEN        PUT
//$STATEMENT    [<STEP>] (N,N),A
//$NAME         B_StmtPUT_XOR($1,$2,$3,$4)

    template<typename Data> void B_StmtPUT_XOR(bool step, double x,double y, Data& data) { }
    #warning "FIXME: PUT (graphics) is not implemented"

//$TOKEN        PUT
//$STATEMENT    F?,n?,V

#include <assert.h>
#include "macro/filedescriptor.hh"

    void B_StmtPUT(BAS_INT filenumber, BAS_LNG recnumber=-1)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        if(!r.writable) B_ERROR(54);      // bad file mode
        if(r.fields.empty()) B_ERROR(40); // variable required

        // TODO: If file is open in OUTPUT mode, "bad file mode"
        if(recnumber < -1 || recnumber == 0) B_ERROR(63); // bad record number
        if(recnumber > 0) std::fseek(r.fpout.fp, (recnumber-1) * r.record_width, SEEK_SET);

        std::vector<char> buffer(r.record_width);

        for(const auto& field: r.fields)
        {
            assert(field.offset + field.width <= buffer.size());
            assert(field.width <= field.target->size());
            std::copy( field.target->begin(),
                       field.target->begin() + field.width,
                       buffer.begin() + field.offset );
        }
        if(std::fwrite(&buffer[0], 1, buffer.size(), r.fpout.fp) == 0) B_ERROR_Errno();
    }

    void B_StmtPUT(BAS_INT filenumber, BAS_LNG recnumber, const void* source, std::size_t bytes)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        if(!r.writable) B_ERROR(54);      // bad file mode

        if(!r.fields.empty()) B_ERROR(56); // field statement active

        // TODO: If file is open in INPUT or RANDOM mode, "bad file mode"

        if(recnumber < -1 || recnumber == 0) B_ERROR(63); // bad record number
        if(recnumber > 0) std::fseek(r.fpout.fp, (recnumber-1) * r.record_width, SEEK_SET);

        // TODO: If file is open in RANDOM mode and bytes doesn't match record_width, error

        if(std::fwrite(source, 1, bytes, r.fpout.fp) == 0) B_ERROR_Errno();
    }

    static inline void B_StmtPUT(BAS_INT filenumber, BAS_LNG recnumber, const std::string& input)
        { B_StmtPUT(filenumber,recnumber, input.empty() ? nullptr : (const void*)&input[0], input.size()); }

    template<typename T>
    static inline void B_StmtPUT(BAS_INT filenumber, BAS_LNG recnumber, const T& source)
        { B_StmtPUT(filenumber,recnumber,(const void*)&source, sizeof(source)); }
