namespace IFone {
static std::tm localClock() {
  std::time_t now = std::time(nullptr);
  std::tm q{};
#ifdef _WIN32
  localtime_s(&q, &now);
#else
  localtime_r(&now, &q);
#endif
  return q;
}
struct Gallery {
  // The framebuffer and a Windows bitmap both start with the bottom row. Use a simple,
  // uncompressed 24-bit export so the image opens in the OS without a codec or library.
  struct Picture {
    Shot info;
    bool exported = false, unreadable = false;
    int w = 0, h = 0;
    Str file;
    Vec<uint8_t> rgb;
    void sample() {
      uint64_t r = 0, g = 0, b = 0, column[16] = {}, count[16] = {};
      for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
          const uint8_t *q = rgb.data() + ((size_t)j * w + i) * 3;
          int l = i * 16 / w;
          r += q[0]; g += q[1]; b += q[2];
          column[l] += 54 * q[0] + 183 * q[1] + 19 * q[2];
          count[l]++;
        }
      uint64_t total = (uint64_t)w * h;
      info.tint = (int)((r / total << 16) | (g / total << 8) | b / total);
      for (int j = 0; j < 16; j++) info.loop[j] = count[j] ? column[j] / (65280. * count[j]) : 0.;
      info.ok = true;
    }
    static int stride(int w) { return (w * 3 + 3) & ~3; }
    Str header() const {
      Str data(54, 0);
      auto put = [&](int off, uint32_t v) {
        for (int i = 0; i < 4; i++) data[off + i] = (char)(v >> (8 * i));
      };
      data[0] = 'B'; data[1] = 'M';
      put(2, 54 + h * stride(w)); put(10, 54); put(14, 40);
      put(18, w); put(22, h); put(26, 1 + (24 << 16)); put(34, h * stride(w));
      return data;
    }
    bool write(const Str &dir) const {
      if (dir.empty()) return false;
      Str data = header();
      data.resize(54 + h * stride(w));
      for (int j = 0; j < h; j++) {
        char *d = data.data() + 54 + j * stride(w);
        const uint8_t *s = rgb.data() + (size_t)j * w * 3;
        for (int k = 0; k < w * 3; k += 3) d[k] = (char)s[k + 2], d[k + 1] = (char)s[k + 1], d[k + 2] = (char)s[k];
      }
      return Saves::write(dir, file.c_str(), data);
    }
    static Str read(const Str &path, long limit, bool *missing = nullptr) {
#ifdef _WIN32
      FILE *f = _wfopen(plat::utf16(path.c_str()).c_str(), L"rb");
#else
      FILE *f = fopen(path.c_str(), "rb");
#endif
      if (missing) *missing = !f && errno == ENOENT;
      Str s;
      if (f) {
        long n;
        if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && n <= limit && !fseek(f, 0, SEEK_SET)) {
          s.resize(n);
          if (fread(s.data(), 1, (size_t)n, f) != (size_t)n) s.clear();
        }
        fclose(f);
      }
      return s;
    }
    bool restore(const Str &dir) {
      // Only accept our own bounded format, even after files have been replaced on disk.
      if (file.size() > 64 || file.compare(0, 6, "IFONE-") || file.size() < 12 ||
          file.compare(file.size() - 4, 4, ".bmp") || file.substr(6, file.size()-10).find_first_not_of("0123456789-") != Str::npos) return false;
      bool missing = false;
      Str buf = read(dir + "/" + file, 54 + 2560 * 2560 * 3, &missing);
      unreadable = buf.empty() && !missing;
      if (buf.size() < 54) return false;
      auto get = [&](int off) {
        const auto *p = (const uint8_t *)buf.data() + off;
        return (uint32_t)p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
      };
      if (get(18) < 1 || get(18) > 2560 || get(22) < 1 || get(22) > 2560) return false;
      w = (int)get(18); h = (int)get(22);
      if (buf.size() != 54 + (size_t)stride(w) * h || buf.compare(0, 54, header())) return false;
      rgb.resize((size_t)w * h * 3);
      for (int j = 0; j < h; j++) {
        const uint8_t *src = (const uint8_t *)buf.data() + 54 + j * stride(w);
        uint8_t *d = rgb.data() + (size_t)j * w * 3;
        for (int k = 0; k < w * 3; k += 3) d[k] = src[k + 2], d[k + 1] = src[k + 1], d[k + 2] = src[k];
      }
      sample();
      info.saved = true;
      return true;
    }
  };
  Str root, album, last, error;
  Str names[PHOTOS], caption[PHOTOS], date[PHOTOS];
  GLuint photo[PHOTOS] = {};
  bool keepName[PHOTOS] = {};
  int request = -1;
  bool pending = false;
  Shot result;
  std::future<Picture> writer, loader;
  // An exposure on its way from the graphics. It is read some pictures later, and by the writer, so that the street does not stop for it.
  struct Film {
    Picture p;
    GLuint buffer = 0;
    GLsync done = nullptr;
  } film;
  bool busy() const { return writer.valid() || film.done; }
  std::future<bool> settings;
  bool indexError = false;
  int restoreAt = 0;
  template<class T> static bool ready(const std::future<T> &job) {
    return job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
  }
  void start(OS &os, const Str &dir) {
    if (dir.empty()) { error = "No save folder. Photos last until exit."; return; }
    root = dir;
    error.clear();
    album = root + "/IFONE Photos";
#ifdef _WIN32
    _wmkdir(plat::utf16(root.c_str()).c_str());
    _wmkdir(plat::utf16(album.c_str()).c_str());
    if (_waccess(plat::utf16(album.c_str()).c_str(), 2))
#else
    for (size_t i = 1; i <= album.size(); i++)
      if (i == album.size() || album[i] == '/') mkdir(album.substr(0, i).c_str(), 0755);
    if (::access(album.c_str(), W_OK | X_OK))
#endif
      error = "Photo folder is read-only. Photos last until exit.";
    bool missing = false;
    Str data = Picture::read(root + "/ifone.txt", 1024 * 1024, &missing);
    if (missing) return;
    // Do not replace an unreadable or unsupported phone index with a fresh empty album.
    const size_t end = data.find('\n', 8);
    if (data.compare(0, 15, "IFONE 1\nIFONE1 ") || end == Str::npos || end < 19 ||
        data.compare(end - 4, 4, " END") || data.back() != '\n' ||
        std::count(data.begin(), data.end(), '\n') != 2 + 3 * PHOTOS) {
      root.clear();
      album.clear();
      error = "Existing IFONE index unavailable. Saving disabled this session.";
      return;
    }
    size_t i = 8;
    auto line = [&]() -> Str {
      size_t e = data.find('\n', i);
      if (e == Str::npos) return {};
      Str q = data.substr(i, e - i); i = e + 1; return q;
    };
    Str state = line();
    if (!state.empty()) os.load(state);
    for (int j = 0; j < PHOTOS; j++) {
      names[j] = line(); caption[j] = line(); date[j] = line();
      if (names[j].size() > 64 || caption[j].size() > 128 || date[j].size() > 64) names[j].clear();
    }
  }
  void drop(int slot) {
    if (slot < 0 || slot >= PHOTOS) return;
    if (photo[slot]) glDeleteTextures(1, &photo[slot]);
    photo[slot] = 0;
    if (keepName[slot]) return;  // a temporary replacement must not orphan the previous file
    names[slot].clear(); date[slot].clear(); caption[slot].clear();
  }
  void install(Picture &p) {
    const int slot = p.info.slot;
    if (photo[slot]) glDeleteTextures(1, &photo[slot]);
    glActiveTexture(GL_TEXTURE0 + TU_A);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    photo[slot] = makeTex(p.w, p.h, GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE, p.rgb.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  }
  Str manifest(OS &os, const Picture *add = nullptr) const {
    Str data = "IFONE 1\n" + os.save() + "\n";
    for (int j = 0; j < PHOTOS; j++) {
      if (add && add->info.slot == j)
        data += add->file + "\n" + add->info.where + "\n" + add->info.when + "\n";
      else
        data += names[j] + "\n" + caption[j] + "\n" + date[j] + "\n";
    }
    return data;
  }
  void capture(const Target &road, OS &os) {
    develop(os, false);
    if (request < 0 || busy() || pending) return;
    Picture p;
    const int slot = p.info.slot = request;
    request = -1;
    const float size = std::min(1.f, 2560.f / std::max(road.w, road.h));
    p.w = std::max(1, (int)lroundf(road.w * size));
    p.h = std::max(1, (int)lroundf(road.h * size));
    glActiveTexture(GL_TEXTURE0 + TU_A);
    Target copy = Renderer::makeTarget(p.w, p.h, GL_RGBA8, false);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, road.fb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copy.fb);
    glBlitFramebuffer(0, 0, road.w, road.h, 0, 0, p.w, p.h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, copy.fb);
    glGenBuffers(1, &film.buffer);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, film.buffer);
    glBufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)p.w * p.h * 4, nullptr, GL_STREAM_READ);
    glReadPixels(0, 0, p.w, p.h, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    film.done = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    drop(slot);
    photo[slot] = copy.tex;
    copy.tex = 0;
    Renderer::freeTarget(copy);
    p.info.where = gMap.nameAt(hero.p);
    std::tm now = localClock();
    p.info.when = fmt("%04d-%02d-%02d %02d:%02d", now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_hour, now.tm_min);
    long long id = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    p.file = fmt("IFONE-%lld-%02d.bmp", id, slot);
    film.p = std::move(p);
  }
  void develop(OS &os, bool wait) {
    if (!film.done || glClientWaitSync(film.done, GL_SYNC_FLUSH_COMMANDS_BIT, wait ? 1000000000 : 0) == GL_TIMEOUT_EXPIRED) return;
    glDeleteSync(film.done);
    film.done = nullptr;
    Picture p = std::move(film.p);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, film.buffer);
    const auto *px = (const uint8_t *)glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)p.w * p.h * 4, GL_MAP_READ_BIT);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    // The file and the album entry must both succeed before the OS can show "Saved".
    // Take the OS snapshot here, then serialize index writes on the worker, never the GL thread.
    last = manifest(os, &p);
    writer = std::async(std::launch::async, [p = std::move(p), px, dir = album, base = root,
                         data = last, prior = std::move(settings)]() mutable {
      p.rgb.resize((size_t)p.w * p.h * 3);
      for (size_t i = 0; px && i < p.rgb.size(); i += 3, px += 4) p.rgb[i] = px[0], p.rgb[i + 1] = px[1], p.rgb[i + 2] = px[2];
      p.sample();
      p.exported = px && p.write(dir);
      if (prior.valid()) prior.wait();
      p.info.saved = p.exported && data.size() <= 1024 * 1024 && Saves::write(base, "ifone.txt", data);
      return std::move(p);
    });
  }
  bool finishShot(bool wait) {
    if (!writer.valid() || (!wait && !ready(writer))) return false;
    Picture p = writer.get();
    glBindBuffer(GL_PIXEL_PACK_BUFFER, film.buffer);
    glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glDeleteBuffers(1, &film.buffer);
    film.buffer = 0;
    result = p.info;
    pending = true;
    if (!result.saved) {
      last.clear();
      error = p.exported ? "BMP exported, but the album entry could not be saved." : "Could not write photo. In memory until exit.";
    } else {
      indexError = false;
      keepName[result.slot] = false;
      names[result.slot] = p.file;
      caption[result.slot] = result.where;
      date[result.slot] = result.when;
      error.clear();
    }
    return true;
  }
  void pump(OS &os) {
    if (ready(loader)) {
      Picture p = loader.get();
      const int j = p.info.slot;
      if (p.file == names[j] && !photo[j]) {
        if (p.info.ok) { install(p); os.restore(p.info); }
        else if (p.unreadable) keepName[j] = true;  // retry on restart unless a new picture is saved
        else names[j].clear();
      }
    }
    // One file at a time; a new exposure always wins over a late restore.
    while (!loader.valid() && restoreAt < PHOTOS) {
      int j = restoreAt++;
      if (names[j].empty() || photo[j]) continue;
      Picture p;
      p.file = names[j]; p.info.slot = j; p.info.when = date[j]; p.info.where = caption[j];
      loader = std::async(std::launch::async, [p = std::move(p), dir = album]() mutable {p.restore(dir); return std::move(p);});
    }
  }
  void keep(OS &os, bool quit = false) {
    if (root.empty() || busy()) return;
    if (settings.valid()) {
      if (!quit && !ready(settings)) return;
      indexError = !settings.get();
      if (indexError) last.clear();
    }
    Str data = manifest(os);
    if (data.size() > 1024 * 1024) {
      indexError = true;
      return;
    }
    if (data == last) return;
    last = data;
    if (quit) {
      if (!Saves::write(root, "ifone.txt", data)) {
        last.clear();
        fprintf(stderr, "IFONE: failed to update ifone.txt at shutdown. The previous index is intact.\n");
      }
    } else settings = std::async(std::launch::async, [dir = root, data = std::move(data)] {return Saves::write(dir,"ifone.txt", data);});
  }
};
struct Shell : Host {
  IFoneCase::Stage stage;
  Gallery gallery;
  OS os;
  bool started = false, raised = false, pressed = false, camera = false, shifted = false;
  float motion = 0, t = 0, saveIn = 0, cursorVisible = 0, repeatIn = 0, zoom = 1, yaw = 0, pitch = 0, aspect = 16.f / 9, tall = 720;
  float touchAge = 1;
  bool warned = false, writing = false;  // writing: the key that is down went down where there was something to write into
  int repeating = 0, forwarding[261] = {};
  vec2 cursor{360,420};
  bool active() const { return raised || motion > 0; }
  // What a pixel of the picture is in units of the display: 840 of them are 164.2 mm, and the picture shows as many as Stage::draw() lets it.
  float pixel() const { return 840 / 164.2f * 2 * std::max(93.f, 81 / aspect) / tall; }
  int calendarYear = -1, calendarDay = -1;
  bool h24 = true;
  Str dayLabel;
  // Do not change the process locale. The game's numbers and saves use decimal points.
  void calendar(const std::tm &q) {
    calendarYear = q.tm_year;
    calendarDay = q.tm_yday;
    char date[128]{};
#ifdef _WIN32
    dayLabel = plat::regionalDate(q.tm_year + 1900, q.tm_mon + 1, q.tm_mday, h24);
    if (!dayLabel.empty()) return;
#else
    char style[96]{};
    // Ask for an evening time whose hour is unambiguous in either notation.
    std::tm probe = q;
    probe.tm_hour = 23; probe.tm_min = 17; probe.tm_sec = 45;
    if (locale_t local = newlocale(LC_TIME_MASK, "", nullptr)) {
      if (!strftime_l(style, sizeof style, "%X", &probe, local)) style[0] = 0;
      if (!strftime_l(date, sizeof date, "%a %d %b", &q, local)) date[0] = 0;
      freelocale(local);
    }
    h24 = strstr(style, "11") == nullptr;
#endif
    if (!date[0]) std::strftime(date, sizeof date, "%a %d %b", &q);
    dayLabel = date;
  }
  // The phone keeps the city's time, not that of the player's desk: HEADHUNT posts its shifts by it.
  void clock(Clock &c) override {
    std::tm q{};
    const int s = (int)(fmodf(gEnv.hour + 24, 24.f) * 3600);
    q.tm_year = 187, q.tm_mon = 9, q.tm_mday = 12, q.tm_wday = 0, q.tm_yday = 284;  // the night this game is about
    q.tm_hour = s / 3600 % 24, q.tm_min = s / 60 % 60, q.tm_sec = s % 60;
    c.year = 1900 + q.tm_year;
    c.mon = q.tm_mon + 1;
    c.day = q.tm_mday;
    c.wday = q.tm_wday;
    c.hour = q.tm_hour;
    c.min = q.tm_min;
    c.sec = q.tm_sec;
    if (calendarYear != q.tm_year || calendarDay != q.tm_yday) calendar(q);
    c.date = dayLabel;
    c.h24 = h24;
  }
  // Camera.freeSlot() can only see photos the async loader has already handed to the OS.
  int camState() override { return gallery.loader.valid() || gallery.restoreAt < PHOTOS ? 0 : 1; }
  num camAspect() override { return aspect; }
  void camOpen(bool on) override {
    camera = on;
    // A new viewfinder starts at 1x in both versions of IFONE.
    L.zoom = zoom = 1;
    if (!on) yaw = pitch = 0;
  }
  void camAim(num dx, num dy, num z) override {
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(z)) return;
    yaw = fmodf(yaw + (float)dx * PI / 180.f, TAU);
    pitch = ::HAL::clampf(pitch + (float)dy * PI / 180.f, -1.32f, 1.32f);
    zoom = ::HAL::clampf((float)z, 1, 8);
  }
  void camShoot(int slot) override {
    if (slot >= 0 && slot < PHOTOS && gallery.request < 0 && !gallery.busy() && !gallery.pending) gallery.request = slot;
  }
  bool camDone(Shot &s) override {
    if (!gallery.pending) return false;
    s = gallery.result;
    gallery.pending = false;
    return true;
  }
  void photoDrop(int slot) override { gallery.drop(slot); }
  Str storage() override { return gallery.error; }
  void city(City &c) override {
    c = City{};
    c.x0 = MAP_X0; c.z0 = MAP_Z0; c.x1 = MAP_X1; c.z1 = MAP_Z1;
    c.way.reserve(gMap.road.size());
    for (const Road &r : gMap.road) {
      c.way.push_back({r.name, (int)r.kind, r.hw, {}});
      auto &pts = c.way.back().p;
      pts.reserve(r.p.size());
      for (vec3 p : r.p) pts.push_back({p.x, p.z});
    }
    c.area.reserve(gMap.block.size()+4);
    c.area.push_back({0,{{c.x0,c.z0},{c.x1,c.z0},{c.x1,c.z1},{c.x0,c.z1}}});
    for(const auto&b:gMap.block)for(const auto&pad:b.pad){
      c.area.push_back({b.special==BK_PARK?1:2,{}});
      for(auto q:pad)c.area.back().p.push_back({q.x,q.y});
    }
    for(int j=0;j<DS_COUNT;j++) c.spot.push_back({DS_NAME[j],0,hHub[j].x,hHub[j].y+45});
    for (int i=0;i<H_STOP_N;i++) {
      const auto p=hStopPoint(i);
      c.spot.push_back({Str(hStations[i].name)+" stairs",1,p.x-3.2f,p.z});
    }
    c.spot.push_back({transitLabel(), 0, transitPoint().x, transitPoint().z});
    for (const auto &m : chart.marks) c.spot.push_back({m.name, m.tier, m.p.x, m.p.y});
    for (const auto &m : chart.fixed)
      if (m.icon == BI_HOSPITAL || m.icon == BI_PRECINCT)
        c.spot.push_back({m.name, m.icon == BI_HOSPITAL ? 2 : 3, m.p.x, m.p.z});
    for (int i = 1; i < SPOT_N; ++i) c.spot.push_back({SPOTS[i].name, 1, SPOTS[i].p.x, SPOTS[i].p.z});
  }

  void where(Fix &f) override {
    f = {hero.p.x, hero.p.z, hero.yaw, ::HAL::len(::HAL::flat(hero.v)), hero.riding()};
  }

  // Keep the expensive lane search off the drawing thread. The worker only reads the
  // road network, which is immutable after W.init(). The player and streamed solids
  // are sampled here on the game thread, never in the worker.
  struct PhonePath {
    vec3 from{}, to{1e9f, 0, 0}, heading{};
    bool riding = false;
    std::vector<vec3> line;
  } nav;
  std::future<PhonePath> navJob;
  static vec3 navPoint(num px, num pz) {
    float x = ::HAL::clampf((float)px, MAP_X0, MAP_X1), z = ::HAL::clampf((float)pz, MAP_Z0, MAP_Z1);
    float h = W.cell.empty() ? terrainY(x, z) : W.ground(x, z, 200).y;
    return {x, std::max(0.f, h), z};
  }
  static PhonePath directions(vec3 a, vec3 b, vec3 dir, bool riding) {
    PhonePath path{a, b, dir, riding, {}};
    auto p = gMap.route(a, b, dir);
    if (p.empty()) {
      // The short-range lane index does not reach into parks, piers and the quarry.
      // Project to the closest actual street at either end, then ask the same router.
      auto street = [](vec3 pos) {
        float best = 1e30f;
        vec3 q = pos;
        for (const auto &road : gMap.road)
          for (size_t i = 1; i < road.p.size(); ++i) {
            vec3 x = road.p[i-1], v = road.p[i] - x;
            vec3 span = ::HAL::flat(v);
            float t = ::HAL::sat(::HAL::dot(::HAL::flat(pos-x), span) / std::max(.001f, ::HAL::dot(span, span)));
            vec3 candidate = x + v * t;
            float d = ::HAL::dot(candidate-pos, candidate-pos);
            if (d < best) { best = d; q = candidate; }
          }
        return q;
      };
      vec3 start = street(a), end = street(b);
      p = gMap.route(start, end, dir);
      if (p.empty()) return path;
    }
    // Merge tiny turn samples and straight runs to keep the overlay cheap to draw.
    auto &line = path.line;
    line.push_back(a);
    for (vec3 v : p) {
      if (::HAL::len(::HAL::flat(v - line.back())) < 1.f) continue;
      while (line.size() > 1) {
        vec3 u = ::HAL::flat(line.back() - line[line.size()-2]), w = ::HAL::flat(v - line.back());
        if (::HAL::dot(u, w) <= 0 || fabsf(u.x*w.z - u.z*w.x) > .6f * ::HAL::len(u+w)) break;
        line.pop_back();
      }
      line.push_back(v);
    }
    if (line.size() > 1 && ::HAL::len(::HAL::flat(b-line.back())) < 1.f) line.back() = b;
    else line.push_back(b);
    return path;
  }
  bool route(num x, num z, Vec<Pt> &out) override {
    out.clear();
    if (!std::isfinite(x) || !std::isfinite(z) || gMap.lane.empty()) return true;
    // Convert once. Requests are doubles, but the lane graph uses float coordinates.
    x = ::HAL::clampf((float)x, MAP_X0, MAP_X1);
    z = ::HAL::clampf((float)z, MAP_Z0, MAP_Z1);
    vec3 a = hero.p, dir{};
    bool riding = hero.riding();
    if (riding) dir = ::HAL::len(::HAL::flat(hero.v)) > 3 ? ::HAL::norm(::HAL::flat(hero.v)) : ::HAL::yawDir(hero.yaw);
    auto matches = [&](const PhonePath &p) { return p.riding == riding && x == p.to.x && z == p.to.z; };
    if (navJob.valid() && navJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      auto fresh = navJob.get();
      if (matches(fresh)) nav = std::move(fresh);  // discard a superseded request
    }
    bool same = matches(nav);
    float moved = ::HAL::len(::HAL::flat(a - nav.from));
    if (!navJob.valid() && (!same || moved > (riding ? 18.f : 8.f) || (riding && ::HAL::dot(dir, nav.heading) < 0)))
      navJob = std::async(std::launch::async, directions, a, navPoint(x, z), dir, riding);
    if (!same || moved > 50) return false;
    if (nav.line.size() < 2) return !navJob.valid();
    // Keep the start attached to the live player while an updated route is pending.
    const auto &p = nav.line;
    size_t first = 0;
    float best = 1e9f;
    for (size_t i = 0; i + 1 < p.size() && i < 12; ++i) {
      vec3 e = ::HAL::flat(p[i+1]-p[i]), v = ::HAL::flat(a-p[i]);
      float t = ::HAL::sat(::HAL::dot(v,e) / std::max(.001f, ::HAL::dot(e,e)));
      float d = ::HAL::len(v-e*t);
      if (d < best) { best = d; first = i; }
    }
    out.reserve(p.size() - first);
    out.push_back({a.x, a.z});
    for (size_t i = first + 1; i < p.size(); ++i) out.push_back({p[i].x, p[i].z});
    return true;
  }
  void pin(bool on, num x, num z) override {
    if (on && (!std::isfinite(x) || !std::isfinite(z))) return;
    if (on) {
      vec3 q = navPoint(x, z);
      if (gDash.pinOn && ::HAL::len(q-gDash.pin) < .01f) return;
      gDash.pin = q;
    } else if (!gDash.pinOn) return;
    gDash.pinOn = on;
    // The radar, pause map, and save data already share gDash.pin. A mission
    // remains the active guidance line while its objective takes precedence.
    if (!gDash.goalOn) {
      chart.way.clear();
      chart.wayAt = 0;
      chart.rn = 0;
      chart.wayT = 9;
    }
  }
  void release() {
    os.pointer(3, cursor.x, cursor.y);  // cancels the gesture and resets the keyboard
    pressed = false;
    touchAge = 1;
    shifted = false;
  }
  void type(int c) {  // as on a US keyboard
    char v = (char)c;
    if (shifted) {
      if (v >= 'a' && v <= 'z') v -= 'a' - 'A';
      else {
        static const char *from = "1234567890-=[]\\;',./`", *to = "!@#$%^&*()_+{}|:\"<>?~";
        if (const char *p = strchr(from, v)) v = to[p - from];
      }
    }
    os.text(v);
  }
  // What a key writes on the player's own keyboard; key: its place, as input() has it. The system repeats it (again) as long as the key is down. The phone has no type for
  // Greek, Cyrillic, Hebrew and so on: there it is the Latin letter that is printed beside, the one a US keyboard has.
  void text(int c, int key, bool again) {
    if (!raised || !os.ready() || !os.wantsText()) writing = false;
    else if (!again) writing = true;
    if (!writing) return;
    if (c < 0x370 || (c >= 0x1e00 && c < 0x2e80)) os.text(c);
    else if (key >= 32 && key < 127) type(key);
  }
  void resetKeys() override {
    for (int &k : forwarding) k = 0;
    repeating = 0;
  }
  bool forwarded(int code) const {
    for (int other : forwarding)
      if (other == code) return true;
    return false;
  }
  void input(int c, bool d) {
    if (!started || c <= 0 || c > 260) return;
    if (c == 260) shifted = d;
    if (!d) {
      const int previous = forwarding[c];
      forwarding[c] = 0;
      if (previous && !forwarded(previous)) os.key(previous, false);
      if (repeating == c) repeating = 0;
      return;
    }
    if (c == 27 && !os.ready()) { raised = false; return; }
    if (!raised || !os.ready()) return;
    const bool text = os.wantsText(), game = os.wantsKeys();
    if (c >= 32 && c < 127 && text) {  // comes as text; a Backspace that is still down stops
      repeating = 0;
      return;
    }
    int k = c == 27 ? KEY_BACK : c == 8 ? KEY_BKSP : c == 9 ? KEY_TAB : (c == '\r' || c == '\n') ? KEY_ENTER :
            c == 256 || (game && c == 'a') ? KEY_LEFT : c == 258 || (game && c == 'd') ? KEY_RIGHT :
            c == 257 || (game && c == 'w') ? KEY_UP : c == 259 || (game && c == 's') ? KEY_DOWN :
            c == 32 ? KEY_A : c == 260 && !text ? KEY_B : 0;
    if (k) {
      if (!forwarded(k)) os.key(k, true);  // W and Up can be held at the same time
      forwarding[c] = k;
      if (text && c == 8) repeating = c, repeatIn = .38f;
    }
  }
  void frame(Input &in, float dt, bool allowed) {
    if (in.hit[K_PHONE] && allowed) {
      raised = !raised;
      if(!raised)LC::page=0;
      if (raised && !started) {
        started = true;
        os.boot(this, 2002);
        gallery.start(os, saves.off ? Str() : saves.dir);
        audioReady.store(true, std::memory_order_release);
      }
      if (!raised) release();
      else cursorVisible = 0;
      if(raised)LC::phoneRead();
      if(raised&&LC::smsOpen){
        LC::smsOpen=false;
        if(S.app==A_CAM)camPower(false);
        openApp(-1);
        events.clear();S.drawer=0;S.sayT=0;
        LC::page=UL::smsTab;UL::smsTab=1;
      }else if (raised && (len(hunt.ping) || hunt.pill < 4.5)) {  // a banner is up: that is what he wants to see
        if (hunt.agreed) huntGo(!len(hunt.ping) || hunt.ping[0].offer ? HP_JOBS : HP_TALK);
        hunt.ping.clear();
        hunt.pill = 99;
        os.open("headhunt");
      }
    }
    in.hit[K_PHONE] = false;
    if (!started) return;
    if (gallery.finishShot(false)) saveIn = 0;
    if (os.closeRequested || !allowed) {
      if (raised) release();
      raised = os.closeRequested = false;
    }
    bool owned = active();
    if (owned) {
      t += dt;
      motion = ::HAL::sat(motion + dt * (raised ? 1.f / 2.45f : -1.f / .88f));
      os.power(motion);
      if (raised && os.ready()) {
        cursorVisible -= dt;
        touchAge = std::min(1.f, touchAge + dt);
        if (in.mx || in.my || in.hit[K_FIRE]) {
          cursorVisible = 2.35f;
          cursor.x = ::HAL::clampf(cursor.x + in.mx * gReach * pixel(), 0, 719.99f);
          cursor.y = ::HAL::clampf(cursor.y + in.my * gReach * pixel(), 0, 839.99f);
          os.pointer(1, cursor.x, cursor.y);
        }
        if (!pressed && in.hit[K_FIRE]) {
          os.pointer(0, cursor.x, cursor.y);
          pressed = true;
          touchAge = 0;
        }
        if (pressed && !in.down[K_FIRE]) os.pointer(2, cursor.x, cursor.y), pressed = false;
        if (in.hit[K_AIM]) os.key(KEY_BACK, true), os.key(KEY_BACK, false);
        if (repeating && os.wantsText() && (repeatIn -= dt) <= 0) {
          repeatIn = .049f;
          os.key(KEY_BKSP, false);
          os.key(KEY_BKSP, true);
        }
      }
      // The game still advances at 120 Hz. A held key or shutter press must not escape on close.
      if (raised) in.mx = in.my = 0;
      memset(in.hit, 0, sizeof in.hit);
      if (!active()) {
        release();
        in = Input();
        saveIn = 0;
      }
    }
    // The sequencer has its own audio clock. A folded phone needs no UI ticks, even while a photo is pending.
    if (owned) {
      // The shutter cannot accept another press while the previous frame is being written.
      if (gallery.busy() || gallery.request >= 0) L.busy = std::max(L.busy, num(.25));
      os.tick(dt);
    }
    // Collect the last settings write even if the player already folded the phone.
    if ((owned || saveIn <= 0 || gallery.settings.valid()) && (saveIn -= dt) <= 0) {
      gallery.keep(os);
      saveIn = 3.f;
    }
    // Settings, mail and patterns share the photo index. A failure matters
    // even if the player never opens Camera. Warn once per opening.
    if (!raised || (!gallery.root.empty() && !gallery.indexError))
      warned = false;
    else if (!warned && os.ready() && S.sayT <= 0) {
      say("IFONE cannot save changes. They may be lost on exit.");
      warned = true;
    }
  }
  bool nearEye() const { return motion >= .155f && hero.mode != PM_RAGDOLL && hero.mode != PM_ENTER; }
  void lens(View &v, ::HAL::Snap &s) const {
    if (!active()) return;
    float a = ::HAL::smooth(.015f,.22f,motion);
    vec3 dir = ::HAL::norm(v.at-v.eye);
    if (s.mode != PM_RAGDOLL && s.mode != PM_ENTER) {
      vec3 eye = s.sk.j[J_HEAD] + vec3{0,.052f,0} + ::HAL::yawDir(hero.yaw) * .067f;
      vec3 look = ::HAL::yawDir(mcam.yaw) * cosf(mcam.pitch) + vec3{0,-sinf(mcam.pitch),0};
      if ((s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh < VEH_MAX) {
        const VehS &ride = s.veh_[s.veh];
        if (ride.kind >= 0) {
          // Follow the actual driver's head and the deformation of the seat, on either side of the cabin.
          const bool car = VEH[ride.kind].cls == VC_CAR;
          vec3 head = car ? driverSkel(ride).j[J_HEAD] : s.sk.j[J_HEAD];
          eye = head + qrot(ride.q, {.079f,.043f,0});
          look = qrot(ride.q, {1,-.027f,0});
        }
      }
      v.eye = ::HAL::lerpM(v.eye,eye,a);
      // Arc in yaw, even if the previous chase camera was looking exactly backwards.
      float from = atan2f(dir.z, dir.x), turn = atan2f(look.z, look.x) - from;
      float bearing = from + atan2f(sinf(turn), cosf(turn)) * a;
      float elevation = ::HAL::lerpM(asinf(::HAL::clampf(dir.y,-1,1)), asinf(::HAL::clampf(look.y,-1,1)), a);
      dir = ::HAL::yawDir(bearing) * cosf(elevation) + vec3{0,sinf(elevation),0};
    }
    if (camera) {
      float y = atan2f(dir.z, dir.x) + yaw, p = ::HAL::clampf(asinf(::HAL::clampf(dir.y,-1,1)) + pitch, -1.4f,1.4f);
      dir = ::HAL::yawDir(y) * cosf(p) + vec3{0,sinf(p),0};
      v.fov = 2 * atanf(tanf(v.fov * .5f) / zoom);
    }
    v.at = v.eye + dir * 12;
    v.dof = 0;
    if (nearEye()) v.live = false, s.flags |= SNF_HIDE;
  }
  void present(GLuint fb, int w, int h) {
    aspect = w / (float)h;
    tall = (float)h;
    gallery.pump(os);
    // The tap handler runs inside draw(). Submit it before the next event can quit the game.
    // The boot clock advances in tick(). Both screens face inward while the
    // hinge is shut. Build the first visible frame at its actual boot time.
    static const Frame blank;
    const Frame &screen = motion <= IFoneCase::Stage::hingeStart && !os.ready() ? blank : os.draw();
    gallery.capture(stage.road, os);
    vec2 mouse = cursorVisible > 0 || pressed ? cursor : vec2{-200,-200};
    const float pulse = ::HAL::smooth(0, .032f, touchAge) * (1 - ::HAL::smooth(.032f, .174f, touchAge));
    stage.draw(fb, t, motion, mouse, std::max(pulse, pressed ? .47f : 0.f), screen, gallery.photo);
  }
  void quit() {
    if (!started) return;
    gallery.develop(os, true);
    gallery.finishShot(true);
    gallery.keep(os,true);
  }
};
static Shell phone;
static void savePhone() { phone.quit(); }
static bool takingKeys() { return phone.active(); }
static void key(int code, bool down) { phone.input(code, down); }
static void text(int c, int code, bool again) { if (phone.started) phone.text(c, code, again); }
static void release() { if (phone.started) phone.release(); }
}  // namespace IFone
