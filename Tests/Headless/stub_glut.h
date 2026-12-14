// Minimal fake of the GLUT/OpenGL API used by Canvas.cpp. Instead of drawing it RECORDS every
// primitive of the current frame, so the application logic (MyCanvas) can be tested without a
// window or GPU. Used only by the headless tests - never by the real Visual Studio projects.
#ifndef STUB_GLUT_H
#define STUB_GLUT_H
#include <string>
#include <utility>
#include <vector>

typedef unsigned int  GLuint;
typedef int           GLint;
typedef unsigned int  GLenum;
typedef unsigned char GLubyte;
typedef float         GLfloat;
typedef double        GLdouble;
typedef int           GLsizei;
typedef unsigned int  GLbitfield;

#define GL_COLOR_BUFFER_BIT 1
#define GL_POINTS 0
#define GL_LINE_LOOP 2
#define GL_PROJECTION 1
#define GL_MODELVIEW 2
#define GL_LIGHTING 3
#define GL_DEPTH_TEST 4
#define GL_POINT_SMOOTH 5
#define GL_LINE_SMOOTH 6
#define GL_BLEND 7
#define GL_SRC_ALPHA 8
#define GL_ONE_MINUS_SRC_ALPHA 9
#define GLUT_RGBA 0
#define GLUT_DOUBLE 2
#define GLUT_LEFT_BUTTON 0
#define GLUT_MIDDLE_BUTTON 1
#define GLUT_RIGHT_BUTTON 2
#define GLUT_DOWN 0
#define GLUT_UP 1
#define GLUT_BITMAP_HELVETICA_12 ((void*)7)

struct GlPrimitive {
    GLenum mode;
    unsigned char r, g, b;
    float lineWidth, pointSize;
    std::vector<std::pair<float, float> > v;
};
struct GlRecorder {
    std::vector<GlPrimitive> prims;   // primitives of the most recent frame
    std::string text;                 // text drawn in the most recent frame
    unsigned char r, g, b;
    float lineWidth, pointSize;
    GlPrimitive cur;
    int redisplays, swaps;
    bool motionRegistered, mouseRegistered, keyboardRegistered;
    GlRecorder() : r(0), g(0), b(0), lineWidth(1), pointSize(1), redisplays(0), swaps(0),
                   motionRegistered(false), mouseRegistered(false), keyboardRegistered(false) {}
};
inline GlRecorder& gl() { static GlRecorder rec; return rec; }

inline void glClear(GLbitfield) { gl().prims.clear(); gl().text.clear(); }
inline void glColor3ub(GLubyte r, GLubyte g, GLubyte b) { gl().r = r; gl().g = g; gl().b = b; }
inline void glBegin(GLenum mode) { GlRecorder& s = gl(); s.cur = GlPrimitive(); s.cur.mode = mode; s.cur.r = s.r; s.cur.g = s.g; s.cur.b = s.b; s.cur.lineWidth = s.lineWidth; s.cur.pointSize = s.pointSize; }
inline void glVertex2f(GLfloat x, GLfloat y) { gl().cur.v.push_back(std::make_pair(x, y)); }
inline void glEnd() { gl().prims.push_back(gl().cur); }
inline void glLineWidth(GLfloat w) { gl().lineWidth = w; }
inline void glPointSize(GLfloat s) { gl().pointSize = s; }
inline void glRasterPos2f(GLfloat, GLfloat) {}
inline void glutBitmapCharacter(void*, int c) { gl().text += static_cast<char>(c); }
inline void glEnable(GLenum) {}
inline void glDisable(GLenum) {}
inline void glBlendFunc(GLenum, GLenum) {}
inline void glClearColor(GLfloat, GLfloat, GLfloat, GLfloat) {}
inline void glViewport(GLint, GLint, GLsizei, GLsizei) {}
inline void glMatrixMode(GLenum) {}
inline void glLoadIdentity() {}
inline void gluOrtho2D(GLdouble, GLdouble, GLdouble, GLdouble) {}
inline void glutSwapBuffers() { ++gl().swaps; }
inline void glutPostRedisplay() { ++gl().redisplays; }
inline void glutInitWindowSize(int, int) {}
inline void glutInitDisplayMode(unsigned) {}
inline int  glutCreateWindow(const char*) { return 1; }
inline void glutDisplayFunc(void (*)()) {}
inline void glutReshapeFunc(void (*)(int, int)) {}
inline void glutKeyboardFunc(void (*)(unsigned char, int, int)) { gl().keyboardRegistered = true; }
inline void glutMouseFunc(void (*)(int, int, int, int)) { gl().mouseRegistered = true; }
inline void glutMotionFunc(void (*)(int, int)) { gl().motionRegistered = true; }
#endif
