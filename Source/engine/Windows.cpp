#include "halcyon/Mouse.hpp"
#include "halcyon/FloatMode.hpp"
using HAL::MouseSpeed;using HAL::quickFloats;
#ifdef _WIN32
// The window, OpenGL, the keyboard and mouse, sound output, the clock and files, for Windows 10 and later.
#include <initguid.h>
#include <windows.h>
#include <windowsx.h>
#include <xinput.h>
// XInput 9.1.0 is an inbox Windows component. Never poll empty user
// indexes per frame, and never let a newly attached pad steal an active one.
namespace Gamepad {
Raw read(double now){
  static int current=-1;
  static double scan=0;
  XINPUT_STATE p{};
  if(current>=0&&XInputGetState(current,&p)!=ERROR_SUCCESS){current=-1;scan=0;}
  if(current<0&&now>=scan){
    scan=now+.58;
    for(int i=0;i<XUSER_MAX_COUNT;++i)if(XInputGetState(i,&p)==ERROR_SUCCESS){current=i;break;}
  }
  if(current<0)return {};
  const auto &s=p.Gamepad;
  return {current,s.wButtons,s.sThumbLX,s.sThumbLY,s.sThumbRX,s.sThumbRY,s.bLeftTrigger,s.bRightTrigger};
}
static_assert(A==XINPUT_GAMEPAD_A && North==XINPUT_GAMEPAD_DPAD_UP && RS==XINPUT_GAMEPAD_RIGHT_THUMB);
}


#include <audioclient.h>
#include <avrt.h>
#include <dwmapi.h>
#include <ksmedia.h>
#include <mmdeviceapi.h>
#include <timeapi.h>

#define X(name, type) type name;
PLAT_GL(X)
#undef X

namespace plat {
static HWND win;
static HDC dc;
static HGLRC rc;
static void (*tell)(const Event &);
static bool grabbed = false, wide = false;
static POINT held;  // where the pointer was when it was taken
static WINDOWPLACEMENT before = {sizeof before};
static bool needsFit = false;    // the window or its monitor may have changed size
static int refits = 0;           // how often the size may still be corrected
static ULONGLONG leftFull = 0;   // when full screen was left; 0 once the player takes hold of the frame
static float absoluteX = -1, absoluteY = -1;

std::wstring utf16(const char *s) {
  std::wstring w((size_t)std::max(1, MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0)), 0);
  MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], (int)w.size());
  w.resize(wcslen(w.c_str()));
  return w;
}
// Read the user's regional overrides without changing CRT locale or save-file formatting.
[[maybe_unused]] std::string regionalDate(int year, int month, int day, bool &h24) {
  wchar_t hours[4]{}, date[96]{};
  h24 = !GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_ITIME, hours, 4) || hours[0] != L'0';
  SYSTEMTIME q{};
  q.wYear = (WORD)year;
  q.wMonth = (WORD)month;
  q.wDay = (WORD)day;
  char out[384]{};
  if (!GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &q, nullptr, date, 96) ||
      !WideCharToMultiByte(CP_UTF8, 0, date, -1, out, (int)sizeof out, nullptr, nullptr)) return {};
  return out;
}
[[noreturn]] static void fail(const char *why) {
  fprintf(stderr, "%s\n", why);
  MessageBoxW(nullptr, utf16(why).c_str(), L"Gridlock '02", MB_ICONERROR);
  exit(1);
}

