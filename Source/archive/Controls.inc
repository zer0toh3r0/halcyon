// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

// Orbit the exact frame on screen, even during a jump or while a panel is
// tearing loose. Only the lens moves. The tape and the simulation stay put.
struct CarPhoto {
  bool on = false, guides = true, depth = false, steering = false;
  float yaw = 0, pitch = 0, zoom = 1, lift = 0;
  int shot = 0, lens = 1;
  static int mm(int i) { return i == 0 ? 28 : i == 1 ? 50 : 85; }
  void preset(const VehS &c, int n) {
    static const float angle[] = {-40, 0, 180, 138, -90};
    vec3 nose = qrot(c.q, {1, 0, 0});
    shot = n % 5;
    yaw = atan2f(nose.z, nose.x) + angle[shot] * (PI / 180);
    pitch = shot == 0 || shot == 3 ? .125f : .03f;
    lift = 0;
    zoom = 1;
  }
  View view(const VehS &c, int id, const Input &in, float dt) {
    const auto &s = VEH[c.kind];
    if (in.hit[K_HELP]) guides = !guides;
    if (in.hit[K_CAM]) preset(c, shot + 1);
    if (in.hit[K_OLLIE]) lens = (lens + 1) % 3;
    if (in.hit[K_RESET]) depth = !depth;
    const float gain = MouseSpeed::turn(front.speed) * 50 / mm(lens);
    int h = in.down[K_RIGHT] - in.down[K_LEFT], z = in.down[K_DOWN] - in.down[K_UP];
    if (!z && !h) steering = true;  // don't zoom on entry with the gas pedal down
    yaw = wrapPi(yaw + in.mx * gain + (steering ? dt * h * 1.55f : 0));
    pitch = clampf(pitch + in.my * gain * (front.invert ? -1 : 1), -1.42f, 1.52f);
    if (steering) zoom = clampf(zoom + dt * z * .68f, .32f, 1.8f);
    lift = clampf(lift + dt * (in.down[K_ACT] - in.down[K_Q]), -.65f, 1.6f);
    View v;
    v.at = c.p + qrot(c.q, {0, s.cy, 0}) + vec3{0, lift, 0};
    v.fov = 2 * atanf(10.125f / mm(lens));
    vec3 d = yawDir(yaw) * cosf(pitch) + vec3{0, sinf(pitch), 0};
    float radius = len(s.half);
    float span = std::min(1.78f, (float)std::max(R.W, 1) / std::max(R.H, 1));
    float range = radius * 1.17f / sinf(atanf(tanf(v.fov * .5f) * span));
    if (shot == 1 || shot == 2) range *= .78f;
    float target = clampf(zoom * range, radius + .24f, 30);
    auto room = [&](vec3 dir) { return mcam.parked(v.at, dir, ModeCam::room(v.at, dir, target), id); };
    float dist = room(d);
    // A neighbouring car or wall can be closer than the subject's own roof.
    // Climb until the lens has room again, without changing the saved angle.
    for (float a = std::max(.15f, pitch + .15f); dist < radius + .2f && a < 1.54f; a += .2f) {
      vec3 u = yawDir(yaw) * cosf(a) + vec3{0, sinf(a), 0};
      float r = room(u);
      if (r > dist) d = u, dist = r;
    }
    v.eye = v.at + d * dist;
    v.focus = std::max(.25f, carRay(cars.v[id], v.eye, -d, dist));
    v.dof = depth ? .6f : 0;
    return v;
  }
  void paint(const VehS &c, GLuint fb, int w, int h) const {
    if (!guides) return;
    ink.begin(fb, w, h);
    auto gold = Ink::C(Ink::CAB), white = Ink::C(Ink::PAPER), film = Ink::C(Ink::NIGHT, .85f);
    float x = ink.W / 2, y = ink.H - 36;
    ink.box(22, 20, 198, 32, 4, film);
    ink.text(FN_CAPS, 16, 34, 36, gold, fmt("PHOTO   /   %d mm", mm(lens)));
    ink.text(FN_CAPS, 14, 208, 36, white, depth ? "SOFT" : "DEEP", 1);
    float tag = ink.width(FN_CAPS, 17, VEH[c.kind].name) + 24;
    ink.box(ink.W - tag - 22, 20, tag, 32, 4, film);
    ink.text(FN_CAPS, 17, ink.W - 34, 36, white, VEH[c.kind].name, 1);
    static const KeyRow keys[] = {{"MOUSE", "Orbit"}, {"W S", "Zoom"}, {"Q E", "Lift"}, {"C", "Angle"},
                                  {"SPACE", "Lens"},  {"R", "Focus"},  {"TAB", "Hide"}, {"ESC", "Back"}};
    auto wide = [](const KeyRow &r) { return ink.keysW(r.k, 12.5f) + 6 + ink.width(FN_BODY, 15, r.d) + 15; };
    float all = -15;
    for (auto &r : keys) all += wide(r);
    x -= all / 2;
    ink.box(x - 14, y - 19, all + 28, 38, 5, film);
    for (auto &r : keys) {
      ink.text(FN_BODY, 15, x + ink.keys(x, y, r.k, 12.5f) + 6, y, white, r.d);
      x += wide(r);
    }
    ink.flush();
  }
};


} // ARC
