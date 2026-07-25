//$TOKEN        PLAY
//$NUM_FUNCTION (N)

#include "macro/play.hh"

    int  B_FuncPLAY(int=0)
    {
        // FIXME: Return number of notes in queue
        return PlayEventTriggered;
    }

//$TOKEN        PLAY
//$STATEMENT    <OFF> +-1
//$NAME         B_StmtPLAY_state($*)

#include "macro/play_state.hh"

//$TOKEN        PLAY
//$STATEMENT    <ON> +1
//$NAME         B_StmtPLAY_state($*)

#include "macro/play_state.hh"

//$TOKEN        PLAY
//$STATEMENT    <STOP> +0
//$NAME         B_StmtPLAY_state($*)

#include "macro/play_state.hh"

//$TOKEN        PLAY
//$STATEMENT    %S

#include "macro/play.hh"

    void B_PLAY_Iter(unsigned) { IteratePlay(); }
    template<typename...T>
    void B_PLAY_Iter(unsigned chno, const std::string& pattern, T&&... rest)
    {
        play_parsers[chno].Feed(pattern);
        B_PLAY_Iter(chno+1, std::forward<T>(rest)...);
    }
    template<typename...T>
    void B_StmtPLAY(T&&... rest)
    {
        play_parsers[0].OnPlayKey();
        B_PLAY_Iter(0, std::forward<T>(rest)...);
    }

//$TOKEN        ON PLAY
//$STATEMENT    (N) <GOSUB> 0
//$NAME         ON_PLAY_GOSUB_NOWHERE()

#include "macro/play.hh"

    #define ON_PLAY_GOSUB_NOWHERE() PlayHandler = nullptr

//$TOKEN        ON PLAY
//$STATEMENT    (N) <GOSUB> L
//$NAME         ON_PLAY_GOSUB($1, $2)

#include "macro/play.hh"

    #define ON_PLAY_GOSUB(n,label)  do { PlayThreshold = (n); PlayHandler = &&label; } while(0)
