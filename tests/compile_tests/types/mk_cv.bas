$Console:Only
Dim i64 As _Integer64
i64 = 4099318665700534580
Print i64
Print _CV(_Integer64, _MK$(_Integer64, i64))

Dim b As _Byte
b = -1
Print _CV(_Byte, _MK$(_Byte, b))

Dim ub As _Unsigned _Byte
ub = 255
Print _CV(_Unsigned _Byte, _MK$(_Unsigned _Byte, ub))

Dim i As Integer
i = -12345
Print _CV(INTEGER, _MK$(INTEGER, i))

Dim l As Long
l = 123456789
Print _CV(LONG, _MK$(LONG, l))

Dim s As Single
s = 1.5
Print _CV(SINGLE, _MK$(SINGLE, s))

Dim d As Double
d = -2.25
Print _CV(DOUBLE, _MK$(DOUBLE, d))

Print _CV(_FLOAT, _MK$(_FLOAT, 42))

Dim bit8 As _BIT * 8
bit8 = -128
Print _CV(_BIT * 8, _MK$(_BIT * 8, bit8))

Dim ubit8 As _UNSIGNED _BIT * 8
ubit8 = 255
Print _CV(_UNSIGNED _BIT * 8, _MK$(_UNSIGNED _BIT * 8, ubit8))
