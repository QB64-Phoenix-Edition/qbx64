// OpenGL constants first whitelist.
// Included from builtin_constants.hpp's BuildBuiltinConstants().

addUnsigned("_GL_MODELVIEW", 0x1700);
addUnsigned("_GL_PROJECTION", 0x1701);
addUnsigned("_GL_TEXTURE", 0x1702);

addUnsigned("_GL_LINES", 0x0001);
addUnsigned("_GL_TRIANGLES", 0x0004);
addUnsigned("_GL_QUADS", 0x0007);

addUnsigned("_GL_TEXTURE_2D", 0x0DE1);
addUnsigned("_GL_BLEND", 0x0BE2);
addUnsigned("_GL_DEPTH_TEST", 0x0B71);
addUnsigned("_GL_CULL_FACE", 0x0B44);
addUnsigned("_GL_ALPHA_TEST", 0x0BC0);
addUnsigned("_GL_SCISSOR_TEST", 0x0C11);
addUnsigned("_GL_LINE_SMOOTH", 0x0B20);

addUnsigned("_GL_TEXTURE_MAG_FILTER", 0x2800);
addUnsigned("_GL_TEXTURE_MIN_FILTER", 0x2801);
addUnsigned("_GL_TEXTURE_WRAP_S", 0x2802);
addUnsigned("_GL_TEXTURE_WRAP_T", 0x2803);

addUnsigned("_GL_NEAREST", 0x2600);
addUnsigned("_GL_LINEAR", 0x2601);
addUnsigned("_GL_REPEAT", 0x2901);
addUnsigned("_GL_CLAMP", 0x2900);

addUnsigned("_GL_SRC_ALPHA", 0x0302);
addUnsigned("_GL_ONE_MINUS_SRC_ALPHA", 0x0303);
addUnsigned("_GL_ONE", 0x0001);
addUnsigned("_GL_ZERO", 0x0000);

addUnsigned("_GL_GREATER", 0x0204);
addUnsigned("_GL_LESS", 0x0201);
addUnsigned("_GL_EQUAL", 0x0202);

addUnsigned("_GL_RGBA", 0x1908);
addUnsigned("_GL_RGB", 0x1907);
addUnsigned("_GL_UNSIGNED_BYTE", 0x1401);
addUnsigned("_GL_BGRA_EXT", 0x80E1);

addUnsigned("_GL_COLOR_BUFFER_BIT", 0x00004000);
addUnsigned("_GL_DEPTH_BUFFER_BIT", 0x00000100);

addUnsigned("_GL_TRUE", 0x0001);
addUnsigned("_GL_FALSE", 0x0000);

addUnsigned("_GL_FRONT", 0x0404);
addUnsigned("_GL_AMBIENT", 0x1200);
addUnsigned("_GL_DIFFUSE", 0x1201);
addUnsigned("_GL_SPECULAR", 0x1202);
addUnsigned("_GL_POSITION", 0x1203);
addUnsigned("_GL_COLOR_MATERIAL", 0x0B57);
addUnsigned("_GL_LIGHTING", 0x0B50);
addUnsigned("_GL_LIGHT0", 0x4000);
addUnsigned("_GL_BACK", 0x0405);
addUnsigned("_GL_FRONT_AND_BACK", 0x0408);
addUnsigned("_GL_CCW", 0x0901);
addUnsigned("_GL_CW", 0x0900);

// Display-order / _GLRENDER layer constants.
addUnsigned("_SOFTWARE", 0);
addUnsigned("_HARDWARE", 1);
addUnsigned("_GLRENDER", 2);
addUnsigned("_HARDWARE1", 3);

addUnsigned("_BEHIND", 0);
addUnsigned("_ONTOP", 1);
addUnsigned("_ONLY", 2);
