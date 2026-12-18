// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_gl.hpp"
#include "string/qbx_string.hpp"

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#endif

#include "gl.h"

#ifdef __APPLE__
#    include <OpenGL/glu.h>
#else
#    include <GL/glu.h>
#endif

#ifdef __clang__
#    pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

namespace QBX::Gl {

#if defined(_WIN32)
    using GluCallbackFn = void(CALLBACK *)();
#else
    using GluCallbackFn = void (*)();
#endif

    void GluPerspective(double fovy, double aspect, double zNear, double zFar) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluPerspective(fovy, aspect, zNear, zFar);
    }

    void GluLookAt(double eyex, double eyey, double eyez, double centerx, double centery, double centerz, double upx, double upy, double upz) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluLookAt(eyex, eyey, eyez, centerx, centery, centerz, upx, upy, upz);
    }

    void GluOrtho2D(double left, double right, double bottom, double top) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluOrtho2D(left, right, bottom, top);
    }

    void GluPickMatrix(double x, double y, double delx, double dely, uintptr_t viewport) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluPickMatrix(x, y, delx, dely, reinterpret_cast<GLint *>(viewport));
    }

    int32_t GluProject(double objx, double objy, double objz, uintptr_t modelMatrix, uintptr_t projMatrix, uintptr_t viewport, uintptr_t winx, uintptr_t winy,
                       uintptr_t winz) {
        if (!CheckInSubGl()) {
            return 0;
        }
        return static_cast<int32_t>(::gluProject(objx, objy, objz, reinterpret_cast<const GLdouble *>(modelMatrix),
                                                 reinterpret_cast<const GLdouble *>(projMatrix), reinterpret_cast<const GLint *>(viewport),
                                                 reinterpret_cast<GLdouble *>(winx), reinterpret_cast<GLdouble *>(winy), reinterpret_cast<GLdouble *>(winz)));
    }

    int32_t GluUnProject(double winx, double winy, double winz, uintptr_t modelMatrix, uintptr_t projMatrix, uintptr_t viewport, uintptr_t objx, uintptr_t objy,
                         uintptr_t objz) {
        if (!CheckInSubGl()) {
            return 0;
        }
        return static_cast<int32_t>(::gluUnProject(winx, winy, winz, reinterpret_cast<const GLdouble *>(modelMatrix),
                                                   reinterpret_cast<const GLdouble *>(projMatrix), reinterpret_cast<const GLint *>(viewport),
                                                   reinterpret_cast<GLdouble *>(objx), reinterpret_cast<GLdouble *>(objy), reinterpret_cast<GLdouble *>(objz)));
    }

    int32_t GluScaleImage(uint32_t format, int32_t widthin, int32_t heightin, uint32_t typein, uintptr_t datain, int32_t widthout, int32_t heightout,
                          uint32_t typeout, uintptr_t dataout) {
        if (!CheckInSubGl()) {
            return 0;
        }
        return static_cast<int32_t>(::gluScaleImage(format, widthin, heightin, typein, reinterpret_cast<const void *>(datain), widthout, heightout, typeout,
                                                    reinterpret_cast<void *>(dataout)));
    }

    int32_t GluBuild1DMipmaps(uint32_t target, int32_t components, int32_t width, uint32_t format, uint32_t type, uintptr_t data) {
        if (!CheckInSubGl()) {
            return 0;
        }
        return static_cast<int32_t>(::gluBuild1DMipmaps(target, components, width, format, type, reinterpret_cast<const void *>(data)));
    }

    int32_t GluBuild2DMipmaps(uint32_t target, int32_t components, int32_t width, int32_t height, uint32_t format, uint32_t type, uintptr_t data) {
        if (!CheckInSubGl()) {
            return 0;
        }
        return static_cast<int32_t>(::gluBuild2DMipmaps(target, components, width, height, format, type, reinterpret_cast<const void *>(data)));
    }

    DString GluErrorString(uint32_t errCode) {
        if (!CheckInSubGl()) {
            return DString();
        }
        const GLubyte *str = ::gluErrorString(errCode);
        return str ? DString(reinterpret_cast<const char *>(str)) : DString();
    }

    DString GluGetString(uint32_t name) {
        if (!CheckInSubGl()) {
            return DString();
        }
        const GLubyte *str = ::gluGetString(name);
        return str ? DString(reinterpret_cast<const char *>(str)) : DString();
    }

    uintptr_t GluNewQuadric() {
        if (!CheckInSubGl()) {
            return 0;
        }
        return reinterpret_cast<uintptr_t>(::gluNewQuadric());
    }

    void GluDeleteQuadric(uintptr_t state) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluDeleteQuadric(reinterpret_cast<GLUquadric *>(state));
    }

    void GluQuadricNormals(uintptr_t quadObject, uint32_t normals) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluQuadricNormals(reinterpret_cast<GLUquadric *>(quadObject), normals);
    }

    void GluQuadricTexture(uintptr_t quadObject, uint8_t textureCoords) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluQuadricTexture(reinterpret_cast<GLUquadric *>(quadObject), textureCoords);
    }

    void GluQuadricOrientation(uintptr_t quadObject, uint32_t orientation) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluQuadricOrientation(reinterpret_cast<GLUquadric *>(quadObject), orientation);
    }

    void GluQuadricDrawStyle(uintptr_t quadObject, uint32_t drawStyle) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluQuadricDrawStyle(reinterpret_cast<GLUquadric *>(quadObject), drawStyle);
    }

    void GluCylinder(uintptr_t qobj, double baseRadius, double topRadius, double height, int32_t slices, int32_t stacks) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluCylinder(reinterpret_cast<GLUquadric *>(qobj), baseRadius, topRadius, height, slices, stacks);
    }

    void GluDisk(uintptr_t qobj, double innerRadius, double outerRadius, int32_t slices, int32_t loops) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluDisk(reinterpret_cast<GLUquadric *>(qobj), innerRadius, outerRadius, slices, loops);
    }

    void GluPartialDisk(uintptr_t qobj, double innerRadius, double outerRadius, int32_t slices, int32_t loops, double startAngle, double sweepAngle) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluPartialDisk(reinterpret_cast<GLUquadric *>(qobj), innerRadius, outerRadius, slices, loops, startAngle, sweepAngle);
    }

    void GluSphere(uintptr_t qobj, double radius, int32_t slices, int32_t stacks) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluSphere(reinterpret_cast<GLUquadric *>(qobj), radius, slices, stacks);
    }

    void GluQuadricCallback(uintptr_t qobj, uint32_t which, uintptr_t fn) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluQuadricCallback(reinterpret_cast<GLUquadric *>(qobj), which, reinterpret_cast<GluCallbackFn>(fn));
    }

    uintptr_t GluNewTess() {
        if (!CheckInSubGl()) {
            return 0;
        }
        return reinterpret_cast<uintptr_t>(::gluNewTess());
    }

    void GluDeleteTess(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluDeleteTess(reinterpret_cast<GLUtesselator *>(tess));
    }

    void GluTessBeginPolygon(uintptr_t tess, uintptr_t polygon_data) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessBeginPolygon(reinterpret_cast<GLUtesselator *>(tess), reinterpret_cast<void *>(polygon_data));
    }

    void GluTessBeginContour(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessBeginContour(reinterpret_cast<GLUtesselator *>(tess));
    }

    void GluTessVertex(uintptr_t tess, uintptr_t coords, uintptr_t data) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessVertex(reinterpret_cast<GLUtesselator *>(tess), reinterpret_cast<GLdouble *>(coords), reinterpret_cast<void *>(data));
    }

    void GluTessEndContour(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessEndContour(reinterpret_cast<GLUtesselator *>(tess));
    }

    void GluTessEndPolygon(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessEndPolygon(reinterpret_cast<GLUtesselator *>(tess));
    }

    void GluTessProperty(uintptr_t tess, uint32_t which, double value) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessProperty(reinterpret_cast<GLUtesselator *>(tess), which, value);
    }

    void GluTessNormal(uintptr_t tess, double x, double y, double z) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessNormal(reinterpret_cast<GLUtesselator *>(tess), x, y, z);
    }

    void GluTessCallback(uintptr_t tess, uint32_t which, uintptr_t fn) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluTessCallback(reinterpret_cast<GLUtesselator *>(tess), which, reinterpret_cast<GluCallbackFn>(fn));
    }

    void GluGetTessProperty(uintptr_t tess, uint32_t which, uintptr_t value) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluGetTessProperty(reinterpret_cast<GLUtesselator *>(tess), which, reinterpret_cast<GLdouble *>(value));
    }

    void GluBeginPolygon(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluBeginPolygon(reinterpret_cast<GLUtesselator *>(tess));
    }

    void GluNextContour(uintptr_t tess, uint32_t type) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluNextContour(reinterpret_cast<GLUtesselator *>(tess), type);
    }

    void GluEndPolygon(uintptr_t tess) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluEndPolygon(reinterpret_cast<GLUtesselator *>(tess));
    }

    uintptr_t GluNewNurbsRenderer() {
        if (!CheckInSubGl()) {
            return 0;
        }
        return reinterpret_cast<uintptr_t>(::gluNewNurbsRenderer());
    }

    void GluDeleteNurbsRenderer(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluDeleteNurbsRenderer(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluBeginSurface(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluBeginSurface(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluBeginCurve(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluBeginCurve(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluEndCurve(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluEndCurve(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluEndSurface(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluEndSurface(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluBeginTrim(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluBeginTrim(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluEndTrim(uintptr_t nobj) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluEndTrim(reinterpret_cast<GLUnurbs *>(nobj));
    }

    void GluPwlCurve(uintptr_t nobj, int32_t count, uintptr_t array, int32_t stride, uint32_t type) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluPwlCurve(reinterpret_cast<GLUnurbs *>(nobj), count, reinterpret_cast<GLfloat *>(array), stride, type);
    }

    void GluNurbsCurve(uintptr_t nobj, int32_t nknots, uintptr_t knot, int32_t stride, uintptr_t ctlarray, int32_t order, uint32_t type) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluNurbsCurve(reinterpret_cast<GLUnurbs *>(nobj), nknots, reinterpret_cast<GLfloat *>(knot), stride, reinterpret_cast<GLfloat *>(ctlarray), order,
                        type);
    }

    void GluNurbsSurface(uintptr_t nobj, int32_t sknot_count, uintptr_t sknot, int32_t tknot_count, uintptr_t tknot, int32_t s_stride, int32_t t_stride,
                         uintptr_t ctlarray, int32_t sorder, int32_t torder, uint32_t type) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluNurbsSurface(reinterpret_cast<GLUnurbs *>(nobj), sknot_count, reinterpret_cast<GLfloat *>(sknot), tknot_count, reinterpret_cast<GLfloat *>(tknot),
                          s_stride, t_stride, reinterpret_cast<GLfloat *>(ctlarray), sorder, torder, type);
    }

    void GluLoadSamplingMatrices(uintptr_t nobj, uintptr_t modelMatrix, uintptr_t projMatrix, uintptr_t viewport) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluLoadSamplingMatrices(reinterpret_cast<GLUnurbs *>(nobj), reinterpret_cast<const GLfloat *>(modelMatrix),
                                  reinterpret_cast<const GLfloat *>(projMatrix), reinterpret_cast<const GLint *>(viewport));
    }

    void GluNurbsProperty(uintptr_t nobj, uint32_t property, float value) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluNurbsProperty(reinterpret_cast<GLUnurbs *>(nobj), property, value);
    }

    void GluGetNurbsProperty(uintptr_t nobj, uint32_t property, uintptr_t value) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluGetNurbsProperty(reinterpret_cast<GLUnurbs *>(nobj), property, reinterpret_cast<GLfloat *>(value));
    }

    void GluNurbsCallback(uintptr_t nobj, uint32_t which, uintptr_t fn) {
        if (!CheckInSubGl()) {
            return;
        }
        ::gluNurbsCallback(reinterpret_cast<GLUnurbs *>(nobj), which, reinterpret_cast<GluCallbackFn>(fn));
    }

} // namespace QBX::Gl
