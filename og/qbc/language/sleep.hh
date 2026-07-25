//$TOKEN        SLEEP
//$STATEMENT    n

#include <chrono>
#include <thread>

#include "macro/screen.hh"

    void B_StmtSLEEP(double duration = -1.0)
    {
        CurScreen->GraphicsQueueFlush();

        /* Waits until either the duration has elapsed
         * or an ON event occurs.
         */
        while(duration > 1e-6 || duration == -1.0)
        {
            int waitlen = duration * 10;
            if(duration == -1.0) waitlen = 100;
            if(SLang_input_pending(waitlen)) return;

            if(duration != -1.0)
                duration -= waitlen / 10.0;

            int us = duration * 1e6;
            std::this_thread::sleep_for(std::microseconds(us));
            duration -= us / 1e6;
        }
    }
