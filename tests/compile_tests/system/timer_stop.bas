$CONSOLE:ONLY

ON TIMER(2) GOSUB timerhand
TIMER ON
TIMER STOP

' Timer will not trigger when stopped
SLEEP 3

' Timer should trigger immediately when started as two seconds have elapsed
' while it was stopped
TIMER ON
TIMER OFF 'Shouldn't matter, timer triggers as soon as Timer On runs
SYSTEM

timerhand:
PRINT "Timer!"
RETURN