// ---- keys ------------------------------------------------------------------------
// By their place on the keyboard: a PC scan code becomes the key code a Mac has for the same place.
static int macKey(int scan, bool ext) {
  static const signed char K[0x3a] = {-1, 53, 18, 19, 20, 21, 23, 22, 26, 28, 25, 29, 27, 24, 51, 48, 12, 13, 14, 15, 17, 16, 32, 34, 31, 35, 33, 30, 36,
                                      -1, 0,  1,  2,  3,  5,  4,  38, 40, 37, 41, 39, 50, -1, 42, 6,  7,  8,  9,  11, 45, 46, 43, 47, 44, -1, 67, -1, 49};
  if (ext) return scan == 0x48 ? 126 : scan == 0x50 ? 125 : scan == 0x4b ? 123 : scan == 0x4d ? 124 : scan == 0x1c ? 76 : -1;
  if (scan == 0x38) return 58;  // left Alt / IFONE cursor
  if (scan == 0x3c) return 120;  // F2
  if (scan == 0x3d) return 99;  // F3
  return scan < 0x3a ? K[scan] : -1;
}
void labels(char *out) {
  static const unsigned char SCAN[26] = {0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                         0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};
  const HKL kb = GetKeyboardLayout(0);
  for (int i = 0; i < 26; i++) {
    const UINT c = MapVirtualKeyExW(MapVirtualKeyExW(SCAN[i], MAPVK_VSC_TO_VK, kb), MAPVK_VK_TO_CHAR, kb);
    out[i] = c > 32 && c < 127 ? (char)toupper((int)c) : (char)('A' + i);  // a dead key has its top bit set and stays as it is
  }
}
// ---- the window --------------------------------------------------------------------
static void hold() {
  RECT r;
  GetClientRect(win, &r);
  POINT c = {(r.left + r.right) / 2, (r.top + r.bottom) / 2};
  ClientToScreen(win, &c);
  const RECT one = {c.x, c.y, c.x + 1, c.y + 1};
  ClipCursor(&one);
}
// The pointer speed in the settings of Windows, 1 to 20, as pixels for one count of the mouse. "Enhance pointer precision" has a table of its own.
static float reach() {
  int s = 10, how[3] = {};
  SystemParametersInfoW(SPI_GETMOUSESPEED, 0, &s, 0);
  if (SystemParametersInfoW(SPI_GETMOUSE, 0, how, 0) && how[2]) return std::max(1, s) / 10.f;
  return s < 3 ? std::max(1, s) / 32.f : s < 10 ? (s - 2) / 8.f : 1 + (std::min(s, 20) - 10) / 4.f;
}
void grab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  absoluteX = absoluteY = -1;
  if (on) {
    gReach = reach();
    GetCursorPos(&held);
    hold();
    SetCursor(nullptr);
  } else {
    ClipCursor(nullptr);
    if (active()) SetCursorPos(held.x, held.y);
    SetCursor(LoadCursor(nullptr, IDC_ARROW));
  }
}
static void send(Do what, int code = 0, bool down = false, bool again = false, float x = 0, float y = 0) {
  if (!tell) return;
  Event e;
  e.what = what;
  e.code = code;
  e.down = down;
  e.again = again;
  e.x = x;
  e.y = y;
  tell(e);
}
static void raw(HRAWINPUT h) {
  RAWINPUT in;
  UINT n = sizeof in;
  if (GetRawInputData(h, RID_INPUT, &in, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || in.header.dwType != RIM_TYPEMOUSE || !grabbed) return;
  const RAWMOUSE &m = in.data.mouse;
  float x = (float)m.lLastX, y = (float)m.lLastY;
  if (m.usFlags & MOUSE_MOVE_ABSOLUTE) {  // a remote desktop or a virtual machine tells places, not steps

    const bool desk = m.usFlags & MOUSE_VIRTUAL_DESKTOP;
    const float qx = x / 65535 * GetSystemMetrics(desk ? SM_CXVIRTUALSCREEN : SM_CXSCREEN), qy = y / 65535 * GetSystemMetrics(desk ? SM_CYVIRTUALSCREEN : SM_CYSCREEN);
    const float k = MouseSpeed::POINTS / MouseSpeed::COUNTS;  // pixels of a pointer that ends at the edge of the screen: that far has to be enough
    x = absoluteX < 0 ? 0 : (qx - absoluteX) * k;
    y = absoluteY < 0 ? 0 : (qy - absoluteY) * k;
    absoluteX = qx;
    absoluteY = qy;
    gReach = 1 / k;
  }
  if (x || y) send(Do::TURN, 0, false, false, x, y);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYUP: {
      const bool down = m == WM_KEYDOWN || m == WM_SYSKEYDOWN, again = down && (b & (1 << 30)), alt = b & (1 << 29);
      if (a == VK_F4 && alt) {
        if (down && !again) send(Do::CLOSE, 0, true);
        return 0;
      }
      if (a == VK_F11 || (a == VK_RETURN && alt)) {
        if (down && !again) toggleFull();
        return 0;
      }
      if (a == VK_SHIFT || a == VK_CONTROL) {
        // CTRL fires. AltGr, the right ALT of most keyboards, brings a left CTRL along that nobody has pressed, right ahead of itself.
        MSG n;
        const bool altGr = GetKeyState(VK_RMENU) < 0 || (a == VK_CONTROL && down && PeekMessageW(&n, w, WM_KEYFIRST, WM_KEYLAST, PM_NOREMOVE) &&
                                                         n.wParam == VK_MENU && (n.lParam & (1 << 24)));
        send(Do::MODS, 0, GetKeyState(VK_SHIFT) < 0, GetKeyState(VK_CONTROL) < 0 && !altGr);
        return 0;
      }
      if (a == VK_PACKET) return 0;  // a character without a key, from a touch keyboard or a remote desktop: it comes as WM_CHAR
      // A tool that presses keys, such as one that puts a game pad on them, may leave the scan code out: then the place is that of the key it names.
      const int scan = (b >> 16) & 0xff, k = macKey(scan || a >= VK_BROWSER_BACK ? scan : (int)MapVirtualKeyW((UINT)a, MAPVK_VK_TO_VSC), b & (1 << 24));
      if (k >= 0) send(Do::KEY, k, down, again);
      return m == WM_SYSKEYUP || m == WM_SYSKEYDOWN ? DefWindowProcW(w, m, a, b) : 0;
    }
    case WM_CHAR:  // what the keys write: Windows has seen to Shift, AltGr, Caps Lock, accents and the keypad
      send(Do::TEXT, macKey((b >> 16) & 0xff, b & (1 << 24)), true, b & (1 << 30), (float)a);
      return 0;
    case WM_SYSCHAR:
      return 0;  // else Windows beeps
    case WM_INPUTLANGCHANGE:
      send(Do::LAYOUT);
      break;
    case WM_SYSCOMMAND:
      if ((a & 0xfff0) == SC_KEYMENU) return 0;  // ALT is no way into a menu that does not exist
      break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: {
      const bool down = m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN;
      if (down)
        SetCapture(w);
      else if (!(a & (MK_LBUTTON | MK_RBUTTON)))
        ReleaseCapture();
      send(Do::BUTTON, m == WM_RBUTTONDOWN || m == WM_RBUTTONUP, down, false, (float)GET_X_LPARAM(b), (float)GET_Y_LPARAM(b));
      return 0;
    }
    case WM_CAPTURECHANGED:
      if ((HWND)b != w) send(Do::RELEASE);
      return 0;
    case WM_MOUSEMOVE:
      if (!grabbed) send(Do::POINT, 0, false, false, (float)GET_X_LPARAM(b), (float)GET_Y_LPARAM(b));
      return 0;
    case WM_MOUSEWHEEL:
      send(Do::WHEEL, 0, false, false, 0, (float)GET_WHEEL_DELTA_WPARAM(a) / WHEEL_DELTA);
      return 0;
    case WM_INPUT:
      raw((HRAWINPUT)b);
      break;
    case WM_SETCURSOR:
      if (LOWORD(b) == HTCLIENT) {
        SetCursor(grabbed ? nullptr : LoadCursor(nullptr, IDC_ARROW));
        return TRUE;
      }
      break;
    case WM_MOUSEACTIVATE:
      if (LOWORD(b) == HTCLIENT) return MA_ACTIVATEANDEAT;  // a click that only brings the window back does nothing else
      break;
    case WM_ACTIVATE:

      if (LOWORD(a) == WA_INACTIVE) send(Do::AWAY);
      return 0;
    case WM_ENTERSIZEMOVE:
      leftFull = 0;
      SetTimer(w, 1, USER_TIMER_MINIMUM, nullptr);
      return 0;
    case WM_EXITSIZEMOVE:
      KillTimer(w, 1);
      send(Do::PLACE);
      return 0;
    case WM_TIMER:
      send(Do::TICK);
      return 0;
    case WM_DISPLAYCHANGE:
      refits = 10;
      // fall through
    case WM_SIZE:
    case WM_MOVE:
      needsFit = true;
      if (grabbed) hold();
      send(Do::PLACE);
      return 0;
    case WM_DPICHANGED: {
      const RECT *r = (const RECT *)b;
      needsFit = true;
      if (!wide) SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_GETMINMAXINFO: {
      RECT r = {0, 0, 640, 360};
      AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
      ((MINMAXINFO *)b)->ptMinTrackSize = {r.right - r.left, r.bottom - r.top};
      return 0;
    }
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT:
      ValidateRect(w, nullptr);
      return 0;
    case WM_CLOSE:
      send(Do::CLOSE);
      return 0;
    case WM_QUERYENDSESSION:
      return TRUE;
    case WM_ENDSESSION:
      if (a) send(Do::CLOSE, 0, false, true);
      return 0;
  }
  return DefWindowProcW(w, m, a, b);
}

static void APIENTRY glSays(GLenum, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar *text, const void *) {
  if (severity != GL_DEBUG_SEVERITY_NOTIFICATION) fprintf(stderr, "OpenGL %x %u: %s\n", type, id, text);
}
void *glProc(const char *name) {
  void *p = (void *)wglGetProcAddress(name);
  if ((INT_PTR)p >= -1 && (INT_PTR)p <= 3) p = (void *)GetProcAddress(GetModuleHandleW(L"opengl32.dll"), name);
  return p;
}
static void openGL() {
  PIXELFORMATDESCRIPTOR p = {};
  p.nSize = sizeof p;
  p.nVersion = 1;
  p.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  p.iPixelType = PFD_TYPE_RGBA;
  p.cColorBits = 24;
  dc = GetDC(win);
  const int fmt = dc ? ChoosePixelFormat(dc, &p) : 0;
  if (!fmt || !SetPixelFormat(dc, fmt, &p)) fail("Could not select an OpenGL pixel format.");
  const HGLRC old = wglCreateContext(dc);
  if (!old || !wglMakeCurrent(dc, old)) fail("OpenGL could not be started. A newer graphics driver may help.");
  typedef HGLRC(WINAPI * Create)(HDC, HGLRC, const int *);
  const Create create = (Create)glProc("wglCreateContextAttribsARB");
  const bool debug = _wgetenv(L"GRIDLOCK_GL_DEBUG") != nullptr;
  const int want[] = {0x2091, 4, 0x2092, 1, 0x9126 /*profile*/, 1 /*core*/, 0x2094 /*flags*/, debug ? 1 : 0, 0};
  rc = create ? create(dc, nullptr, want) : nullptr;
  if (!rc) fail("This game needs OpenGL 4.1, which the graphics driver of this PC does not offer.");
  if (!wglMakeCurrent(dc, rc)) fail("Could not activate the OpenGL 4.1 core context.");
  wglDeleteContext(old);
  auto find = [](const char *n) {
    void *f = glProc(n);
    if (!f) fail((std::string("The graphics driver lacks ") + n + ".").c_str());
    return f;
  };
#define X(name, type) name = (type)find(#name);
  PLAT_GL(X)
#undef X
  if (const auto every = (BOOL(WINAPI *)(int))glProc("wglSwapIntervalEXT")) every(1);
  if (debug)
    if (const auto on = (PFNGLDEBUGMESSAGECALLBACKPROC)glProc("glDebugMessageCallback")) {
      const auto name = (PFNGLGETSTRINGPROC)find("glGetString");
      fprintf(stderr, "%s, OpenGL %s\n", (const char *)name(GL_RENDERER), (const char *)name(GL_VERSION));
      ((PFNGLENABLEPROC)find("glEnable"))(GL_DEBUG_OUTPUT_SYNCHRONOUS);
      on(glSays, nullptr);
    }
}
void open(const char *title, void (*fn)(const Event &)) {
  using SetDpi = BOOL(WINAPI *)(DPI_AWARENESS_CONTEXT);
  auto setDpi = (SetDpi)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
  if (!setDpi || !setDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) SetProcessDPIAware();
  if (timeBeginPeriod(1) == TIMERR_NOERROR) atexit([] { timeEndPeriod(1); });
  DisableProcessWindowsGhosting();  // the first start, when the driver compiles the shaders, is long but not stuck
  const HINSTANCE me = GetModuleHandleW(nullptr);
  WNDCLASSEXW c = {};
  c.cbSize = sizeof c;
  c.style = CS_OWNDC;
  c.lpfnWndProc = proc;
  c.hInstance = me;
  auto icon = [&](int w, int h) { return (HICON)LoadImageW(me, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(w), GetSystemMetrics(h), 0); };
  c.hIcon = icon(SM_CXICON, SM_CYICON);
  c.hIconSm = icon(SM_CXSMICON, SM_CYSMICON);
  c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  c.lpszClassName = L"Gridlock02";
  if (!RegisterClassExW(&c)) fail("The window class could not be registered.");
  RECT s;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &s, 0);
  const double sw = s.right - s.left, sh = s.bottom - s.top, k = GetDpiForSystem() / 96., h = std::min(std::min(1440 * k, sw * .92) * .5625, sh * .9);
  RECT r = {0, 0, (LONG)(h / .5625), (LONG)h};
  AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
  const int w = r.right - r.left, t = r.bottom - r.top;
  win = CreateWindowExW(0, c.lpszClassName, utf16(title).c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, s.left + ((int)sw - w) / 2, s.top + ((int)sh - t) / 2, w, t, nullptr,
                        nullptr, me, nullptr);
  if (!win) fail("The window could not be opened.");
  // The game takes keys and not words: an input method for Chinese, Japanese or Korean would lay a window of its own over the street at W A S D.
  if (const HMODULE m = LoadLibraryW(L"imm32.dll"))
    if (const auto off = (void *(WINAPI *)(HWND, void *))(void *)GetProcAddress(m, "ImmAssociateContext")) off(win, nullptr);
  openGL();
  const RAWINPUTDEVICE mouse = {1, 2, 0, win};
  if (!RegisterRawInputDevices(&mouse, 1, sizeof mouse)) fail("Could not register the mouse for relative input.");
  tell = fn;
}
void show() {
  ShowWindow(win, SW_SHOWNORMAL);
  SetForegroundWindow(win);
}
void hide() {
  tell = nullptr;
  grab(false);

  ShowWindow(win, SW_HIDE);
}
// Under Wine a late answer from the window manager can undo a change to or from full screen. These two notice that and repair it.
static bool monitor(RECT &r) {
  MONITORINFO i;
  i.cbSize = sizeof i;
  if (!GetMonitorInfoW(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &i)) return false;
  r = i.rcMonitor;
  return true;
}
// Full screen has just been left, but the restored window is still as large as the monitor, which it was not before.
static bool stale() {
  if (wide || !leftFull || GetTickCount64() - leftFull > 3000 || before.showCmd == SW_SHOWMAXIMIZED || IsIconic(win) || IsZoomed(win)) return false;
  RECT m, r;
  if (!monitor(m) || !GetWindowRect(win, &r)) return false;
  auto large = [&](const RECT &q) { return q.right - q.left >= m.right - m.left && q.bottom - q.top >= m.bottom - m.top; };
  return large(r) && !large(before.rcNormalPosition);
}
// True when the window had to be put back.
static bool fit() {
  if (!wide) {
    if (!stale()) return false;
    WINDOWPLACEMENT p = before;
    p.showCmd = SW_SHOWNOACTIVATE;
    SetWindowPlacement(win, &p);
    return true;
  }
  RECT m, r;
  if (IsIconic(win) || !monitor(m) || !GetWindowRect(win, &r) || EqualRect(&r, &m)) return false;
  SetWindowPos(win, nullptr, m.left, m.top, m.right - m.left, m.bottom - m.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
  return true;
}
void pump() {
  MSG m;
  while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
    TranslateMessage(&m);
    DispatchMessageW(&m);
  }
  if (needsFit && refits > 0) {
    needsFit = false;  // before the call: a correction sends WM_SIZE at once, which asks for another look
    if (fit()) refits--;
  }
}
void swap() { SwapBuffers(dc); }
void size(int &w, int &h) {
  RECT r;
  GetClientRect(win, &r);
  w = r.right;
  h = r.bottom;
}
float dots() { return GetDpiForWindow(win) / 96.f; }
double hertz() {
  MONITORINFOEXW i;
  i.cbSize = sizeof i;
  DEVMODEW d = {};
  d.dmSize = sizeof d;
  if (!GetMonitorInfoW(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &i) || !EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &d)) return 0;
  return d.dmDisplayFrequency;
}
// When the main screen last turned a page and how many it turns a second, as the window manager tells. Another screen keeps a beat of its own.
bool beat(double &t, double &hz) {
  using Ask = HRESULT(WINAPI *)(HWND, DWM_TIMING_INFO *);
  static const Ask ask = [] {
    const HMODULE m = LoadLibraryW(L"dwmapi.dll");
    return m ? (Ask)(void *)GetProcAddress(m, "DwmGetCompositionTimingInfo") : nullptr;
  }();
  MONITORINFO m;
  m.cbSize = sizeof m;
  if (!ask || !GetMonitorInfoW(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &m) || !(m.dwFlags & MONITORINFOF_PRIMARY)) return false;
  DWM_TIMING_INFO i = {};
  i.cbSize = sizeof i;
  LARGE_INTEGER f;
  if (FAILED(ask(nullptr, &i)) || !i.qpcVBlank || !i.qpcRefreshPeriod || !QueryPerformanceFrequency(&f)) return false;
  t = (double)i.qpcVBlank / (double)f.QuadPart;
  hz = (double)f.QuadPart / (double)i.qpcRefreshPeriod;
  return fabs(t - now()) < .1;
}
bool active() { return GetForegroundWindow() == win; }
bool seen() { return !IsIconic(win); }
bool full() { return wide; }
void toggleFull() {
  const LONG_PTR style = GetWindowLongPtrW(win, GWL_STYLE);
  const bool keep = stale();  // the place to return to is still the last one
  wide = !wide;
  needsFit = true;
  refits = 10;
  if (wide) {
    MONITORINFO i;
    i.cbSize = sizeof i;
    if (!keep) GetWindowPlacement(win, &before);
    GetMonitorInfoW(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &i);
    SetWindowLongPtrW(win, GWL_STYLE, (style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
    SetWindowPos(win, HWND_TOP, i.rcMonitor.left, i.rcMonitor.top, i.rcMonitor.right - i.rcMonitor.left, i.rcMonitor.bottom - i.rcMonitor.top,
                 SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
  } else {
    leftFull = GetTickCount64();
    SetWindowLongPtrW(win, GWL_STYLE, (style & ~(LONG_PTR)WS_POPUP) | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(win, &before);
    SetWindowPos(win, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER);
  }
}
bool pointer(int &x, int &y) {
  POINT p;
  RECT r;
  GetCursorPos(&p);
  ScreenToClient(win, &p);
  GetClientRect(win, &r);
  x = p.x;
  y = p.y;
  return PtInRect(&r, p);
}

// ---- the clock -----------------------------------------------------------------------
double now() {
  static const double k = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1. / (double)f.QuadPart;
  }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return (double)t.QuadPart * k;
}
void nap(double s) {
  static const HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, 2 /*high resolution*/, TIMER_ALL_ACCESS);
  LARGE_INTEGER due;
  due.QuadPart = -(LONGLONG)(s * 1e7);
  if (due.QuadPart >= 0) return;
  if (t && SetWaitableTimer(t, &due, 0, nullptr, nullptr, FALSE))
    WaitForSingleObject(t, INFINITE);
  else
    Sleep((DWORD)(s * 1000));
}

// ---- files -----------------------------------------------------------------------------
const char *home() {
  static const std::string s = [] {
    const wchar_t *w = _wgetenv(L"APPDATA");
    if (!w || !*w) return std::string();
    std::string o((size_t)WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr), 0);
    if (o.empty() || !WideCharToMultiByte(CP_UTF8, 0, w, -1, &o[0], (int)o.size(), nullptr, nullptr)) return std::string();
    o.resize(o.size() - 1);
    std::replace(o.begin(), o.end(), '\\', '/');
    return o;
  }();
  return s.c_str();
}
void logTo(const char *file) {
  const HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
  if ((!h || h == INVALID_HANDLE_VALUE || GetFileType(h) == FILE_TYPE_UNKNOWN) && _wfreopen(utf16(file).c_str(), L"w", stderr)) setvbuf(stderr, nullptr, _IONBF, 0);
}
bool replaceFile(const char *from, const char *to) {
  return MoveFileExW(utf16(from).c_str(), utf16(to).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
void *pages(size_t n) {
  void *p = VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
  if (!p) fail("There is not enough memory.");
  return p;
}
void dropPages(void *p) { VirtualFree(p, 0, MEM_RELEASE); }

// ---- sound -------------------------------------------------------------------------------
// WASAPI in shared mode. Windows converts to whatever the device runs at. When the device goes away or another becomes the default, it starts over there.
template <class T>
struct Com {
  T *p = nullptr;
  ~Com() {
    if (p) p->Release();
  }
  T *operator->() const { return p; }
};
struct Sound {
  Render fn;
  void *self;
  int rate;
  std::atomic<bool> stop{false};
  HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  std::thread th;

  static std::wstring name(IMMDevice *d) {
    LPWSTR s = nullptr;
    if (!d || FAILED(d->GetId(&s))) return L"";
    const std::wstring o = s;
    CoTaskMemFree(s);
    return o;
  }
  void session(IMMDeviceEnumerator *all) {
    Com<IMMDevice> dev;
    Com<IAudioClient> client;
    Com<IAudioRenderClient> out;
    if (FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &dev.p))) return;
    const std::wstring id = name(dev.p);
    if (FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&client.p))) return;
    WAVEFORMATEX f = {};
    f.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    f.nChannels = 2;
    f.nSamplesPerSec = (DWORD)rate;
    f.wBitsPerSample = 32;
    f.nBlockAlign = 8;
    f.nAvgBytesPerSec = (DWORD)rate * 8;
    UINT32 size = 0;
    if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                  AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 400000, 0, &f,
                                  nullptr)) ||
        FAILED(client->SetEventHandle(wake)) || FAILED(client->GetBufferSize(&size)) ||
        FAILED(client->GetService(__uuidof(IAudioRenderClient), (void **)&out.p)) || FAILED(client->Start()))
      return;
    std::vector<float> l(512), r(512);
    double check = now();
    while (!stop) {
      WaitForSingleObject(wake, 200);
      UINT32 used = 0;
      if (FAILED(client->GetCurrentPadding(&used)) || used > size) return;
      for (UINT32 left = size - used; left && !stop;) {
        const UINT32 n = std::min<UINT32>(left, 512);
        BYTE *b;
        if (FAILED(out->GetBuffer(n, &b))) return;
        fn(self, l.data(), r.data(), (int)n);
        for (UINT32 i = 0; i < n; i++) {
          ((float *)b)[i * 2] = l[i];
          ((float *)b)[i * 2 + 1] = r[i];
        }
        if (FAILED(out->ReleaseBuffer(n, 0))) return;
        left -= n;
      }
      if (now() - check > 1) {
        check = now();
        Com<IMMDevice> d;
        if (SUCCEEDED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d.p)) && name(d.p) != id) break;
      }
    }
    client->Stop();
  }
  void run() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return;
    DWORD task = 0;
    HANDLE mm = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
    quickFloats();
    {
      Com<IMMDeviceEnumerator> all;
      if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&all.p)))
        while (!stop) {
          session(all.p);
          for (int i = 0; i < 5 && !stop; i++) Sleep(100);
        }
    }
    if (mm) AvRevertMmThreadCharacteristics(mm);
    CoUninitialize();
  }
};
void *soundStart(Render fn, void *self, int rate) {
  Sound *s = new Sound;
  if (!s->wake) { delete s; return nullptr; }
  s->fn = fn;
  s->self = self;
  s->rate = rate;
  s->th = std::thread([s] { s->run(); });
  return s;
}
void soundStop(void *p) {
  Sound *s = (Sound *)p;
  s->stop = true;
  SetEvent(s->wake);
  s->th.join();
  CloseHandle(s->wake);
  delete s;
}
}  // namespace plat

