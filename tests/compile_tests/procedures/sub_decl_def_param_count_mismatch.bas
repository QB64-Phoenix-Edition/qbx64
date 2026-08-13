DECLARE SUB foo (a() AS LONG, x AS LONG)

SUB foo (a() AS LONG)
    a(1, 1) = 777
END SUB
