#pragma once
// GRIDLOCK 02  /  HALCYON    |    Two cities, one profile
// ============================================================================
//  GRIDLOCK '02  -  an open-world driving, stealing and skating game in one C++ file
//
//  New games start with a prologue, then Ironworks at 21:18. Take the Archive Line
//  on foot at The Span to visit the preserved 2002 city. Press E at the
//  terminal to return. Garages and local progress stay with each city.
//
//  Public domain under the Unlicense: https://unlicense.org, or the LICENSE file next to this one. Not ours to give away: Jolt Physics (MIT, keep the
//  notice above that part) and the lines from Miguel Andrade's Linux port and Exvin2's Windows port, who have not named terms. The movement clips are CC0.
//
//  Modular Windows build. Run BUILD.cmd from the project directory.
//  The game loads both audio banks from the end of the executable.
//
//  CONTROLS (always listed at the bottom of the screen; TAB shows all of them)
//    F2 .............. unfold IFONE or put it away. Mouse to select. ESC to go back.
//    W A S D / arrows  walk, drive, ride, steer      MOUSE ... look around
//    F ............... get in, steal it, get out     G ....... skateboard on / off
//    SPACE ........... jump, handbrake, ollie, hop   SHIFT ... sprint, manual, wheelie
//    J K L U I O N M . tricks on board, BMX and motorcycle
//    J or left click . punch, swing, fire, saw       Q or right click ... aim
//    1 2 3 4 ......... fists, bat, pistol, SMG       X ....... crouch
//    5 6 ............. rocket launcher, chain saw: walls open, low houses fall. Halcyon also carries long guns
//    E ............... talk, buy, answer a call, board the Archive Line, grab a bumper on the board
//    Z ............... cinematic replay of the last trick, stunt or crash
//    H horn, siren     B radio, music     V look back     C camera     R back on the wheels
//    M city map        P or ESC pause     CMD F (Mac) or F11 full screen     F3 frame times
//
//  SECTIONS, in this order
//    core math - renderer and shaders - lettering - the map - the world (streets,
//    landmarks, causeways, canals) and its streaming - people - vehicles - sound -
//    crash physics - two-wheelers - crowd - traffic - police - skating - the player -
//    replays - pickups - jobs - screens and saved progress - game loop and window
// ============================================================================

#if defined(__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <OpenGL/gl3ext.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#elif defined(__linux__)
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#define Font X11Font
#define Window X11Window
#define Cursor X11Cursor
#include <GL/glx.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#ifdef GRIDLOCK_VULKAN_HDR
#define VK_USE_PLATFORM_XLIB_KHR
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#endif
#undef Font
#undef Window
#undef Cursor
#include <alsa/asoundlib.h>
#include <cairo/cairo.h>
#include <fcntl.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#elif defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <unistd.h>
// Windows uses its own GL loader, Win32, GDI+ and WASAPI. Keep windows.h
// and its macros at the end of the file, after the platform-independent game.
// Adapted from Exvin2's Windows port (OminousIndustries/gridlock-02#3).
// The first half stands in for the few parts of Core Graphics and Core Text the game paints its signs with;
// the second half is the window, the keyboard and mouse, the sound output and the clock.
#include <cstddef>
#include <string>
#include <cstdint>

