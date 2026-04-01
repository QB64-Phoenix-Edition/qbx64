//$TOKEN        _SNDRATE
//$NUM_FUNCTION 
//$NAME         mixer.GetRate()

#include "macro/mixer.hh"

//$TOKEN        _SNDOPEN
//$NUM_FUNCTION (S?,s)

    #warning "FIXME: _SNDOPEN is unimplemented"

//$TOKEN        _SNDCLOSE
//$STATEMENT    N

    #warning "FIXME: _SNDCLOSE is unimplemented"

//$TOKEN        _SNDPLAY
//$STATEMENT    N

    #warning "FIXME: _SNDPLAY is unimplemented"

//$TOKEN        _SNDPAUSE
//$STATEMENT    N

    #warning "FIXME: _SNDPAUSE is unimplemented"

//$TOKEN        _SNDSTOP
//$STATEMENT    N

    #warning "FIXME: _SNDSTOP is unimplemented"

//$TOKEN        _SNDCOPY
//$NUM_FUNCTION (N)

    #warning "FIXME: _SNDCOPY is unimplemented"

//$TOKEN        _SNDPAUSED
//$NUM_FUNCTION (N)

    #warning "FIXME: _SNDPAUSED is unimplemented"

//$TOKEN        _SNDPLAYCOPY
//$STATEMENT    N?,n

    #warning "FIXME: _SNDPLAYCOPY is unimplemented"

//$TOKEN        _SNDPLAYING
//$NUM_FUNCTION (N)

    #warning "FIXME: _SNDPLAYING is unimplemented"

//$TOKEN        _SNDRAWOPEN
//$STATEMENT    N

#include "macro/sndrawopen.hh"

//$TOKEN        _SNDRAW
//$STATEMENT    N,N,N

#include "macro/sndrawopen.hh"

    void B_Stmt_SNDRAW(double left, double right, long handle)
    {
        auto ch = B_Stmt_SNDRAWOPEN(handle);

        short samples[2] = { short(32767 * left), short(32767 * right) };
        mixer.AddSamples(ch, samples, 1);
    }

//$TOKEN        _SNDRAW
//$STATEMENT    N,N

#include "macro/sndrawopen.hh"

    void B_Stmt_SNDRAW(double left, double right)
    {
        auto ch = B_Stmt_SNDRAWOPEN(-1);

        short samples[2] = { short(32767 * left), short(32767 * right) };
        mixer.AddSamples(ch, samples, 1);
    }

//$TOKEN        _SNDRAW
//$STATEMENT    N, ,N
//$NAME         B_Stmt_SNDRAWleft($*)

#include "macro/sndrawopen.hh"

    void B_Stmt_SNDRAWleft(double left, long handle)
    {
        auto ch = B_Stmt_SNDRAWOPEN(handle);

        short samples[2] = { short(32767 * left), short(32767 * left) };
        mixer.AddSamples(ch, samples, 1);
    }

//$TOKEN        _SNDRAW
//$STATEMENT    N
//$NAME         B_Stmt_SNDRAWleft($*)

#include "macro/sndrawopen.hh"

    void B_Stmt_SNDRAWleft(double left)
    {
        auto ch = B_Stmt_SNDRAWOPEN(-1);
        short samples[2] = { short(32767 * left), short(32767 * left) };
        mixer.AddSamples(ch, samples, 1);
    }

//$TOKEN        _SNDRAWLEN
//$NUM_FUNCTION 
//$NAME         mixer.GetMaxQueueSeconds()

#include "macro/mixer.hh"

//$TOKEN        _SNDRAWDONE
//$STATEMENT    

    void B_Stmt_SNDRAWDONE()
    {
        // nothing to do
    }

//$TOKEN        _SNDBAL
//$STATEMENT    N?,m?,m?,N
//
// Note: Using 'm' for default parameter values of 0
//  instead of 'n' which produces -1.

    void B_Stmt_SNDBAL(BAS_LNG handle, BAS_SNG x=0.f,BAS_SNG y=0.f,BAS_SNG z=0.f)
    {
        #warning "FIXME: _SNDBAL is unimplemented"
    }

//$TOKEN        _SNDVOL
//$STATEMENT    N,N

    #warning "FIXME: _SNDVOL is unimplemented"
