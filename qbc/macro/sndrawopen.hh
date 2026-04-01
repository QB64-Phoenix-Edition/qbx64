#include <map>

#include "macro/mixer.hh"

    std::map<BAS_LNG, std::size_t> RawHandles;

    std::size_t B_Stmt_SNDRAWOPEN(BAS_LNG handle)
    {
        auto i = RawHandles.find(handle);
        int result;
        if(i != RawHandles.end())
            result = i->second;
        else
            RawHandles.insert( {handle, result = mixer.GetStereoChannel()} );

        return result;
    }