// ---- OpenGL ------------------------------------------------------------------
#ifndef APIENTRY
#define APIENTRY __stdcall  // keeps glcorearb.h from including <windows.h>
#endif
#include <GL/glcorearb.h>
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
// OpenGL 4.1 entry points. Load once, from the context or the system DLL.
#define PLAT_GL(X) \
  X(glActiveTexture, PFNGLACTIVETEXTUREPROC) \
  X(glAttachShader, PFNGLATTACHSHADERPROC) \
  X(glBeginQuery, PFNGLBEGINQUERYPROC) \
  X(glBindBuffer, PFNGLBINDBUFFERPROC) \
  X(glBindBufferBase, PFNGLBINDBUFFERBASEPROC) \
  X(glBindFramebuffer, PFNGLBINDFRAMEBUFFERPROC) \
  X(glBindRenderbuffer, PFNGLBINDRENDERBUFFERPROC) \
  X(glBindTexture, PFNGLBINDTEXTUREPROC) \
  X(glBindVertexArray, PFNGLBINDVERTEXARRAYPROC) \
  X(glBlendFunc, PFNGLBLENDFUNCPROC) \
  X(glBlendFuncSeparate, PFNGLBLENDFUNCSEPARATEPROC) \
  X(glBlendFunci, PFNGLBLENDFUNCIPROC) \
  X(glBlitFramebuffer, PFNGLBLITFRAMEBUFFERPROC) \
  X(glBufferData, PFNGLBUFFERDATAPROC) \
  X(glBufferSubData, PFNGLBUFFERSUBDATAPROC) \
  X(glCheckFramebufferStatus, PFNGLCHECKFRAMEBUFFERSTATUSPROC) \
  X(glClear, PFNGLCLEARPROC) \
  X(glClearBufferfv, PFNGLCLEARBUFFERFVPROC) \
  X(glClearColor, PFNGLCLEARCOLORPROC) \
  X(glClearDepth, PFNGLCLEARDEPTHPROC) \
  X(glClientWaitSync, PFNGLCLIENTWAITSYNCPROC) \
  X(glColorMaski, PFNGLCOLORMASKIPROC) \
  X(glCompileShader, PFNGLCOMPILESHADERPROC) \
  X(glCreateProgram, PFNGLCREATEPROGRAMPROC) \
  X(glCreateShader, PFNGLCREATESHADERPROC) \
  X(glCullFace, PFNGLCULLFACEPROC) \
  X(glDeleteBuffers, PFNGLDELETEBUFFERSPROC) \
  X(glDeleteFramebuffers, PFNGLDELETEFRAMEBUFFERSPROC) \
  X(glDeleteProgram, PFNGLDELETEPROGRAMPROC) \
  X(glDeleteRenderbuffers, PFNGLDELETERENDERBUFFERSPROC) \
  X(glDeleteShader, PFNGLDELETESHADERPROC) \
  X(glDeleteSync, PFNGLDELETESYNCPROC) \
  X(glDeleteTextures, PFNGLDELETETEXTURESPROC) \
  X(glDeleteVertexArrays, PFNGLDELETEVERTEXARRAYSPROC) \
  X(glDepthFunc, PFNGLDEPTHFUNCPROC) \
  X(glDepthMask, PFNGLDEPTHMASKPROC) \
  X(glDisable, PFNGLDISABLEPROC) \
  X(glDisableVertexAttribArray, PFNGLDISABLEVERTEXATTRIBARRAYPROC) \
  X(glDrawArrays, PFNGLDRAWARRAYSPROC) \
  X(glDrawArraysInstanced, PFNGLDRAWARRAYSINSTANCEDPROC) \
  X(glDrawBuffer, PFNGLDRAWBUFFERPROC) \
  X(glDrawBuffers, PFNGLDRAWBUFFERSPROC) \
  X(glDrawElements, PFNGLDRAWELEMENTSPROC) \
  X(glDrawElementsInstanced, PFNGLDRAWELEMENTSINSTANCEDPROC) \
  X(glEnable, PFNGLENABLEPROC) \
  X(glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC) \
  X(glEndQuery, PFNGLENDQUERYPROC) \
  X(glFenceSync, PFNGLFENCESYNCPROC) \
  X(glFinish, PFNGLFINISHPROC) \
  X(glFlush, PFNGLFLUSHPROC) \
  X(glFramebufferRenderbuffer, PFNGLFRAMEBUFFERRENDERBUFFERPROC) \
  X(glFramebufferTexture2D, PFNGLFRAMEBUFFERTEXTURE2DPROC) \
  X(glFramebufferTextureLayer, PFNGLFRAMEBUFFERTEXTURELAYERPROC) \
  X(glFrontFace, PFNGLFRONTFACEPROC) \
  X(glGenBuffers, PFNGLGENBUFFERSPROC) \
  X(glGenFramebuffers, PFNGLGENFRAMEBUFFERSPROC) \
  X(glGenQueries, PFNGLGENQUERIESPROC) \
  X(glGenRenderbuffers, PFNGLGENRENDERBUFFERSPROC) \
  X(glGenTextures, PFNGLGENTEXTURESPROC) \
  X(glGenVertexArrays, PFNGLGENVERTEXARRAYSPROC) \
  X(glGenerateMipmap, PFNGLGENERATEMIPMAPPROC) \
  X(glGetError, PFNGLGETERRORPROC) \
  X(glGetTexLevelParameteriv, PFNGLGETTEXLEVELPARAMETERIVPROC) \
  X(glGetTexParameterfv, PFNGLGETTEXPARAMETERFVPROC) \
  X(glGetFloatv, PFNGLGETFLOATVPROC) \
  X(glGetIntegerv, PFNGLGETINTEGERVPROC) \
  X(glGetProgramInfoLog, PFNGLGETPROGRAMINFOLOGPROC) \
  X(glGetProgramiv, PFNGLGETPROGRAMIVPROC) \
  X(glGetQueryObjectiv, PFNGLGETQUERYOBJECTIVPROC) \
  X(glGetQueryObjectui64v, PFNGLGETQUERYOBJECTUI64VPROC) \
  X(glGetShaderInfoLog, PFNGLGETSHADERINFOLOGPROC) \
  X(glGetShaderiv, PFNGLGETSHADERIVPROC) \
  X(glGetString, PFNGLGETSTRINGPROC) \
  X(glGetStringi, PFNGLGETSTRINGIPROC) \
  X(glGetUniformBlockIndex, PFNGLGETUNIFORMBLOCKINDEXPROC) \
  X(glGetUniformLocation, PFNGLGETUNIFORMLOCATIONPROC) \
  X(glLinkProgram, PFNGLLINKPROGRAMPROC) \
  X(glMapBufferRange, PFNGLMAPBUFFERRANGEPROC) \
  X(glMultiDrawArrays, PFNGLMULTIDRAWARRAYSPROC) \
  X(glMultiDrawElements, PFNGLMULTIDRAWELEMENTSPROC) \
  X(glMultiDrawElementsBaseVertex, PFNGLMULTIDRAWELEMENTSBASEVERTEXPROC) \
  X(glCopyBufferSubData, PFNGLCOPYBUFFERSUBDATAPROC) \
  X(glPixelStorei, PFNGLPIXELSTOREIPROC) \
  X(glPolygonOffset, PFNGLPOLYGONOFFSETPROC) \
  X(glReadBuffer, PFNGLREADBUFFERPROC) \
  X(glReadPixels, PFNGLREADPIXELSPROC) \
  X(glRenderbufferStorageMultisample, PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC) \
  X(glSampleMaski, PFNGLSAMPLEMASKIPROC) \
  X(glScissor, PFNGLSCISSORPROC) \
  X(glShaderSource, PFNGLSHADERSOURCEPROC) \
  X(glStencilFunc, PFNGLSTENCILFUNCPROC) \
  X(glStencilMask, PFNGLSTENCILMASKPROC) \
  X(glStencilOp, PFNGLSTENCILOPPROC) \
  X(glTexImage2D, PFNGLTEXIMAGE2DPROC) \
  X(glTexImage2DMultisample, PFNGLTEXIMAGE2DMULTISAMPLEPROC) \
  X(glTexImage3D, PFNGLTEXIMAGE3DPROC) \
  X(glTexParameterf, PFNGLTEXPARAMETERFPROC) \
  X(glTexParameteri, PFNGLTEXPARAMETERIPROC) \
  X(glTexSubImage2D, PFNGLTEXSUBIMAGE2DPROC) \
  X(glTexSubImage3D, PFNGLTEXSUBIMAGE3DPROC) \
  X(glUnmapBuffer, PFNGLUNMAPBUFFERPROC) \
  X(glUniform1f, PFNGLUNIFORM1FPROC) \
  X(glUniform1i, PFNGLUNIFORM1IPROC) \
  X(glUniform2f, PFNGLUNIFORM2FPROC) \
  X(glUniform3f, PFNGLUNIFORM3FPROC) \
  X(glUniform4fv, PFNGLUNIFORM4FVPROC) \
  X(glUniform4iv, PFNGLUNIFORM4IVPROC) \
  X(glUniformBlockBinding, PFNGLUNIFORMBLOCKBINDINGPROC) \
  X(glUniformMatrix4fv, PFNGLUNIFORMMATRIX4FVPROC) \
  X(glUseProgram, PFNGLUSEPROGRAMPROC) \
  X(glVertexAttrib1f, PFNGLVERTEXATTRIB1FPROC) \
  X(glVertexAttrib4f, PFNGLVERTEXATTRIB4FPROC) \
  X(glVertexAttribDivisor, PFNGLVERTEXATTRIBDIVISORPROC) \
  X(glVertexAttribPointer, PFNGLVERTEXATTRIBPOINTERPROC) \
  X(glViewport, PFNGLVIEWPORTPROC)
