namespace ARC {


#ifdef __linux__
// ---- The parts of Core Graphics and Core Text used to paint signs and lettering, on Cairo ----
struct CGPoint { double x = 0, y = 0; };
struct CGSize { double width = 0, height = 0; };
struct CGRect { CGPoint origin; CGSize size; };
struct CGAffineTransform { double a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0; };
static constexpr CGAffineTransform CGAffineTransformIdentity = {1, 0, 0, 1, 0, 0};
static inline CGRect CGRectMake(double x, double y, double w, double h) { return {{x, y}, {w, h}}; }
static inline CGPoint CGPointMake(double x, double y) { return {x, y}; }
static inline CGSize CGSizeMake(double w, double h) { return {w, h}; }

typedef uint16_t UniChar;
typedef uint16_t CGGlyph;
typedef const void *CFTypeRef;

enum { kCFStringEncodingUTF8 = 0x08000100 };
enum { kCGImageAlphaNone = 0, kCGImageAlphaPremultipliedLast = 1 };
enum { kCGLineCapButt = 0, kCGLineCapRound = 1, kCGLineCapSquare = 2 };
enum { kCGLineJoinMiter = 0, kCGLineJoinRound = 1, kCGLineJoinBevel = 2 };
enum { kCGBlendModeNormal = 0, kCGBlendModeClear = 16 };
enum { kCGTextFill = 0, kCGTextStroke = 1, kCGTextFillStroke = 2 };
enum { kCTFontOrientationHorizontal = 1 };

static int kCFTypeDictionaryKeyCallBacks = 0;
static int kCFTypeDictionaryValueCallBacks = 0;
static int kCTFontAttributeName_val = 1;
static int kCTForegroundColorFromContextAttributeName_val = 2;
static int kCFBooleanTrue_val = 1;
static const void *kCTFontAttributeName = &kCTFontAttributeName_val;
static const void *kCTForegroundColorFromContextAttributeName = &kCTForegroundColorFromContextAttributeName_val;
static const void *kCFBooleanTrue = &kCFBooleanTrue_val;

struct CFBase {
  int kind = 0;
  virtual ~CFBase() = default;
};
struct CFStringObj : CFBase { std::string s; CFStringObj(const char *t) : s(t ? t : "") { kind = 1; } };
struct CTFontObj : CFBase { std::string name; double size = 12; CTFontObj(const char *n, double sz) : name(n ? n : ""), size(sz) { kind = 2; } };
struct CFDictObj : CFBase { const CTFontObj *font = nullptr; CFDictObj(const CTFontObj *f) : font(f) { kind = 3; } };
struct CFAttributedStringObj : CFBase { std::string s; const CTFontObj *font = nullptr; CFAttributedStringObj(std::string t, const CTFontObj *f) : s(std::move(t)), font(f) { kind = 4; } };
struct CTLineObj : CFBase { std::string s; std::string font; double size = 12; CTLineObj(std::string t, std::string fn, double sz) : s(std::move(t)), font(std::move(fn)), size(sz) { kind = 5; } };
struct CGColorSpaceObj : CFBase { bool gray = false; CGColorSpaceObj(bool g) : gray(g) { kind = 6; } };

typedef CFStringObj *CFStringRef;
typedef CTFontObj *CTFontRef;
typedef CFDictObj *CFDictionaryRef;
typedef CFAttributedStringObj *CFAttributedStringRef;
typedef CTLineObj *CTLineRef;
typedef CGColorSpaceObj *CGColorSpaceRef;

static inline void CFRelease(const void *p) { delete (const CFBase *)p; }

namespace lettering {
// The HUD bakes glyphs on several workers. Each has a private measuring context.
// Sharing a context would race the selected font and size between two calls.
static cairo_t *measure() {
  struct Scratch {
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_A8, 16, 16);
    cairo_t *cr = cairo_create(surface);
    ~Scratch() {
      cairo_destroy(cr);
      cairo_surface_destroy(surface);
    }
  };
  thread_local Scratch local;
  return local.cr;
}
struct FontSpec { const char *family; cairo_font_slant_t slant; cairo_font_weight_t weight; };
static inline FontSpec mapFont(const std::string &name) {
  if (name.find("CondensedBlack") != std::string::npos || name.find("CondensedBold") != std::string::npos ||
      name.find("DINCondensed") != std::string::npos || name.find("Impact") != std::string::npos)
    return {"Nimbus Sans Narrow", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("Futura") != std::string::npos)
    return {"DejaVu Sans Condensed", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("MarkerFelt") != std::string::npos || name.find("Chalkduster") != std::string::npos)
    return {"DejaVu Sans", CAIRO_FONT_SLANT_OBLIQUE, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("BrushScript") != std::string::npos)
    return {"DejaVu Serif", CAIRO_FONT_SLANT_ITALIC, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("Copperplate") != std::string::npos)
    return {"DejaVu Serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("Rockwell") != std::string::npos)
    return {"DejaVu Serif Condensed", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
  if (name.find("Menlo") != std::string::npos)
    return {"DejaVu Sans Mono", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
  return {"Liberation Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD};
}
}  // namespace lettering

struct PaintState {
  double fillRGBA[4] = {0, 0, 0, 1};
  double strokeRGBA[4] = {0, 0, 0, 1};
  int textMode = kCGTextFill;
  double textX = 0, textY = 0;
  double curX = 0, curY = 0;
};
struct CGContextObj : PaintState {
  cairo_surface_t *surf = nullptr;
  cairo_t *cr = nullptr;
  uint8_t *userBuf = nullptr;
  int w = 0, h = 0, userStride = 0;
  bool gray = false, copyBack = false;
  std::vector<PaintState> stack;
};
typedef CGContextObj *CGContextRef;

static inline CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { return new CGColorSpaceObj(false); }
static inline CGColorSpaceRef CGColorSpaceCreateDeviceGray() { return new CGColorSpaceObj(true); }
static inline void CGColorSpaceRelease(CGColorSpaceRef cs) { delete cs; }

static inline CGContextRef CGBitmapContextCreate(void *data, size_t width, size_t height, size_t, size_t bytesPerRow, CGColorSpaceRef cs, uint32_t) {
  CGContextObj *ctx = new CGContextObj();
  ctx->w = (int)width;
  ctx->h = (int)height;
  ctx->gray = cs && cs->gray;
  ctx->userBuf = (uint8_t *)data;
  ctx->userStride = (int)bytesPerRow;
  cairo_format_t fmt = ctx->gray ? CAIRO_FORMAT_RGB24 : CAIRO_FORMAT_ARGB32;
  int stride = cairo_format_stride_for_width(fmt, ctx->w);
  if (data && !ctx->gray && stride == ctx->userStride) {
    ctx->surf = cairo_image_surface_create_for_data((unsigned char *)data, fmt, ctx->w, ctx->h, stride);
    ctx->copyBack = false;
  } else {
    ctx->surf = cairo_image_surface_create(fmt, ctx->w, ctx->h);
    ctx->copyBack = (data != nullptr);
  }
  ctx->cr = cairo_create(ctx->surf);
  if (cairo_status(ctx->cr) != CAIRO_STATUS_SUCCESS) {
    fprintf(stderr, "Could not create %d x %d sign canvas: %s\n", ctx->w, ctx->h, cairo_status_to_string(cairo_status(ctx->cr)));
    exit(1);
  }
  // Match CoreGraphics bottom-left (Y-up) coordinate space
  cairo_translate(ctx->cr, 0, ctx->h);
  cairo_scale(ctx->cr, 1, -1);
  return ctx;
}
static inline void CGContextRelease(CGContextRef g) {
  if (!g) return;
  cairo_surface_flush(g->surf);
  if (g->copyBack && g->userBuf) {
    const unsigned char *src = cairo_image_surface_get_data(g->surf);
    int ss = cairo_image_surface_get_stride(g->surf);
    if (g->gray) {
      for (int y = 0; y < g->h; y++) {
        const unsigned char *srow = src + (size_t)y * ss;
        unsigned char *drow = g->userBuf + (size_t)y * g->userStride;
        for (int x = 0; x < g->w; x++) drow[x] = (uint8_t)((const uint32_t *)srow)[x];
      }
    } else {
      int rowBytes = std::min(ss, g->userStride);
      for (int y = 0; y < g->h; y++) memcpy(g->userBuf + (size_t)y * g->userStride, src + (size_t)y * ss, rowBytes);
    }
  }
  cairo_destroy(g->cr);
  cairo_surface_destroy(g->surf);
  delete g;
}

static inline void CGContextSaveGState(CGContextRef g) {
  g->stack.push_back(*g);
  cairo_save(g->cr);
}
static inline void CGContextRestoreGState(CGContextRef g) {
  if (g->stack.empty()) return;
  static_cast<PaintState &>(*g) = g->stack.back();
  g->stack.pop_back();
  cairo_restore(g->cr);
}
static inline void CGContextTranslateCTM(CGContextRef g, double tx, double ty) { cairo_translate(g->cr, tx, ty); }
static inline void CGContextScaleCTM(CGContextRef g, double sx, double sy) { cairo_scale(g->cr, sx, sy); }
static inline void CGContextRotateCTM(CGContextRef g, double angle) { cairo_rotate(g->cr, angle); }
static inline void CGContextClipToRect(CGContextRef g, CGRect r) {
  cairo_new_path(g->cr);
  cairo_rectangle(g->cr, r.origin.x, r.origin.y, r.size.width, r.size.height);
  cairo_clip(g->cr);
}
static inline void CGContextSetRGBFillColor(CGContextRef g, double r, double gr, double b, double a) {
  g->fillRGBA[0] = r; g->fillRGBA[1] = gr; g->fillRGBA[2] = b; g->fillRGBA[3] = a;
}
static inline void CGContextSetRGBStrokeColor(CGContextRef g, double r, double gr, double b, double a) {
  g->strokeRGBA[0] = r; g->strokeRGBA[1] = gr; g->strokeRGBA[2] = b; g->strokeRGBA[3] = a;
}
static inline void CGContextSetGrayFillColor(CGContextRef g, double gray, double a) {
  g->fillRGBA[0] = g->fillRGBA[1] = g->fillRGBA[2] = gray;
  g->fillRGBA[3] = a;
}
static inline void CGContextSetLineWidth(CGContextRef g, double lw) { cairo_set_line_width(g->cr, lw); }
static inline void CGContextSetLineCap(CGContextRef g, int cap) { cairo_set_line_cap(g->cr, (cairo_line_cap_t)cap); }
static inline void CGContextSetLineJoin(CGContextRef g, int j) { cairo_set_line_join(g->cr, (cairo_line_join_t)j); }
static inline void CGContextSetBlendMode(CGContextRef g, int mode) {
  cairo_set_operator(g->cr, mode == kCGBlendModeClear ? CAIRO_OPERATOR_CLEAR : CAIRO_OPERATOR_OVER);
}
static inline void CGContextApplyFill_(CGContextRef g) {
  cairo_set_source_rgba(g->cr, g->fillRGBA[0], g->fillRGBA[1], g->fillRGBA[2], g->fillRGBA[3]);
}
static inline void CGContextApplyStroke_(CGContextRef g) {
  cairo_set_source_rgba(g->cr, g->strokeRGBA[0], g->strokeRGBA[1], g->strokeRGBA[2], g->strokeRGBA[3]);
}
static inline void CGContextFillRect(CGContextRef g, CGRect r) {
  CGContextApplyFill_(g);
  cairo_new_path(g->cr);
  cairo_rectangle(g->cr, r.origin.x, r.origin.y, r.size.width, r.size.height);
  cairo_fill(g->cr);
}
static inline void CGContextStrokeRect(CGContextRef g, CGRect r) {
  CGContextApplyStroke_(g);
  cairo_new_path(g->cr);
  cairo_rectangle(g->cr, r.origin.x, r.origin.y, r.size.width, r.size.height);
  cairo_stroke(g->cr);
}
static inline void CGContextClearRect(CGContextRef g, CGRect r) {
  cairo_save(g->cr);
  cairo_set_operator(g->cr, CAIRO_OPERATOR_CLEAR);
  cairo_new_path(g->cr);
  cairo_rectangle(g->cr, r.origin.x, r.origin.y, r.size.width, r.size.height);
  cairo_fill(g->cr);
  cairo_restore(g->cr);
}
static inline void CGContextFillEllipseInRect(CGContextRef g, CGRect r) {
  double rx = r.size.width * 0.5, ry = r.size.height * 0.5;
  if (rx <= 0 || ry <= 0) return;
  CGContextApplyFill_(g);
  cairo_save(g->cr);
  cairo_new_path(g->cr);
  cairo_translate(g->cr, r.origin.x + rx, r.origin.y + ry);
  cairo_scale(g->cr, rx, ry);
  cairo_arc(g->cr, 0, 0, 1, 0, 6.283185307179586);
  cairo_restore(g->cr);
  cairo_fill(g->cr);
}
static inline void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) {
  double rx = r.size.width * 0.5, ry = r.size.height * 0.5;
  if (rx <= 0 || ry <= 0) return;
  CGContextApplyStroke_(g);
  cairo_save(g->cr);
  cairo_new_path(g->cr);
  cairo_translate(g->cr, r.origin.x + rx, r.origin.y + ry);
  cairo_scale(g->cr, rx, ry);
  cairo_arc(g->cr, 0, 0, 1, 0, 6.283185307179586);
  cairo_restore(g->cr);
  cairo_stroke(g->cr);
}
static inline void CGContextMoveToPoint(CGContextRef g, double x, double y) {
  cairo_move_to(g->cr, x, y);
  g->curX = x; g->curY = y;
}
static inline void CGContextAddLineToPoint(CGContextRef g, double x, double y) {
  cairo_line_to(g->cr, x, y);
  g->curX = x; g->curY = y;
}
static inline void CGContextAddQuadCurveToPoint(CGContextRef g, double cx, double cy, double x, double y) {
  double c1x = g->curX + (2.0 / 3.0) * (cx - g->curX);
  double c1y = g->curY + (2.0 / 3.0) * (cy - g->curY);
  double c2x = x + (2.0 / 3.0) * (cx - x);
  double c2y = y + (2.0 / 3.0) * (cy - y);
  cairo_curve_to(g->cr, c1x, c1y, c2x, c2y, x, y);
  g->curX = x; g->curY = y;
}
static inline void CGContextClosePath(CGContextRef g) { cairo_close_path(g->cr); }
static inline void CGContextFillPath(CGContextRef g) { CGContextApplyFill_(g); cairo_fill(g->cr); }
static inline void CGContextStrokePath(CGContextRef g) { CGContextApplyStroke_(g); cairo_stroke(g->cr); }
static inline void CGContextSetTextMatrix(CGContextRef, CGAffineTransform) {}
static inline void CGContextSetTextDrawingMode(CGContextRef g, int mode) { g->textMode = mode; }
static inline void CGContextSetTextPosition(CGContextRef g, double x, double y) { g->textX = x; g->textY = y; }

static inline CFStringRef CFStringCreateWithCString(void *, const char *s, int) { return new CFStringObj(s); }
static inline CTFontRef CTFontCreateWithName(CFStringRef name, double size, void *) { return new CTFontObj(name ? name->s.c_str() : "", size); }
static inline CFDictionaryRef CFDictionaryCreate(void *, const void **k, const void **v, int n, void *, void *) {
  const CTFontObj *f = nullptr;
  for (int i = 0; i < n; i++)
    if (k[i] == kCTFontAttributeName) f = (const CTFontObj *)v[i];
  return new CFDictObj(f);
}
static inline CFAttributedStringRef CFAttributedStringCreate(void *, CFStringRef str, CFDictionaryRef d) {
  return new CFAttributedStringObj(str ? str->s : "", d ? d->font : nullptr);
}
static inline CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  return new CTLineObj(a ? a->s : "", a && a->font ? a->font->name : "", a && a->font ? a->font->size : 12);
}
static inline double CTFontGetCapHeight(CTFontRef ft) {
  auto fs = lettering::mapFont(ft->name);
  cairo_select_font_face(lettering::measure(), fs.family, fs.slant, fs.weight);
  cairo_set_font_size(lettering::measure(), ft->size);
  cairo_text_extents_t te;
  cairo_text_extents(lettering::measure(), "H", &te);
  return te.height > 0 ? te.height : ft->size * 0.72;
}
static inline double CTLineGetTypographicBounds(CTLineRef ln, double *, double *, double *) {
  auto fs = lettering::mapFont(ln->font);
  cairo_select_font_face(lettering::measure(), fs.family, fs.slant, fs.weight);
  cairo_set_font_size(lettering::measure(), ln->size);
  cairo_text_extents_t te;
  cairo_text_extents(lettering::measure(), ln->s.c_str(), &te);
  return te.x_advance;
}
static inline void CTLineDraw(CTLineRef ln, CGContextRef g) {
  auto fs = lettering::mapFont(ln->font);
  cairo_save(g->cr);
  cairo_translate(g->cr, g->textX, g->textY);
  cairo_scale(g->cr, 1, -1);  // flip back to Y-down so glyphs render upright
  cairo_select_font_face(g->cr, fs.family, fs.slant, fs.weight);
  cairo_set_font_size(g->cr, ln->size);
  cairo_new_path(g->cr);
  cairo_move_to(g->cr, 0, 0);
  if (g->textMode == kCGTextFillStroke) {
    cairo_text_path(g->cr, ln->s.c_str());
    CGContextApplyStroke_(g);
    cairo_stroke_preserve(g->cr);
    CGContextApplyFill_(g);
    cairo_fill(g->cr);
  } else if (g->textMode == kCGTextStroke) {
    cairo_text_path(g->cr, ln->s.c_str());
    CGContextApplyStroke_(g);
    cairo_stroke(g->cr);
  } else {
    CGContextApplyFill_(g);
    cairo_show_text(g->cr, ln->s.c_str());
  }
  cairo_restore(g->cr);
}
static inline bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *u, CGGlyph *gg, int count) {
  for (int i = 0; i < count; i++) gg[i] = u[i];
  return true;
}
static inline void CTFontGetBoundingRectsForGlyphs(CTFontRef ft, int, const CGGlyph *gg, CGRect *b, int count) {
  auto fs = lettering::mapFont(ft->name);
  cairo_select_font_face(lettering::measure(), fs.family, fs.slant, fs.weight);
  cairo_set_font_size(lettering::measure(), ft->size);
  for (int i = 0; i < count; i++) {
    char s[2] = {(char)(gg[i] < 128 ? gg[i] : '?'), 0};
    cairo_text_extents_t te;
    cairo_text_extents(lettering::measure(), s, &te);
    b[i] = {{te.x_bearing, -(te.y_bearing + te.height)}, {te.width, te.height}};
  }
}
static inline void CTFontGetAdvancesForGlyphs(CTFontRef ft, int, const CGGlyph *gg, CGSize *ad, int count) {
  auto fs = lettering::mapFont(ft->name);
  cairo_select_font_face(lettering::measure(), fs.family, fs.slant, fs.weight);
  cairo_set_font_size(lettering::measure(), ft->size);
  for (int i = 0; i < count; i++) {
    char s[2] = {(char)(gg[i] < 128 ? gg[i] : '?'), 0};
    cairo_text_extents_t te;
    cairo_text_extents(lettering::measure(), s, &te);
    ad[i] = {te.x_advance, te.y_advance};
  }
}
static inline void CTFontDrawGlyphs(CTFontRef ft, const CGGlyph *gg, const CGPoint *p, int count, CGContextRef g) {
  auto fs = lettering::mapFont(ft->name);
  for (int i = 0; i < count; i++) {
    char s[2] = {(char)(gg[i] < 128 ? gg[i] : '?'), 0};
    cairo_save(g->cr);
    cairo_translate(g->cr, p[i].x, p[i].y);
    cairo_scale(g->cr, 1, -1);
    cairo_select_font_face(g->cr, fs.family, fs.slant, fs.weight);
    cairo_set_font_size(g->cr, ft->size);
    CGContextApplyFill_(g);
    cairo_move_to(g->cr, 0, 0);
    cairo_show_text(g->cr, s);
    cairo_restore(g->cr);
  }
}
#endif

