$CONSOLE:ONLY

ON TIMER(2) GOSUB timerhand

' This first delay should not matter
_DELAY 3
TIMER ON

' The timer should be triggered twice
_DELAY 5
SYSTEM

timerhand:
PRINT "Timer!"
RETURN
