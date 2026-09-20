$CONSOLE:ONLY

DIM s%&
DIM u~%&
DIM b`
DIM ub~`
DIM i%%
DIM ui~%%

s%& = -123
u~%& = 123
b` = -1
ub~` = 1
i%% = -12
ui~%% = 250

_ECHO "S="; s%&; " U="; u~%&; " B="; b`; " UB="; ub~`; " I="; i%%; " UI="; ui~%%
_ECHO "F="; add%&(2, 3)

SYSTEM

FUNCTION add%& (a%&, c%&)
    add%& = a%& + c%&
END FUNCTION
