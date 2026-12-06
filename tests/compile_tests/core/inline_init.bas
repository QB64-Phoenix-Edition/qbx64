$CONSOLE:ONLY

TYPE Vector2
    x AS SINGLE
    y AS SINGLE
END TYPE

TYPE UDT_With_Array
    v AS Vector2
    arr(1 TO 2) AS INTEGER
END TYPE

' 1. Primitive
DIM p AS INTEGER = 42
IF p <> 42 THEN _ECHO "FAIL Primitive" : SYSTEM 1

' 2. UDT
DIM v AS Vector2 = {1.0!, 2.0!}
IF v.x <> 1.0! OR v.y <> 2.0! THEN _ECHO "FAIL UDT" : SYSTEM 1

' 3. Fixed Array (1D)
DIM arr(1 TO 2) AS INTEGER = {10, 20}
IF arr(1) <> 10 OR arr(2) <> 20 THEN _ECHO "FAIL 1D Array" : SYSTEM 1

' 4. Fixed Array (2D)
DIM arr2d(1 TO 2, 1 TO 2) AS INTEGER = {{1, 2}, {3, 4}}
IF arr2d(1, 1) <> 1 OR arr2d(1, 2) <> 2 OR arr2d(2, 1) <> 3 OR arr2d(2, 2) <> 4 THEN _ECHO "FAIL 2D Array" : SYSTEM 1

' 5. Array of UDT
DIM uarr(1 TO 2) AS Vector2 = {{1.0!, 2.0!}, {3.0!, 4.0!}}
IF uarr(1).x <> 1.0! OR uarr(2).y <> 4.0! THEN _ECHO "FAIL Array of UDT" : SYSTEM 1

' 6. UDT with Array
DIM uwa AS UDT_With_Array = {{1.0!, 2.0!}, {10, 20}}
IF uwa.v.x <> 1.0! OR uwa.arr(1) <> 10 THEN _ECHO "FAIL UDT with Array" : SYSTEM 1

' 7. Dynamic Array (1D)
$DYNAMIC
DIM dyn_arr(1 TO 2) AS INTEGER = {10, 20}
IF dyn_arr(1) <> 10 OR dyn_arr(2) <> 20 THEN _ECHO "FAIL 1D Dynamic Array" : SYSTEM 1

' 8. Dynamic Array (2D)
DIM dyn_arr2d(1 TO 2, 1 TO 2) AS INTEGER = {{1, 2}, {3, 4}}
IF dyn_arr2d(1, 1) <> 1 OR dyn_arr2d(1, 2) <> 2 OR dyn_arr2d(2, 1) <> 3 OR dyn_arr2d(2, 2) <> 4 THEN _ECHO "FAIL 2D Dynamic Array" : SYSTEM 1
$STATIC

_ECHO "PASS"
SYSTEM 0