// Windows HDR. The OpenGL window stays intact. Only the child presents through DXGI,
// so falling back to the original SDR swap needs no new pixel format or GL context.
#include <GL/wglext.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

namespace plat {
using Microsoft::WRL::ComPtr;
struct HdrScreen {
  ComPtr<IDXGIFactory2> factory;
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> context;
  ComPtr<IDXGISwapChain3> chain;
  ComPtr<ID3D11Texture2D> surface, back;
  HMONITOR monitor = nullptr;
  HWND child = nullptr;
  HANDLE bridge = nullptr, object = nullptr;
  GLuint fb = 0, rb = 0;
  int width = 0, height = 0;
  float peak = 0;
  bool locked = false, probed = false, capable = false;
  PFNWGLDXOPENDEVICENVPROC connect = nullptr;
  PFNWGLDXCLOSEDEVICENVPROC disconnect = nullptr;
  PFNWGLDXREGISTEROBJECTNVPROC share = nullptr;
  PFNWGLDXUNREGISTEROBJECTNVPROC unshare = nullptr;
  PFNWGLDXLOCKOBJECTSNVPROC lock = nullptr;
  PFNWGLDXUNLOCKOBJECTSNVPROC unlock = nullptr;

  template <class T>
  static T ext(const char *name) {
    PROC p = wglGetProcAddress(name);
    return (INT_PTR)p >= -1 && (INT_PTR)p <= 3 ? nullptr : (T)(void *)p;
  }
  bool probe() {
    const auto arb = ext<PFNWGLGETEXTENSIONSSTRINGARBPROC>("wglGetExtensionsStringARB");
    const auto other = ext<PFNWGLGETEXTENSIONSSTRINGEXTPROC>("wglGetExtensionsStringEXT");
    const char *names = arb ? arb(dc) : other ? other() : nullptr;
    if (!names || (" " + std::string(names) + " ").find(" WGL_NV_DX_interop2 ") == std::string::npos) return false;
    connect = ext<decltype(connect)>("wglDXOpenDeviceNV");
    disconnect = ext<decltype(disconnect)>("wglDXCloseDeviceNV");
    share = ext<decltype(share)>("wglDXRegisterObjectNV");
    unshare = ext<decltype(unshare)>("wglDXUnregisterObjectNV");
    lock = ext<decltype(lock)>("wglDXLockObjectsNV");
    unlock = ext<decltype(unlock)>("wglDXUnlockObjectsNV");
    return connect && disconnect && share && unshare && lock && unlock;
  }
  bool activeHdr() {
    // The monitor that owns most of the window may be on another adapter on a laptop.
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; SUCCEEDED(factory->EnumAdapters1(i, &adapter)); i++) {
      ComPtr<IDXGIOutput> out;
      for (UINT j = 0; SUCCEEDED(adapter->EnumOutputs(j, &out)); j++) {
        ComPtr<IDXGIOutput6> output;
        DXGI_OUTPUT_DESC1 d{};
        if (SUCCEEDED(out.As(&output)) && SUCCEEDED(output->GetDesc1(&d)) && d.AttachedToDesktop && d.Monitor == monitor) {
          if (d.ColorSpace != DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) return false;
          peak = d.MaxLuminance;
          return true;
        }
      }
    }
    return false;
  }
  static LRESULT CALLBACK surfaceProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;  // leave the mouse to the game
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(w, m, a, b);
  }
  bool create(int w, int h) {
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; SUCCEEDED(factory->EnumAdapters1(i, &adapter)); i++) {
      DXGI_ADAPTER_DESC1 d{};
      if (FAILED(adapter->GetDesc1(&d)) || (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
      if (SUCCEEDED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context)) &&
          (bridge = connect(device.Get()))) break;
    }
    if (!bridge) return false;
    static const ATOM cls = [] {
      WNDCLASSW c{};
      c.hInstance = GetModuleHandleW(nullptr);
      c.lpfnWndProc = surfaceProc;
      c.lpszClassName = L"Gridlock02HDR";
      return RegisterClassW(&c);
    }();
    if (!cls) return false;
    child = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_NOPARENTNOTIFY, MAKEINTATOM(cls), L"", WS_CHILD | WS_DISABLED, 0, 0, w, h, win, nullptr,
                            GetModuleHandleW(nullptr), nullptr);
    if (!child) return false;
    DXGI_SWAP_CHAIN_DESC1 d{};
    d.Width = w;
    d.Height = h;
    d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 2;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    ComPtr<IDXGISwapChain1> sc;
    if (FAILED(factory->CreateSwapChainForHwnd(device.Get(), child, &d, nullptr, nullptr, &sc)) || FAILED(sc.As(&chain))) return false;
    factory->MakeWindowAssociation(win, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
    return true;
  }
  bool releaseFrame() {
    if (!locked) return true;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!unlock(bridge, 1, &object)) return false;
    locked = false;
    return true;
  }
  bool dropBuffers() {
    if (fb) glDeleteFramebuffers(1, &fb);
    if (object && !unshare(bridge, object)) {
      disconnect(bridge);
      bridge = nullptr;
    }
    if (rb) glDeleteRenderbuffers(1, &rb);
    fb = rb = 0;
    object = nullptr;
    surface.Reset();
    back.Reset();
    width = height = 0;
    return bridge != nullptr;
  }
  void close() {
    if (child) ShowWindow(child, SW_HIDE);
    if (!releaseFrame()) {
      glFinish();  // only on a failed hand-off
      releaseFrame();
    }
    dropBuffers();
    locked = false;
    if (bridge) disconnect(bridge);
    bridge = nullptr;
    chain.Reset();
    if (context) context->Flush();
    context.Reset();
    device.Reset();
    if (child) DestroyWindow(child);
    child = nullptr;
    peak = 0;
  }
  bool buffers(int w, int h) {
    if (width) {
      if (!dropBuffers() || !SetWindowPos(child, nullptr, 0, 0, w, h, SWP_NOZORDER | SWP_NOACTIVATE) ||
          FAILED(chain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0))) return false;
    }
    constexpr auto space = DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709;  // linear scRGB, 1.0 = 80 nits
    UINT support = 0;
    if (FAILED(chain->CheckColorSpaceSupport(space, &support)) || !(support & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) ||
        FAILED(chain->SetColorSpace1(space)) || FAILED(chain->GetBuffer(0, __uuidof(ID3D11Texture2D), &back))) return false;
    // A stable resource for WGL, separate from the flipping back buffers. Only a GPU copy at presentation.
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w;
    d.Height = h;
    d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(device->CreateTexture2D(&d, nullptr, &surface))) return false;
    glGenRenderbuffers(1, &rb);
    glGenFramebuffers(1, &fb);
    if (!rb || !fb || !(object = share(bridge, surface.Get(), rb, GL_RENDERBUFFER, WGL_ACCESS_WRITE_DISCARD_NV))) return false;
    if (!(locked = !!lock(bridge, 1, &object))) return false;
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
    const bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    width = w;
    height = h;
    return releaseFrame() && ok;
  }
  bool fail(const char *what) {
    fprintf(stderr, "HDR unavailable (%s). Using SDR.\n", what);
    close();
    return false;
  }
};
static HdrScreen hdrScreen;
float hdrPeakNits() {
  const float n = hdrScreen.peak;
  return hdrScreen.fb && n > 0 && n <= 10000 ? n : 0;
}
bool hdrOpen(int w, int h) {
  auto &s = hdrScreen;
  if (!win || w <= 0 || h <= 0 || IsIconic(win) || !rc || wglGetCurrentContext() != rc) return false;
  if (!s.probed) {
    s.probed = true;
    s.capable = s.probe();
    if (!s.capable) return s.fail("WGL_NV_DX_interop2");
  }
  if (!s.capable) return false;
  if (!s.factory || !s.factory->IsCurrent()) {
    s.close();
    s.monitor = nullptr;
    if (FAILED(CreateDXGIFactory2(0, __uuidof(IDXGIFactory2), &s.factory))) {
      s.capable = false;
      return s.fail("DXGI factory");
    }
  }
  const HMONITOR target = MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST);
  if (s.monitor != target) {
    s.close();
    s.monitor = target;
    if (!s.activeHdr()) return s.fail("Windows HDR off on this display");
    if (!s.create(w, h)) return s.fail("D3D11 or flip chain");
  }
  if (!s.chain) return false;  // cache an unsupported display until the window moves or the display settings change
  if (s.width == w && s.height == h) return true;
  const bool first = !s.width;
  if (s.locked || !s.buffers(w, h)) return s.fail("FP16 scRGB target");
  if (first) fprintf(stderr, "Windows HDR active, scRGB %d x %d, display peak %.0f nits (0 = unknown).\n", w, h, hdrPeakNits());
  return true;
}
GLuint hdrBegin(int w, int h) {
  auto &s = hdrScreen;
  if (!hdrOpen(w, h)) return 0;
  if (!s.locked && !(s.locked = !!s.lock(s.bridge, 1, &s.object))) {
    s.fail("WGL lock");
    return 0;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, s.fb);
  return s.fb;
}
bool hdrPresent() {
  auto &s = hdrScreen;
  if (!s.locked) return false;
  if (!s.releaseFrame()) return s.fail("WGL unlock");
  s.context->CopyResource(s.back.Get(), s.surface.Get());
  if (FAILED(s.chain->Present(1, 0))) return s.fail("DXGI present");
  if (!IsWindowVisible(s.child)) ShowWindow(s.child, SW_SHOWNOACTIVATE);
  return true;
}
void hdrClose() {
  hdrScreen.close();
  hdrScreen.factory.Reset();
  hdrScreen.monitor = nullptr;
  hdrScreen.probed = hdrScreen.capable = false;
}
}  // namespace plat

