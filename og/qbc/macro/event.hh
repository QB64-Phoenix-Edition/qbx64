//$TOKEN ON

#include "macro/gosubpush.hh"

    void* EventPointer   = nullptr;
    bool  EventTriggered = false;

    void B_SetEvent(void* ptr)
    {
        EventPointer   = ptr;
        EventTriggered = true;
    }

    void* B_GetEvent(void* gosub_push) __attribute__((regparm(1)));
    void* B_GetEvent(void* gosub_push)
    {
        if(gosub_push) [[likely]] B_GOSUB_Push(gosub_push);

        void* result = EventPointer;
        EventTriggered = false;
        return result;
    }

    #define B_CHECK_EVENTS(event_end) do { \
        if(EventTriggered) [[unlikely]] { \
                                         EventReturn = &&event_end; \
                                         goto B_Event_Dispatch; \
                                     } \
                                event_end:; } while(0)
