$CONSOLE:ONLY
$LET A = 1 + 2 * 3
$LET B = (1 + 2) * 3
$LET C = 10 / 3
$LET D = 2 ^ 3 + 1
$LET E = 17 MOD 5
$LET F = 17 \ 5
$LET S = 'hello, ' + 'world'
$IF A = 7 AND B = 9 AND C = 3 AND D = 9 AND E = 2 AND F = 3 AND S = 'hello, world' THEN
PRINT "ok"
$END IF
SYSTEM