// The Core Graphics and Core Text calls of gridlock.cpp, drawn with GDI+. Every canvas may live on its own thread.
#include <objidl.h>
#include <gdiplus.h>
#include <map>

namespace gp = Gdiplus;

static void gdiplus() {
  static const bool up = [] {
    ULONG_PTR token;
    gp::GdiplusStartupInput in;
    return gp::GdiplusStartup(&token, &in, nullptr) == gp::Ok;
  }();
  if (!up) plat::fail("Could not start GDI+ to draw the city signs.");
}

// ---- typefaces -----------------------------------------------------------------
// The lettering was laid out for the fonts of a Mac. Each gets the nearest one Windows or Office brings, first match wins. cap: height of the capitals of the
// original in ems, which the stand-in is scaled to (0: leave it); wide: extra stretch sideways.
struct Stand {
  const wchar_t *name;
  int weight;
  float wide;
};
struct Match {
  const char *mac;
  float cap;
  std::vector<Stand> by;
};
static const std::vector<Match> &matches() {
  static const std::vector<Match> m = {
      {"HelveticaNeue-CondensedBlack", .714f, {{L"Arial Black", 900, .70f}, {L"Arial Narrow", 700, 1}, {L"Arial", 700, .80f}}},
      {"HelveticaNeue-CondensedBold", .714f, {{L"Arial Narrow", 700, 1}, {L"Arial", 700, .80f}}},
      {"Helvetica-Bold", .72f, {{L"Arial", 700, 1}}},
      {"MarkerFelt-Wide", 0, {{L"Comic Sans MS", 700, .85f}, {L"Segoe Print", 700, .8f}}},
      {"Impact", .79f, {{L"Impact", 400, 1}, {L"Arial Black", 900, .7f}}},
      {"Futura-CondensedExtraBold", .74f, {{L"Tw Cen MT Condensed Extra Bold", 400, 1}, {L"Impact", 400, 1}, {L"Arial Black", 900, .65f}}},
      {"Copperplate-Bold", 0, {{L"Copperplate Gothic Bold", 400, 1}, {L"Georgia", 700, 1}}},
      {"BrushScriptMT", 0, {{L"Brush Script MT", 400, 1}, {L"Segoe Script", 700, .8f}}},
      {"Rockwell-Bold", 0, {{L"Rockwell", 700, 1}, {L"Georgia", 700, 1}}},
      {"Chalkduster", 0, {{L"Segoe Print", 700, .95f}, {L"Comic Sans MS", 700, 1}}},
      {"Menlo-Bold", .729f, {{L"Consolas", 700, .96f}, {L"Courier New", 700, 1}}},
      {"DINCondensed-Bold", .712f, {{L"Bahnschrift Condensed", 700, 1}, {L"Arial Narrow", 700, .9f}, {L"Arial", 700, .72f}}},
  };
  return m;
}

