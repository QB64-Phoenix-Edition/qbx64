' Error: DECLARE with AS ANY but the procedure is never called in this TU.
' The post-analysis pass should catch this.
DECLARE SUB DoSomething(x AS ANY)

PRINT "hello"