#define X(name, type) extern type name;
PLAT_GL(X)
#undef X
namespace plat {
void *glProc(const char *name);  // for those that not every driver has
}

// ---- Core Graphics / Core Text, as much of them as the game uses ---------------
typedef double CGFloat;
struct CGPoint {
  CGFloat x, y;
};
struct CGSize {
  CGFloat width, height;
};
struct CGRect {
  CGPoint origin;
  CGSize size;
};
struct CGAffineTransform {
  CGFloat a, b, c, d, tx, ty;
};
static const CGAffineTransform CGAffineTransformIdentity = {1, 0, 0, 1, 0, 0};
static inline CGRect CGRectMake(CGFloat x, CGFloat y, CGFloat w, CGFloat h) { return {{x, y}, {w, h}}; }

struct CFObject {
  virtual ~CFObject() {}
};
struct CGCanvas;  // a bitmap context
struct CFText;
struct CTFace;
struct CFDict;
struct CFRun;
struct CTRun;
typedef const CFObject *CFTypeRef;
typedef const CFText *CFStringRef;
typedef const CTFace *CTFontRef;
typedef const CFDict *CFDictionaryRef;
typedef const CFRun *CFAttributedStringRef;
typedef const CTRun *CTLineRef;
typedef CGCanvas *CGContextRef;
typedef const void *CGColorSpaceRef;
typedef uint16_t UniChar, CGGlyph;

