SUB MutateArr (arr() AS INTEGER)
    arr(0) = 99
END SUB

SUB ProxyArr (CONST arr() AS INTEGER)
    MutateArr arr()
END SUB

DIM a(0 TO 2) AS INTEGER
ProxyArr a()
