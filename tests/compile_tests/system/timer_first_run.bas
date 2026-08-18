$CONSOLE:ONLY

ON TIMER(2) GOSUB timerhand
TIMER ON

' Timer should be triggered twice
_DELAY 5
SYSTEM

timerhand:
PRINT "Timer!"
RETURN