struct Outline {  // of one letter, in ems, y up
  std::vector<gp::PointF> p;
  std::vector<BYTE> t;
  float adv = 0, x = 0, y = 0, w = 0, h = 0;
};
struct WinTypeface {
  static const int EM = 2048, FIRST = 32, LAST = 255;
  Outline g[LAST + 1];
  std::map<int, float> kern;
  float cap = .7f;
  const Outline &of(int c) const { return g[c >= FIRST && c <= LAST ? c : '?']; }

  static void trace(HDC dc, int c, Outline &o) {
    const MAT2 one = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    GLYPHMETRICS gm = {};
    const DWORD n = GetGlyphOutlineW(dc, c, GGO_BEZIER | GGO_UNHINTED, &gm, 0, nullptr, &one);
    if (n == GDI_ERROR) return;
    const float k = 1.f / EM;
    o.adv = gm.gmCellIncX * k;
    if (!n) return;
    std::vector<BYTE> b(n);
    if (GetGlyphOutlineW(dc, c, GGO_BEZIER | GGO_UNHINTED, &gm, n, b.data(), &one) == GDI_ERROR) return;
    o.x = gm.gmptGlyphOrigin.x * k;
    o.w = gm.gmBlackBoxX * k;
    o.h = gm.gmBlackBoxY * k;
    o.y = gm.gmptGlyphOrigin.y * k - o.h;
    auto at = [&](const POINTFX &q) { return gp::PointF((q.x.value + q.x.fract / 65536.f) * k, (q.y.value + q.y.fract / 65536.f) * k); };
    for (DWORD i = 0; i + sizeof(TTPOLYGONHEADER) <= n;) {
      const TTPOLYGONHEADER *ring = (const TTPOLYGONHEADER *)&b[i];
      o.p.push_back(at(ring->pfxStart));
      o.t.push_back(gp::PathPointTypeStart);
      for (DWORD j = i + sizeof *ring; j < i + ring->cb;) {
        const TTPOLYCURVE *q = (const TTPOLYCURVE *)&b[j];
        for (int m = 0; m < q->cpfx; m++) {
          o.p.push_back(at(q->apfx[m]));
          o.t.push_back(q->wType == TT_PRIM_LINE ? gp::PathPointTypeLine : gp::PathPointTypeBezier);
        }
        j += offsetof(TTPOLYCURVE, apfx) + q->cpfx * sizeof(POINTFX);
      }
      o.t.back() |= gp::PathPointTypeCloseSubpath;
      i += ring->cb;
    }
  }
  bool load(const Stand &s, float want, bool exact = true) {
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT f = CreateFontW(-EM, 0, 0, 0, s.weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, 0, s.name);
    HGDIOBJ old = SelectObject(dc, f);
    wchar_t got[LF_FACESIZE] = {};
    GetTextFaceW(dc, LF_FACESIZE, got);
    const bool ok = dc && f && old && got[0] && (!exact || !_wcsicmp(got, s.name));
    if (ok) {
      for (int c = FIRST; c <= LAST; c++) trace(dc, c, g[c]);
      cap = g['H'].y + g['H'].h;
      const float ky = want > 0 && cap > .1f ? want / cap : 1, kx = ky * s.wide;
      cap *= ky;
      for (Outline &o : g) {
        for (auto &p : o.p) p.X *= kx, p.Y *= ky;
        o.adv *= kx, o.x *= kx, o.w *= kx, o.y *= ky, o.h *= ky;
      }
      if (const DWORD n = GetKerningPairsW(dc, 0, nullptr)) {
        std::vector<KERNINGPAIR> k(n);
        GetKerningPairsW(dc, n, k.data());
        for (auto &q : k)
          if (q.wFirst <= LAST && q.wSecond <= LAST) kern[q.wFirst << 8 | q.wSecond] = q.iKernAmount * kx / EM;
      }
    }
    SelectObject(dc, old);
    DeleteObject(f);
    DeleteDC(dc);
    return ok && cap > .1f && g['G'].adv > 0 && !g['G'].p.empty();
  }
};
static const WinTypeface *faceOf(const std::string &mac) {
  static std::mutex m;
  static std::map<std::string, std::unique_ptr<WinTypeface>> all;
  std::lock_guard<std::mutex> l(m);
  auto &f = all[mac];
  if (f) return f.get();
  float cap = 0, width = 1;
  for (const auto &q : matches())
    if (mac == q.mac) {
      cap = q.cap;
      for (const auto &s : q.by) {
        width = s.wide;
        f.reset(new WinTypeface);
        if (f->load(s, cap)) return f.get();
      }
    }
  // Wine and stripped-down installations may have no Microsoft typefaces.
  // Allow the system's substitute only if it can supply real glyph outlines.
  f.reset(new WinTypeface);
  const wchar_t *fallback = mac == "Menlo-Bold" ? L"Liberation Mono" : L"Liberation Sans";
  if (!f->load({fallback, 700, width}, cap, false)) plat::fail("No usable TrueType font. Please install Arial or Liberation Sans.");
  return f.get();
}

