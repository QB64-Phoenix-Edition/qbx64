$CONSOLE:ONLY
SYSTEM

SUB _GL STATIC
    ' 1. Test void GLU statements
    _gluPerspective 45.0, 1.33, 0.1, 100.0
    _gluLookAt 0.0, 0.0, 5.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0
    _gluOrtho2D -1.0, 1.0, -1.0, 1.0

    ' 2. Test GLU non-void functions in expressions
    DIM quad AS _UNSIGNED _OFFSET
    quad = _gluNewQuadric
    _gluSphere quad, 1.0, 16, 16
    _gluCylinder quad, 1.0, 0.5, 2.0, 16, 16
    _gluDisk quad, 0.2, 1.0, 16, 4
    _gluPartialDisk quad, 0.2, 1.0, 16, 4, 0.0, 180.0
    _gluDeleteQuadric quad

    DIM tess AS _UNSIGNED _OFFSET
    tess = _gluNewTess
    _gluTessBeginPolygon tess, 0
    _gluTessBeginContour tess
    _gluTessEndContour tess
    _gluTessEndPolygon tess
    _gluDeleteTess tess

    DIM nurb AS _UNSIGNED _OFFSET
    nurb = _gluNewNurbsRenderer
    _gluDeleteNurbsRenderer nurb

    ' 3. Test string GLU functions
    DIM errStr AS STRING
    errStr = _gluErrorString$(0)
    errStr = _gluErrorString(0)

    DIM verStr AS STRING
    verStr = _gluGetString$(100800)
    verStr = _gluGetString(100800)

    ' 4. Test GLU projection functions returning LONG
    DIM winX AS DOUBLE, winY AS DOUBLE, winZ AS DOUBLE
    DIM projOk AS LONG
    projOk = _gluProject(0.0, 0.0, 0.0, 0, 0, 0, _OFFSET(winX), _OFFSET(winY), _OFFSET(winZ))
    projOk = _gluUnProject(0.0, 0.0, 0.0, 0, 0, 0, _OFFSET(winX), _OFFSET(winY), _OFFSET(winZ))

    ' 5. Test discarding return value via CALL for GLU functions
    CALL _gluNewQuadric
    CALL _gluNewTess
    CALL _gluNewNurbsRenderer
    CALL _gluProject(0.0, 0.0, 0.0, 0, 0, 0, _OFFSET(winX), _OFFSET(winY), _OFFSET(winZ))

    ' 6. Test OpenGL non-void functions in expressions and via CALL
    DIM glErr AS _UNSIGNED LONG
    glErr = _glGetError
    DIM glList AS _UNSIGNED LONG
    glList = _glGenLists(1)
    DIM glStr AS STRING
    glStr = _glGetString$(7936) ' GL_VENDOR
    DIM glEn AS _BYTE
    glEn = _glIsEnabled(3042) ' GL_BLEND
    DIM isL AS _BYTE
    isL = _glIsList(glList)
    DIM isT AS _BYTE
    isT = _glIsTexture(0)

    CALL _glGetError
    CALL _glGenLists(1)
    CALL _glGetString(7936)
    CALL _glIsEnabled(3042)
    CALL _glIsList(glList)
    CALL _glIsTexture(0)
END SUB