enum { kCFStringEncodingUTF8 = 1 };
enum { kCGImageAlphaNone = 0, kCGImageAlphaPremultipliedLast = 1 };
enum CGLineCap { kCGLineCapButt, kCGLineCapRound };
enum CGLineJoin { kCGLineJoinMiter, kCGLineJoinRound };
enum CGTextDrawingMode { kCGTextFill, kCGTextStroke, kCGTextFillStroke };
enum CGBlendMode { kCGBlendModeNormal, kCGBlendModeClear };
enum { kCTFontOrientationHorizontal = 1 };
extern const void *const kCTFontAttributeName, *const kCTForegroundColorFromContextAttributeName, *const kCFBooleanTrue;
extern const int kCFTypeDictionaryKeyCallBacks, kCFTypeDictionaryValueCallBacks;

void CFRelease(const void *);
CFStringRef CFStringCreateWithCString(const void *, const char *, int);
CFDictionaryRef CFDictionaryCreate(const void *, const void **keys, const void **values, long n, const int *, const int *);
CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef, CFDictionaryRef);
CTFontRef CTFontCreateWithName(CFStringRef, CGFloat size, const void *);
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef);
double CTLineGetTypographicBounds(CTLineRef, CGFloat *, CGFloat *, CGFloat *);
void CTLineDraw(CTLineRef, CGContextRef);
CGFloat CTFontGetCapHeight(CTFontRef);
bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *, CGGlyph *, long n);
CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef, int, const CGGlyph *, CGRect *, long n);
double CTFontGetAdvancesForGlyphs(CTFontRef, int, const CGGlyph *, CGSize *, long n);
void CTFontDrawGlyphs(CTFontRef, const CGGlyph *, const CGPoint *, size_t n, CGContextRef);

