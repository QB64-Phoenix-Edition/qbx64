$CONSOLE:ONLY

TYPE Student
    nam AS STRING
    age AS LONG
    grade(1 TO 10) AS SINGLE
END TYPE

FUNCTION MakeStudent (BYVAL n AS STRING, BYVAL a AS LONG, BYVAL g AS SINGLE) AS Student
    DIM s AS Student
    s.nam = n
    s.age = a
    s.grade(0) = g
    MakeStudent = s
END FUNCTION

SUB BumpGrade (BYREF s AS Student, BYVAL delta AS SINGLE)
    s.grade(0) = s.grade(0) + delta
END SUB

DIM st AS Student
st = MakeStudent("Ana", 17, 8)
CALL BumpGrade(st, 1)

_ECHO st.nam
_ECHO st.age
_ECHO st.grade(0)

SYSTEM