// ---- the small objects around text -----------------------------------------------
struct CFText : CFObject {
  std::string s;
};
struct CTFace : CFObject {
  const WinTypeface *f;
  double size;
};
struct CFDict : CFObject {
  const CTFace *font = nullptr;
};
struct CFRun : CFObject {
  std::string s;
  const WinTypeface *f;
  double size;
};
struct CTRun : CFRun {
  std::vector<double> x;  // where each letter stands
  double w = 0;
};
static const char tokens[3] = {};
const void *const kCTFontAttributeName = tokens, *const kCTForegroundColorFromContextAttributeName = tokens + 1, *const kCFBooleanTrue = tokens + 2;
const int kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;

void CFRelease(const void *o) { delete (const CFObject *)o; }
CFStringRef CFStringCreateWithCString(const void *, const char *s, int) {
  CFText *t = new CFText;
  t->s = s;
  return t;
}
CFDictionaryRef CFDictionaryCreate(const void *, const void **k, const void **v, long n, const int *, const int *) {
  CFDict *d = new CFDict;
  for (long i = 0; i < n; i++)
    if (k[i] == kCTFontAttributeName) d->font = (const CTFace *)v[i];
  return d;
}
CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef s, CFDictionaryRef d) {
  CFRun *r = new CFRun;
  r->s = s->s;
  r->f = d->font->f;
  r->size = d->font->size;
  return r;
}
CTFontRef CTFontCreateWithName(CFStringRef name, CGFloat size, const void *) {
  CTFace *f = new CTFace;
  f->f = faceOf(name->s);
  f->size = size;
  return f;
}
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  CTRun *r = new CTRun;
  (CFRun &)*r = *a;
  for (size_t i = 0; i < r->s.size(); i++) {
    const int c = (uint8_t)r->s[i];
    if (i) {
      auto k = r->f->kern.find((uint8_t)r->s[i - 1] << 8 | c);
      if (k != r->f->kern.end()) r->w += k->second * r->size;
    }
    r->x.push_back(r->w);
    r->w += r->f->of(c).adv * r->size;
  }
  return r;
}
double CTLineGetTypographicBounds(CTLineRef l, CGFloat *, CGFloat *, CGFloat *) { return l->w; }
CGFloat CTFontGetCapHeight(CTFontRef f) { return f->f->cap * f->size; }
bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *u, CGGlyph *g, long n) {
  std::copy(u, u + n, g);
  return true;
}
CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *g, CGRect *r, long n) {
  for (long i = 0; i < n; i++) {
    const Outline &o = f->f->of(g[i]);
    r[i] = CGRectMake(o.x * f->size, o.y * f->size, o.w * f->size, o.h * f->size);
  }
  return n ? r[0] : CGRect{};
}
double CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *g, CGSize *s, long n) {
  double w = 0;
  for (long i = 0; i < n; i++) {
    s[i] = {f->f->of(g[i]).adv * f->size, 0};
    w += s[i].width;
  }
  return w;
}

