//$TOKEN        FIELD
//$STATEMENT    F,%N <AS> V

#include "macro/filedescriptor.hh"

    typedef std::pair<struct FileDescriptor&,std::size_t> B_FIELD_Temp;

    B_FIELD_Temp B_FIELD_Init(BAS_INT filenumber)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        auto& r = *i->second;
        //r.fields.clear();

        return { r, 0 };
    }

    B_FIELD_Temp B_FIELD(B_FIELD_Temp&& info, unsigned width, std::string& stringvar)
    {
        auto& r = info.first;
        std::size_t record_offset = info.second;
        if(record_offset + width > r.record_width) B_ERROR(50); // field overflow

        stringvar.assign(std::size_t(width), ' ');
        r.fields.emplace_back( FileDescriptor::Field{record_offset, width, &stringvar} );
        /*fprintf(stderr, "Field: assigned (%p) %u(%s)\n",
            &stringvar, (unsigned)stringvar.size(), stringvar.c_str());*/

        return { r, record_offset + width };
    }

    static inline void B_FIELD_Cont(const B_FIELD_Temp&) {}
    template<typename...T>
    static inline void B_FIELD_Cont(B_FIELD_Temp&& info,
                                    unsigned width, std::string& stringvar, T&&... rest)
    {
        B_FIELD_Cont(B_FIELD(std::move(info), width, stringvar), std::forward<T>(rest)...);
    }

    template<typename...T>
    static inline void B_StmtFIELD(BAS_INT filenumber, T&&... rest)
    {
        B_FIELD_Cont(B_FIELD_Init(filenumber), std::forward<T>(rest)...);
    }