CGColorSpaceRef CGColorSpaceCreateDeviceRGB();
CGColorSpaceRef CGColorSpaceCreateDeviceGray();
void CGColorSpaceRelease(CGColorSpaceRef);
// Colour pictures come out in the byte order B G R A. Grey ones are written to the caller's memory when the context is released.
CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t bits, size_t stride, CGColorSpaceRef, uint32_t info);
void CGContextRelease(CGContextRef);
void CGContextSaveGState(CGContextRef);
void CGContextRestoreGState(CGContextRef);
void CGContextTranslateCTM(CGContextRef, CGFloat, CGFloat);
void CGContextScaleCTM(CGContextRef, CGFloat, CGFloat);
void CGContextRotateCTM(CGContextRef, CGFloat);
void CGContextClipToRect(CGContextRef, CGRect);
void CGContextSetRGBFillColor(CGContextRef, CGFloat, CGFloat, CGFloat, CGFloat);
void CGContextSetRGBStrokeColor(CGContextRef, CGFloat, CGFloat, CGFloat, CGFloat);
void CGContextSetGrayFillColor(CGContextRef, CGFloat, CGFloat);
void CGContextSetLineWidth(CGContextRef, CGFloat);
void CGContextSetLineCap(CGContextRef, CGLineCap);
void CGContextSetLineJoin(CGContextRef, CGLineJoin);
void CGContextSetBlendMode(CGContextRef, CGBlendMode);
void CGContextFillRect(CGContextRef, CGRect);
void CGContextClearRect(CGContextRef, CGRect);
void CGContextStrokeRect(CGContextRef, CGRect);
void CGContextFillEllipseInRect(CGContextRef, CGRect);
void CGContextStrokeEllipseInRect(CGContextRef, CGRect);
void CGContextMoveToPoint(CGContextRef, CGFloat, CGFloat);
void CGContextAddLineToPoint(CGContextRef, CGFloat, CGFloat);
void CGContextAddQuadCurveToPoint(CGContextRef, CGFloat cx, CGFloat cy, CGFloat x, CGFloat y);
void CGContextClosePath(CGContextRef);
void CGContextFillPath(CGContextRef);
void CGContextStrokePath(CGContextRef);
void CGContextSetTextMatrix(CGContextRef, CGAffineTransform);
void CGContextSetTextPosition(CGContextRef, CGFloat, CGFloat);
void CGContextSetTextDrawingMode(CGContextRef, CGTextDrawingMode);

// ---- the machine ---------------------------------------------------------------
namespace plat {

enum class Do {
  KEY,     // code: a Mac key code, which is what the game's key table speaks; down, again (auto-repeat)
  TEXT,    // x: a character as the player's keyboard writes it, in UTF-16; code: its key; again
  MODS,    // down: shift, again: control
  BUTTON,  // code: 0 left, 1 right; down; x, y
  POINT,   // x, y: the pointer, in pixels from the top left of the picture
  TURN,    // x, y: raw mouse travel while the pointer is held
  WHEEL,   // y: notches, up is positive
  CLOSE,   // down: asked for on the keyboard; again: Windows is shutting down
  RELEASE, // another window took the mouse
  AWAY,    // another program has the keyboard now
  LAYOUT,  // the keys write something else now
  PLACE,   // the picture may have another size, or be on another screen
  TICK     // time for a picture, while Windows itself is busy moving or resizing the window
};
struct Event {
  Do what;
  int code = 0;
  bool down = false, again = false;
  float x = 0, y = 0;
};

void open(const char *title, void (*fn)(const Event &));  // window and OpenGL 4.1 context; ends the program with a message when it cannot
void show();
void hide();
void pump();
void swap();
bool hdrOpen(int w, int h);
GLuint hdrBegin(int w, int h);
bool hdrPresent();
void hdrClose();
float hdrPeakNits();
void size(int &w, int &h);
float dots();  // pixels per point of the screen the window is on
double hertz();
bool active();
bool seen();
bool full();
void toggleFull();
void grab(bool on);           // hold the pointer still and hide it
bool pointer(int &x, int &y);  // where it is; false when outside the picture
void labels(char *out);  // what is printed on the keys that are A to Z on an American keyboard

double now();
bool beat(double &t, double &hz);
void nap(double seconds);

std::wstring utf16(const char *s);
std::string regionalDate(int year, int month, int day, bool &h24);
void logTo(const char *file);  // stderr of a program without a console
const char *home();            // folder for saved games, with forward slashes, or ""
bool replaceFile(const char *from, const char *to);
void *pages(size_t bytes);  // zeroed memory straight from the system
void dropPages(void *);

typedef void (*Render)(void *self, float *L, float *R, int n);
void *soundStart(Render fn, void *self, int rate);  // null when there is no way to make sound at all
void soundStop(void *);
}  // namespace plat
#else
#error "Gridlock requires macOS, Linux or Windows."
#endif

#include <algorithm>
#include <array>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
#include <atomic>
#include <chrono>
#include <cerrno>
#include <ctime>
#ifdef __APPLE__
#include <xlocale.h>
#else
#include <locale.h>
#endif
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <future>
#include <memory>
#include <vector>
inline float gReach=1;

