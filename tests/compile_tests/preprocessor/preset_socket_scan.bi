SUB ObserveSocketDependency
    DIM connection AS LONG
    connection = _OPENHOST _
        ("TCP/IP:0")
END SUB
