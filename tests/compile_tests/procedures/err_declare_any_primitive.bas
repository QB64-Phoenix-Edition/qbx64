' Error: AS ANY in a BASIC DECLARE with a primitive argument is not permitted.
TYPE MyType
    v AS LONG
END TYPE

DECLARE SUB DoSomething(x AS ANY)

DoSomething 100