// Xbox layout. Raw state is platform independent so both editions use the same
// dead zones, trigger calibration, device ownership and button artwork.
namespace Gamepad {
enum Button : unsigned {
  North=1, South=2, West=4, East=8, Menu=16, ViewBtn=32, LS=64, RS=128,
  LB=256, RB=512, A=4096, B=8192, X=16384, Y=32768, LT=65536, RT=131072
};
enum Context { Walk, Drive, Bike, Skate, Swim, Air, Venue, Phone, Dialogue, Film, Nav, Map, Travel, Train, Shop, Replay, Photo };
struct Raw {
  int slot=-1;
  unsigned keys=0;
  int lx=0,ly=0,rx=0,ry=0,lt=0,rt=0;
};
Raw read(double now);
inline bool connected=false;
inline Context mode=Walk;
inline bool modifier=false;
struct Stick {
  float x=0,y=0;
  Stick(int a,int b,float threshold,float curve){
    const float r=sqrtf(float(a)*a+float(b)*b);
    if(r<=threshold)return;
    const float n=std::min(1.f,(r-threshold)/(31900.f-threshold));
    const float f=n*(1.f-curve+curve*n)/r;
    x=a*f;y=b*f;
  }
};
inline float trigger(int n){return std::clamp((n-26)/224.f,0.f,1.f);}
inline std::string label(const std::string &key){
  if(key.empty())return {};
  if(key[0]=='@')return key.substr(1);
  const bool drive=mode==Drive||mode==Bike,board=mode==Skate;
  if(key=="ESC")return "B";
  if(key=="ENTER")return "A";
  if(key=="P")return "MENU";
  if(key=="F2")return "UP";
  if(key=="MOUSE")return "RS";
  if(key=="WHEEL")return "LB/RB";
  if(key=="WASD")return "LS";
  if(key=="TAB")return "DOWN";
  if(key=="SPACE")return mode==Air?"LS":"A";
  if(key=="V")return mode==Train?"RS":mode==Drive?"B":"VIEW+LS";
  if(key=="Y"||key=="C")return "RS";
  if(key=="M")return mode==Replay?"Y":"VIEW";
  if(key=="W"||key=="S"){
    if(drive||mode==Air||board)return key=="W"?"RT":"LT";
    if(mode==Photo)return "LS";
    return mode==Nav?"D-PAD":"LS";
  }
  if(key=="A"||key=="D")return mode==Nav?"D-PAD":"LS";
  if(key=="SHIFT")return mode==Bike?"LEFT":"LS";
  if(key=="E")return mode==Photo?"RB":mode==Map?"RT":mode==Shop?"B":mode==Dialogue||mode==Film?"A":"X";
  if(key=="Q")return mode==Photo?"LB":mode==Map?"LT":mode==Nav?"LB":"LT";
  if(key=="F")return "Y";
  if(key=="G")return "LEFT";
  if(key=="H")return "LS";
  if(key=="X")return mode==Nav?"RB":"B";
  if(key=="B")return mode==Drive?"RB":mode==Replay?"X":"VIEW+X";
  if(key=="T")return mode==Map||mode==Travel?"Y":mode==Train?"LB/RB":"DOWN";
  if(key=="Z")return mode==Replay?"Y":"VIEW+B";
  if(key=="R")return mode==Air||mode==Map||mode==Photo?"X":mode==Train||mode==Shop?"Y":"VIEW+Y";
  if(key=="J")return board||mode==Bike?"B":"RT";
  if(key=="K")return board||mode==Bike?"LB":"VIEW+RT";
  if(key=="L")return "RB";
  if(key=="U")return "VIEW+A";
  if(key=="I")return "VIEW+LB";
  if(key=="O")return "VIEW+LT";
  if(key=="N")return "VIEW+RT";
  if(key=="CLICK"||key=="CTRL")return "RT";
  if(key=="RIGHT CLICK")return "LT";
  if(key.size()==1&&key[0]>='1'&&key[0]<='8')return "LB/RB";
  return key;
}
inline std::string group(const std::string &s){
  if(s=="W A S D")return mode==Shop?"@D-PAD":"@LS";
  if(s=="A D")return mode==Nav?"@D-PAD":"@LS";
  if(s=="W S")return mode==Nav?"@D-PAD":mode==Photo?"@LS":"@RT @LT";
  if(s=="Q E")return mode==Photo?"@LB @RB":"@LT @RT";
  if(s=="Q X")return "@LB @RB";
  return s;
}
}


namespace Campaign {
  constexpr int count=5;
  // Transfers are scoped to a single child process. A desktop launch always
  // goes to the main menu, even after an interrupted crossing.
  inline int request=0, active=0, next=0;
}