// ---- the canvas --------------------------------------------------------------------
struct CGCanvas {
  struct Look {
    gp::Color fill{255, 0, 0, 0}, stroke{255, 0, 0, 0};
    float width = 1;
    gp::LineCap cap = gp::LineCapFlat;
    gp::LineJoin join = gp::LineJoinMiter;
    bool wipe = false;
    gp::GraphicsState gs = 0;
  } now;
  std::vector<Look> stack;
  int w, h;
  uint8_t *grey;  // where a grey picture goes in the end
  size_t stride;
  std::vector<uint32_t> own;
  std::unique_ptr<gp::Bitmap> bmp;
  std::unique_ptr<gp::Graphics> g;
  gp::GraphicsPath path{gp::FillModeWinding};
  gp::PointF at;
  double tx = 0, ty = 0;
  CGTextDrawingMode mode = kCGTextFill;

  void fill(const gp::GraphicsPath &p) {
    gp::SolidBrush b(now.wipe ? gp::Color(0, 0, 0, 0) : now.fill);
    g->FillPath(&b, &p);
  }
  void stroke(const gp::GraphicsPath &p) {
    gp::Pen pen(now.wipe ? gp::Color(0, 0, 0, 0) : now.stroke, now.width);
    pen.SetStartCap(now.cap);
    pen.SetEndCap(now.cap);
    pen.SetLineJoin(now.join);
    pen.SetMiterLimit(10);
    g->DrawPath(&pen, &p);
  }
  void done() {
    path.Reset();
    path.SetFillMode(gp::FillModeWinding);
  }
  void letters(const gp::GraphicsPath &p) {
    if (mode != kCGTextStroke) fill(p);
    if (mode != kCGTextFill) stroke(p);
  }
  static void letter(gp::GraphicsPath &to, const Outline &o, double size, double x, double y) {
    if (o.p.empty()) return;
    std::vector<gp::PointF> q(o.p.size());
    for (size_t i = 0; i < q.size(); i++) q[i] = {(float)(x + o.p[i].X * size), (float)(y + o.p[i].Y * size)};
    const gp::GraphicsPath one(q.data(), o.t.data(), (INT)q.size(), gp::FillModeWinding);
    to.AddPath(&one, FALSE);
  }
};
static gp::Color colour(double r, double g, double b, double a) {
  auto k = [](double v) { return (BYTE)(std::min(1., std::max(0., v)) * 255 + .5); };
  return {k(a), k(r), k(g), k(b)};
}
static gp::RectF rect(CGRect r) {
  return {(float)std::min(r.origin.x, r.origin.x + r.size.width), (float)std::min(r.origin.y, r.origin.y + r.size.height), (float)fabs(r.size.width),
          (float)fabs(r.size.height)};
}

