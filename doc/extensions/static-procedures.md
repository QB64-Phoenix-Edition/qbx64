# STATIC Procedure Syntax

QBX64 supports an extended syntax for declaring `STATIC` procedures. In standard QuickBASIC 4.5, the `STATIC` keyword is placed at the end of the procedure definition:

```basic
SUB BoxInit () STATIC
    ' ...
END SUB
```

To maintain compatibility with PDS 7.1 / VBDOS 1.0 code and provide a more natural syntax, QBX64 also allows the `STATIC` keyword to be placed before the `SUB`, `FUNCTION`, or `DEF FN` keywords:

```basic
STATIC SUB BoxInit ()
    ' ...
END SUB

STATIC FUNCTION RandInt% (lower, upper)
    ' ...
END FUNCTION

STATIC DEF FNMyFunc (x) = x * 2
```

Both forms are semantically identical. When a procedure is marked as `STATIC`, all variables declared within the procedure that are not explicitly dimensioned or `SHARED` will retain their values between calls.

This extension is particularly useful when decoding or porting tokenized `.BAS` files saved by QuickBASIC or PDS, which sometimes encode the `STATIC` flag in the module header rather than as a trailing keyword.