static const char spaces[2] = {};
CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { return spaces; }
CGColorSpaceRef CGColorSpaceCreateDeviceGray() { return spaces + 1; }
void CGColorSpaceRelease(CGColorSpaceRef) {}
CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t, size_t stride, CGColorSpaceRef cs, uint32_t) {
  gdiplus();
  CGCanvas *c = new CGCanvas;
  c->w = (int)w;
  c->h = (int)h;
  c->stride = stride;
  c->grey = cs == spaces + 1 ? (uint8_t *)px : nullptr;
  if (c->grey) {
    c->own.resize(w * h);
    for (size_t y = 0; y < h; y++)
      for (size_t x = 0; x < w; x++) c->own[y * w + x] = 0xff000000u | c->grey[y * stride + x] * 0x010101u;
    px = c->own.data();
    stride = w * 4;
  }
  c->bmp.reset(new gp::Bitmap((INT)w, (INT)h, (INT)stride, PixelFormat32bppPARGB, (BYTE *)px));
  c->g.reset(new gp::Graphics(c->bmp.get()));
  c->g->SetSmoothingMode(gp::SmoothingModeAntiAlias);
  c->g->SetPixelOffsetMode(gp::PixelOffsetModeHalf);
  const gp::Matrix up(1, 0, 0, -1, 0, (float)h);
  c->g->SetTransform(&up);
  return c;
}
void CGContextRelease(CGContextRef c) {
  if (!c) return;
  c->g->Flush(gp::FlushIntentionSync);
  c->g.reset();
  c->bmp.reset();
  if (c->grey)
    for (int y = 0; y < c->h; y++)
      for (int x = 0; x < c->w; x++) c->grey[y * c->stride + x] = (uint8_t)(c->own[(size_t)y * c->w + x] >> 8);
  delete c;
}
void CGContextSaveGState(CGContextRef c) {
  c->now.gs = c->g->Save();
  c->stack.push_back(c->now);
}
void CGContextRestoreGState(CGContextRef c) {
  if (c->stack.empty()) return;
  c->now = c->stack.back();
  c->stack.pop_back();
  c->g->Restore(c->now.gs);
}
void CGContextTranslateCTM(CGContextRef c, CGFloat x, CGFloat y) { c->g->TranslateTransform((float)x, (float)y); }
void CGContextScaleCTM(CGContextRef c, CGFloat x, CGFloat y) { c->g->ScaleTransform((float)x, (float)y); }
void CGContextRotateCTM(CGContextRef c, CGFloat a) { c->g->RotateTransform((float)(a * 180 / 3.14159265358979323846)); }
void CGContextClipToRect(CGContextRef c, CGRect r) { c->g->SetClip(rect(r), gp::CombineModeIntersect); }
void CGContextSetRGBFillColor(CGContextRef c, CGFloat r, CGFloat g, CGFloat b, CGFloat a) { c->now.fill = colour(r, g, b, a); }
void CGContextSetRGBStrokeColor(CGContextRef c, CGFloat r, CGFloat g, CGFloat b, CGFloat a) { c->now.stroke = colour(r, g, b, a); }
void CGContextSetGrayFillColor(CGContextRef c, CGFloat v, CGFloat a) { c->now.fill = colour(v, v, v, a); }
void CGContextSetLineWidth(CGContextRef c, CGFloat w) { c->now.width = (float)w; }
void CGContextSetLineCap(CGContextRef c, CGLineCap k) { c->now.cap = k == kCGLineCapRound ? gp::LineCapRound : gp::LineCapFlat; }
void CGContextSetLineJoin(CGContextRef c, CGLineJoin k) { c->now.join = k == kCGLineJoinRound ? gp::LineJoinRound : gp::LineJoinMiter; }
void CGContextSetBlendMode(CGContextRef c, CGBlendMode m) {
  c->now.wipe = m == kCGBlendModeClear;
  c->g->SetCompositingMode(c->now.wipe ? gp::CompositingModeSourceCopy : gp::CompositingModeSourceOver);
}
void CGContextFillRect(CGContextRef c, CGRect r) {
  gp::GraphicsPath p;
  p.AddRectangle(rect(r));
  c->fill(p);
}
void CGContextClearRect(CGContextRef c, CGRect r) {
  const bool was = c->now.wipe;
  CGContextSetBlendMode(c, kCGBlendModeClear);
  CGContextFillRect(c, r);
  CGContextSetBlendMode(c, was ? kCGBlendModeClear : kCGBlendModeNormal);
}
void CGContextStrokeRect(CGContextRef c, CGRect r) {
  gp::GraphicsPath p;
  p.AddRectangle(rect(r));
  c->stroke(p);
}
void CGContextFillEllipseInRect(CGContextRef c, CGRect r) {
  gp::GraphicsPath p;
  p.AddEllipse(rect(r));
  c->fill(p);
}
void CGContextStrokeEllipseInRect(CGContextRef c, CGRect r) {
  gp::GraphicsPath p;
  p.AddEllipse(rect(r));
  c->stroke(p);
}
void CGContextMoveToPoint(CGContextRef c, CGFloat x, CGFloat y) {
  c->path.StartFigure();
  c->at = {(float)x, (float)y};
}
void CGContextAddLineToPoint(CGContextRef c, CGFloat x, CGFloat y) {
  const gp::PointF b((float)x, (float)y);
  c->path.AddLine(c->at, b);
  c->at = b;
}
void CGContextAddQuadCurveToPoint(CGContextRef c, CGFloat cx, CGFloat cy, CGFloat x, CGFloat y) {
  const gp::PointF a = c->at, q((float)cx, (float)cy), b((float)x, (float)y);
  c->path.AddBezier(a, gp::PointF(a.X + (q.X - a.X) * 2 / 3, a.Y + (q.Y - a.Y) * 2 / 3), gp::PointF(b.X + (q.X - b.X) * 2 / 3, b.Y + (q.Y - b.Y) * 2 / 3), b);
  c->at = b;
}
void CGContextClosePath(CGContextRef c) { c->path.CloseFigure(); }
void CGContextFillPath(CGContextRef c) {
  c->fill(c->path);
  c->done();
}
void CGContextStrokePath(CGContextRef c) {
  c->stroke(c->path);
  c->done();
}
void CGContextSetTextMatrix(CGContextRef, CGAffineTransform) {}  // only ever the identity
void CGContextSetTextPosition(CGContextRef c, CGFloat x, CGFloat y) {
  c->tx = x;
  c->ty = y;
}
void CGContextSetTextDrawingMode(CGContextRef c, CGTextDrawingMode m) { c->mode = m; }
void CTLineDraw(CTLineRef l, CGContextRef c) {
  gp::GraphicsPath p(gp::FillModeWinding);
  for (size_t i = 0; i < l->s.size(); i++) CGCanvas::letter(p, l->f->of((uint8_t)l->s[i]), l->size, c->tx + l->x[i], c->ty);
  c->letters(p);
}
void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *g, const CGPoint *at, size_t n, CGContextRef c) {
  gp::GraphicsPath p(gp::FillModeWinding);
  for (size_t i = 0; i < n; i++) CGCanvas::letter(p, f->f->of(g[i]), f->size, at[i].x, at[i].y);
  c->letters(p);
}
#endif
