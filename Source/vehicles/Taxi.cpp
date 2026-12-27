#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::cabFace() {
  // The mask sits under the hood lip. Its optical cassettes can break separately.
  const Finish gun = S(0x30363c, M_METAL, .34f, 0, .62f), edge = S(0x959b99, M_METAL, .27f, 0, .82f),
               ink = S(0x12161a, M_PLAIN, .285f), pit = S(0x060809, M_PLAIN, .80f),
               gold = S(0xc18948, M_METAL, .32f, 0, .73f), lens = S(0xbcd9e5, M_PANE, .042f, 0, -.10f);
  const float top = .746f, low = .574f, end = sh.uOf(2.315f), lamp = .344f;
  fascia(o.body, false, 0, sh.uOf(2.24f), sh.d.yF + .006f, {{0, end, low, top}}, paint);
  const Cuts mask = cuts(0, end, hi ? .041f : .105f, {lamp, .71f});
  both(o.body, [&](Pen &k) {
    k.m.st = pit;
    k.grid(mask, {low, top}, [&](float t, float w) { return F(t, w, .102f); });
    k.m.st = gun;
    for (float w : {low, top})
      k.grid(mask, {0, 1}, [&](float t, float v) { return F(t, w, lerpM(-.004f, .102f, v)); });
    k.m.st = ink;
    k.grid(mask, {low - .010f, low}, [&](float t, float w) { return F(t, w, -.004f); });
    k.grid(mask, {top, top + .010f}, [&](float t, float w) { return F(t, w, -.005f); });
    if (hi) {
      k.m.st = edge;
      k.grid(mask, {low - .006f, low - .002f}, [&](float t, float w) { return F(t, w, -.0055f); });
    }
    // Finned cooler. The vanes step back at the nose and lean outwards at the top.
    k.m.st = pit;
    k.grid(lin(0, lamp, 4), {low, top}, [&](float t, float w) { return F(t, w, .038f); });
    const int fins = hi ? 11 : 5;
    for (int j = 0; j < fins; ++j) {
      const float u = .060f + .255f * j / fins;
      k.m.st = j == fins - 1 ? edge : gun;
      k.grid({-.009f, 0, .009f}, {low, top}, [&](float a, float w) {
        return F(u + a + .161f * (w - low), w, .004f + fabsf(a) * 2.8f);
      });
    }
    k.m.st = ink;
    k.grid({0, .056f, .079f}, {low, .654f, top}, [&](float u, float w) {
      return F(u + u * (w - .65f) * 1.5f, w, u > .06f ? .015f : -.006f);
    });
    // A paired satin-metal chevron surrounding the rangefinder.
    k.m.st = edge;
    k.grid({0, .059f, .156f}, {0, .011f}, [&](float u, float v) {
      return F(u, .589f + .031f * sat(u / .059f) + v, -.010f);
    }, hi ? 14 : 0, nullptr, .017f);
  });
  if (hi) {
    Pen k(&o.body);
    const vec3 p = F(0, .660f, -.012f), axis{1, 0, 0};
    k.m.st = gold;
    k.turn(p, axis, {{.033f, -.013f}, {.033f, .001f}, {.030f, .003f}, {.025f, .002f}}, 16);
    k.m.st = S(0x0b1c28, M_METAL, .055f, 0, .58f);
    k.turn(p, axis, {{.025f, .001f}, {.018f, .004f}, {.0001f, .007f}}, 16);
  }

  // Three individual optics following the curve of each wing, largest in the middle.
  const float center[] = {.404f, .522f, .647f}, height[] = {.632f, .637f, .644f}, radius[] = {.034f, .046f, .039f};
  o.head = F(center[1], height[1], .016f);
  const Cuts eyeCuts = cuts(lamp, end, hi ? .032f : .095f, {.71f});
  auto optics = [&](Pen &k, bool lit) {
    for (int i = 0; i < 3; ++i) {
      const float r = radius[i];
      const vec3 axis = norm(vec3{1, .045f, .04f + .088f * i});
      const vec3 p = F(center[i], height[i], .028f);
      const int seg = hi ? 20 : 10;
      if (lit) {
        k.m.st = S(i == 1 ? 0xf0fbff : 0xa2e0ff, M_GLOW, .16f, i == 1 ? .75f : .48f);
        k.turn(p, axis, {{.71f*r, .005f}, {.52f*r, .010f}, {.0001f, .014f}}, seg);
      } else {
        k.m.st = edge;
        k.turn(p, axis, {{1.12f*r, -.051f}, {1.12f*r, -.005f}, {r, .001f}, {.8f*r, -.003f}}, seg);
        k.m.st = S(0x244353, M_METAL, .06f, 0, .65f);
        k.turn(p, axis, {{.81f*r, -.004f}, {.62f*r, .005f}, {.0001f, .010f}}, seg);
        if (hi) {
          k.m.st = S(0xc0e2e8, M_METAL, .14f, 0, .81f);
          k.turn(p, axis, {{.78f*r, -.001f}, {.72f*r, .003f}}, seg);
        }
      }
    }
    // An uninterrupted light pipe sweeping up above the optics then folding down at the corner.
    const Cuts brow = cuts(.092f, .820f, hi ? .041f : .098f, {.284f, .347f, .736f});
    auto ribbon = [&](float t, float v, float depth) {
      const float w = .692f + .024f * smooth(.267f, .368f, t) - .019f * smooth(.72f, .82f, t);
      return F(t - v * smooth(.75f, .82f, t), w + v, depth);
    };
    if (!lit) {
      k.m.st = ink;
      k.grid(brow, {-.019f, .019f}, [&](float t, float v) { return ribbon(t, v, -.001f); }, hi ? 15 : 0, nullptr, .013f);
    }
    k.m.st = lit ? S(0x94ecff, M_GLOW, .18f, .49f) : S(0x87cae0, M_GLOW, .2f, .093f);
    k.grid(brow, {-.008f, .008f}, [&](float t, float v) { return ribbon(t, v, lit ? -.0055f : -.003f); });
  };
  auto signals = [&](Pen &k, bool lit) {
    const float pitch = (end - .780f) / 5;
    for (int i = 0; i < 5; ++i) {
      const float t0 = .725f + i * pitch;
      k.m.st = lit ? S(0xff8416, M_GLOW, .2f, .56f) : S(0xe06a12, M_GLOW, .21f, .078f);
      k.grid({t0, t0 + .68f * pitch}, {0, 1}, [&](float u, float v) {
        return F(u + v * .047f, lerpM(.600f + .006f * i, .676f + .012f * i, v), lit ? .004f : .010f);
      });
    }
  };
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    k.m.st = ink;
    k.recess(lamp, end, low, top, .082f, [&](float u, float w, float depth) { return F(u, w, depth); }, hi ? 16 : 7);
    optics(k, false);
    signals(k, false);
  });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) { optics(k, true); });
  pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) { signals(k, true); });
  if (hi) pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
    k.m.st = lens;
    k.grid(eyeCuts, {low, .657f, top}, [&](float u, float w) { return F(u, w, .0015f); });
  });

  // The two flared intakes are real cutouts in the removable bumper.
  Mesh &bumperSkin = o.part[VP_BUMP_F];
  o.plateOn[0] = VP_BUMP_F;
  const float throat = .190f, wing = .805f, bottom = .278f, upper = .463f;
  const float limit = sh.uOf(sh.d.axF + sh.d.ra + .006f);
  auto bumperPoint = [&](float u, float w, float depth) {
    const float a = smooth(bottom, upper, w), left = throat - .037f + .079f * a, right = wing - .146f + .146f * a;
    const float t = u < throat ? left * u / throat : u <= wing ? lerpM(left, right, (u - throat) / (wing - throat))
                    : lerpM(right, sh.uOf(archX(w, false, false) + .006f), (u - wing) / (limit - wing));
    return F(t, w, depth - .012f);
  };
  both(bumperSkin, [&](Pen &k) {
    Cuts U = cuts(0, limit, hi ? .051f : .115f, {throat, wing});
    Cuts V = cuts(.230f, sh.d.yF, hi ? .045f : .08f, {bottom, upper, .503f, .536f});
    k.m.st = paint;
    k.grid(U, V, [&](float u, float w) { return bumperPoint(u, w, 0); }, 14,
           [&](int i, int j) { return U[i] >= throat - .0001f && U[i] < wing - .0001f && V[j] >= bottom - .0001f && V[j] < upper - .0001f; }, .044f);
    // Share the edge samples with the bumper so the curved cheek of the duct seals against it.
    Cuts mouthU, mouthV;
    for (float u : U) if (u >= throat - .0001f && u <= wing + .0001f) mouthU.push_back(u);
    for (float v : V) if (v >= bottom - .0001f && v <= upper + .0001f) mouthV.push_back(v);
    k.m.st = ink;
    k.in = true;
    for (float w : {bottom, upper})
      k.grid(mouthU, {0, .101f}, [&](float u, float z) { return bumperPoint(u, w, z); });
    for (float t : {throat, wing})
      k.grid(mouthV, {0, .101f}, [&](float v, float z) { return bumperPoint(t, v, z); });
    k.in = false;
    k.m.st = pit;
    k.grid(mouthU, mouthV, [&](float u, float v) { return bumperPoint(u, v, .101f); });
    k.m.st = gun;
    const int rows = hi ? 4 : 2;
    for (int i = 0; i < rows; ++i) {
      const float w = lerpM(bottom, upper, (i + 1.f) / (rows + 1));
      k.grid(lin(throat, wing, hi ? 8 : 4), {-.010f, .001f, .006f}, [&](float u, float h) {
        return bumperPoint(u, w + h, .023f + fabsf(h) * 2.4f);
      });
    }
    if (hi) {
      k.m.st = rubber;
      for (int i = 1; i < 12; ++i) {
        const float t = lerpM(throat, wing, i / 12.f);
        k.grid({t - .005f, t + .005f}, lin(bottom, upper, 4), [&](float u, float w) { return bumperPoint(u, w, .063f); });
      }
    }
    // An extruded graphite crash rail with a brushed-metal return.
    const Cuts rail = cuts(.168f, limit - .025f, hi ? .05f : .115f, {.835f});
    k.m.st = gun;
    k.grid(rail, {-.033f, -.024f, .024f, .033f}, [&](float t, float y) {
      return bumperPoint(t, .509f + y, fabsf(y) > .029f ? -.001f : -.018f);
    }, 3);
    k.m.st = edge;
    k.grid(rail, {.527f, .533f}, [&](float t, float w) { return bumperPoint(t, w, -.020f); });
    if (hi) {
      const float u = .897f;
      const vec3 p = bumperPoint(u, .405f, -.004f);
      const vec3 ax = norm(bumperPoint(u, .405f, -.01f) - p);
      k.m.st = gun;
      k.turn(p, ax, {{.035f, -.010f}, {.032f, .005f}, {.024f, .006f}}, 16);
      k.m.st = ink;
      k.turn(p, ax, {{.024f, .005f}, {.0001f, .004f}}, 16);
    }
    k.m.st = trim;
    k.grid(U, {.184f, .199f, .213f, .235f}, [&](float t, float w) {
      const float offset = w < .193f ? .027f : w < .209f ? -.047f : w < .226f ? -.035f : .002f;
      return bumperPoint(t, w, offset * (1 - smooth(wing, limit, t)));
    }, 6);
    k.m.st = gun;
    k.grid(U, {.196f, .203f}, [&](float t, float w) {
      return bumperPoint(t, w, -.051f * (1 - .9f * smooth(wing, limit, t)));
    });
  });
  if (hi) {
    MB m(&bumperSkin);
    m.st = ink;
    m.roundBox(F(0, .425f, -.014f), {.017f, .087f, .172f}, .010f);
  }
}

void CarBuild::cabTail() {
  Mesh &lid = o.part[VP_TRUNK], &valance = o.part[VP_BUMP_R];
  const float end = sh.L - sh.uOf(-2.30f), edge = end - .026f;
  const Finish gun = S(0x33393e, M_METAL, .34f, 0, .66f), nickel = S(0xaaa79c, M_METAL, .26f, 0, .79f),
               ceramic = S(0x1b1e22, M_PLAIN, .42f), smoke = S(0x100f16, M_METAL, .15f, 0, .26f),
               red = S(0xb5071c, M_PLAIN, .19f, .039f), garnet = S(0x5c0612, M_PLAIN, .14f, .014f),
               glass = S(0x758087, M_METAL, .21f, 0, .57f);
  fascia(o.body, true, .445f, end, sh.d.yR + .006f, {}, paint);
  o.tail = B(.675f, .787f, -.024f);
  // Each strip follows the pressings, including the return onto the rear quarter.
  auto band = [&](Pen &k, Finish mat, float a, float b, float bottom, float top_,
                  float in0, float in1, float skew = 0, bool rise = true, int lip = 0) {
    k.m.st = mat;
    const float step_ = b > .62f ? (hi ? .034f : .07f) : (hi ? .084f : .16f);
    k.grid(cuts(a, b, step_), {0, 1}, [&](float t, float v) {
      float u = t + skew * v;
      // A very shallow V rises into the fender at the outboard end.
      float r = rise ? .024f * smooth(.48f, edge, u) - .015f * smooth(.32f, 0, u) : 0;
      return B(u, lerpM(bottom, top_, v) + r, -lerpM(in0, in1, v));
    }, lip, nullptr, .017f);
  };
  // Three separate castings. Opening the lid carries its own lamp cluster and camera.
  for (int j = 0; j < 2; ++j) {
    const bool wing = j != 0;
    const float a = wing ? .447f : 0, b = wing ? edge : .438f;
    both(wing ? o.body : lid, [&](Pen &k) {
      const int lip = wing ? 3 : 2;
      band(k, rubber, a, b, .613f, .631f, .002f, .016f);
      band(k, gun, a, b, .631f, .644f, .016f, .020f);
      band(k, smoke, a, b, .644f, .828f, .020f, .019f, 0, true, lip);
      band(k, gun, a, b, .828f, .843f, .019f, .028f);
      band(k, nickel, a, b, .843f, .850f, .028f, .026f);
      band(k, ceramic, a, b, .850f, .864f, .026f, .002f);
      band(k, red, a, b, .786f, .815f, .023f, .023f);
      band(k, garnet, a, b, .654f, .669f, .023f, .023f);
      if (hi) {
        band(k, S(0xff5d42, M_PLAIN, .19f, .08f), a, b, .807f, .812f, .0245f, .0245f);
        band(k, gun, a, b, .676f, .682f, .022f, .024f);
        band(k, rubber, a, b, .770f, .780f, .021f, .023f);
      }
    });
    if (hi) both(o.lit[LT_TAIL], [&](Pen &k) {
      band(k, S(0xff1320, M_GLOW, .23f, .195f), a, b, .788f, .812f, .027f, .027f);
      band(k, S(0xf90919, M_GLOW, .18f, .121f), a, b, .656f, .667f, .027f, .027f);
    });
  }

  // Lenses with an oblique dividing wall between neighbouring cells.
  auto cell = [&](Mesh &base, int lamp, float a, float b, float bottom, float top_, float skew, Finish lens, Finish lit) {
    both(base, [&](Pen &k) {
      band(k, lens, a, b, bottom, top_, .023f, .023f, skew);
      if (hi) band(k, glass, a + skew, b + skew, top_, top_ + .0035f, .024f, .021f);
    });
    if (hi) pair(o.lit[lamp], o.lit[lamp == LT_IND_L ? LT_IND_R : lamp], [&](Pen &k) {
      band(k, lit, a + .002f, b - .002f, bottom + .003f, top_ - .002f, .026f, .026f, skew);
    });
  };
  const Finish stop = S(0xff2515, M_GLOW, .24f, .39f);
  for (int i = 0; i < 6; ++i) {
    const float a = .455f + .055f * i;
    cell(o.body, LT_BRAKE, a, a + .044f, .692f, .758f, .022f, garnet, stop);
  }
  for (int i = 0; i < 3; ++i) {
    float a = .810f + i * (edge - .85f) / 3;
    cell(o.body, LT_IND_L, a, a + (edge - .85f) / 3 - .009f, .694f, .758f, .023f,
         S(0xb85711, M_PLAIN, .15f), S(0xff921b, M_GLOW, .22f, .44f));
  }
  cell(lid, LT_REV, .313f, .404f, .701f, .747f, .017f, glass, S(0xc9f0ff, M_GLOW, .25f, .40f));
  for (int i = 0; i < 4; ++i) {
    float a = .077f + .056f * i;
    cell(lid, LT_BRAKE, a, a + .046f, .708f, .741f, .011f, garnet, stop);
  }
  if (hi) {
    Pen k(&lid);
    const vec3 p = B(0, .726f, -.018f), ax{-1, 0, 0};
    k.m.st = gun;
    k.turn(p, ax, {{.046f, -.002f}, {.038f, .014f}, {.026f, .014f}}, 16);
    k.m.st = nickel;
    k.turn(p, ax, {{.036f, .014f}, {.034f, .017f}, {.031f, .017f}}, 16);
    k.m.st = S(0x061924, M_METAL, .08f, 0, .32f);
    k.turn(p, ax, {{.031f, .017f}, {.023f, .018f}, {.0001f, .024f}}, 16);
  }

  // Folded deck edge. Its centre rises off the trailing edge, feathered out into the shoulders.
  for (int j = 0; j < 2; ++j) both(j ? o.body : lid, [&](Pen &k) {
    const float a = j ? .447f : 0, b = j ? .786f : .438f;
    k.m.st = paint;
    const Cuts c = cuts(a, b, hi ? .043f : .112f);
    k.grid(c, hi ? Cuts{0, .27f, .41f, .56f, .80f, 1} : Cuts{0, .4f, 1}, [&](float t, float v) {
      const float u = sh.L - t, shoulder = sh.sh(u) - sh.d.rs;
      const float f = smooth(.79f, .50f, t);
      vec3 p = sh.tub(u, lerpM(shoulder - .008f, sh.wTop(u) + .008f, v));
      p.y += f * (.043f * smooth(.02f, .37f, v) * smooth(.98f, .43f, v) - .005f);
      p.x -= f * .031f * smooth(0, .33f, v) * smooth(.94f, .44f, v);
      return p;
    }, j ? 1 : 2);
  });

  bumper(true, .275f, sh.d.yR, 0, 0, 0, paint);
  chin(true, .205f, .279f, rubber);
  const float wrap = sh.L - sh.uOf(-1.862f);
  both(valance, [&](Pen &k) {
    band(k, paint, 0, wrap - .031f, .524f, .561f, .022f, .011f, -.017f, false, 2);
    band(k, paint, .225f, wrap, .466f, .524f, .024f, .022f, -.031f, false, 3);
    band(k, gun, .231f, wrap + .006f, .452f, .466f, .017f, .024f, -.006f, false);
    band(k, dark, .216f, .562f, .341f, .446f, .017f, .018f, .042f, false);
    if (hi) for (int i = 0; i < 4; ++i) {
      const float w = .352f + .023f * i, a = .230f + i * .009f;
      band(k, i ? gun : nickel, a, a + .321f, w, w + .008f, .028f, .019f, .004f, false, 4);
    }
    // Wraparound corner rub strips with a small passive reflector and a parking transducer.
    band(k, rubber, .598f, wrap, .358f, .427f, .030f, .034f, .020f, false, 15);
    band(k, gun, .618f, wrap + .020f, .427f, .440f, .034f, .013f, 0, false);
    band(k, garnet, .758f, edge, .377f, .403f, .037f, .037f, .008f, false);
    if (hi) {
      const vec3 normal = sh.nrm(sh.L - .675f, .395f), p = B(.675f, .395f, -.033f);
      k.m.st = gun;
      k.turn(p, normal, {{.023f, 0}, {.020f, .007f}, {.017f, .007f}}, 12);
      k.m.st = ceramic;
      k.turn(p, normal, {{.017f, .007f}, {.0001f, .006f}}, 12);
    }
    // Lower rub rail and the venturi channels terminate at the exhaust bezels.
    band(k, gun, 0, .47f, .300f, .320f, .031f, .014f, .012f, false);
    band(k, rubber, 0, .47f, .241f, .300f, .003f, .031f, 0, false);
    band(k, gun, 0, .454f, .223f, .241f, .012f, .003f, .016f, false, 4);
    if (hi) for (int i = 0; i < 4; ++i) {
      const float t = .072f + .105f * i;
      band(k, gun, t, t + .012f, .216f, .301f, .032f, .039f, -.021f, false, 7);
    }
  });
  // The plate and its carrier move together with the sacrificial bumper.
  o.plate[1] = on(sh.L, .430f, .043f);
  o.plateOn[1] = VP_BUMP_R;
  if (hi) {
    MB m(&valance);
    m.X = o.plate[1];
    m.st = rubber;
    m.roundBox({0, 0, -.024f}, {.192f, .103f, .021f}, .014f);
    m.st = gun;
    m.roundBox({0, 0, -.013f}, {.165f, .086f, .009f}, .006f);
    for (float x : {-.174f, .174f}) {
      m.st = nickel;
      m.cyl({x, 0, -.004f}, {x, 0, .002f}, .007f, .006f, 6);
    }
  }
  // Pair of rolled, obliquely cut nickel exhaust outlets with a soot-darkened inner wall.
  both(valance, [&](Pen &k) {
    MB &m = k.m;
    auto outlet = [&](float angle, float size, float off) {
      float a = cosf(angle), b = sinf(angle);
      float h = size * sgn(b) * powf(fabsf(b), .48f);
      float t = .628f + size * .127f * sgn(a) * powf(fabsf(a), .48f) + .029f * h;
      vec3 p = B(t, .302f);
      p.x -= off + .009f * h;
      p.y += .051f * h;
      return p;
    };
    auto wall = [&](Finish mat, float r0, float z0, float r1, float z1) {
      m.st = mat;
      const int N = hi ? 20 : 12;
      for (int i = 0; i < N; ++i) {
        float a = TAU * i / N, b = TAU * (i + 1) / N;
        m.quad(outlet(a, r0, z0), outlet(b, r0, z0), outlet(b, r1, z1), outlet(a, r1, z1));
      }
    };
    wall(rubber, 1.15f, -.025f, 1.08f, .026f);
    wall(gun, 1.08f, .026f, 1.f, .041f);
    wall(nickel, 1.f, .041f, .87f, .043f);
    wall(ceramic, .87f, .043f, .80f, .028f);
    wall(dark, .80f, .028f, .001f, .028f);
  });
}

void CarBuild::cab() {
  // Purpose-built Metro coachwork. Body, doors, lids, brightwork and lenses separate for damage.
  const auto &c=sh.d;
  const Finish gun=S(0x282e33,M_METAL,.31f,0,.62f),blade=S(0x60696d,M_METAL,.27f,0,.78f),
               warm=S(0xff9a28,M_GLOW,.31f,.32f),onyx=S(0x11151a,M_PLAIN,.29f);
  if(hi)pane=S(0x233541,M_PANE,.047f,0,.23f);
  seatF=S(0x313236,M_CLOTH,.52f);
  handleF=blade;
  setHelm();
  hood(2.44f,1.13f,c.bowF*.8f);
  trunk(-2.42f,-1.90f,c.bowR*.9f,.44f,c.yR+.012f);
  side4(line(.955f,.965f),line(-.17f,-.19f),line(-.18f,-.20f),line(-.985f,-1.17f,.3f,.95f,.02f),2.24f,-2.30f,gun);
  glasshouse({{{0,.065f,0},{2,-.141f,-.25f},0},{{2,-.242f,-.362f},{1,.384f,0},1}},.872f,.935f,onyx,gun);
  seats({s.seat,{-.82f,.60f,0}},.62f);
  shelf(-1.12f,.945f,.80f);
  cockpit(1.02f,-1.14f,.968f,.838f,inner);
  underside(.197f,2.4f,-2.45f,.80f);
  engineBay(1.05f,2.36f,.72f,.34f,.855f,8,0x423e36);
  boot(-2.40f,-1.70f,.70f,.42f,.93f);
  plates(.425f,.735f,VP_TRUNK,.034f);
  cabFace();
  cabTail();
  cabIdentity();
  both(o.body,[&](Pen &k){
    coachArch(k,false);
    coachArch(k,true);
    // Folded rocker and a narrow brushed return below the moving doors.
    auto sill=[&](Finish f,float y0,float y1,float z0,float z1) {
      k.m.st=f;
      k.grid(lin(-1.027f,1.157f,hi?26:9),{0,1},[&](float x,float t){
        float roll=smooth(-.69f,-1.06f,x)+smooth(.88f,1.17f,x);
        return sh.side(x,lerpM(y0,y1,t)+.012f*roll)+vec3{0,0,lerpM(z0,z1,t)+.009f*roll};
      });
    };
    sill(onyx,.154f,.175f,.016f,.085f);
    sill(blade,.175f,.195f,.085f,.078f);
    sill(gun,.195f,.24f,.078f,.044f);
    sill(onyx,.24f,.261f,.044f,.017f);
    // Air extractor behind the steering wheel arch and charge port aft.
    silkExtractor(k,1.005f,.530f,.119f,.203f,.030f,warm);
    silkExtractor(k,-2.163f,.665f,.202f,.114f,-.025f,warm);
    // Inset louvers shaped into the sail, with a bright outer edge.
    auto quarter=[&](float a,float h,float lift){
      return sh.G(sh.sC(a,h),h)+vec3{0,.35f*lift,lift};
    };
    k.m.st=dark;
    k.grid(lin(.051f,.325f,5),lin(.09f,.868f,7),[&](float a,float h){return quarter(a,h,.007f);});
    for(int j=0;j<(hi?6:3);j++){
      float a=.107f+j*(hi?.127f:.251f);
      k.m.st=j==0?blade:gun;
      k.grid(lin(.062f,.313f,5),{0,1},[&](float u,float h){return quarter(u,a+h*(hi?.086f:.154f),.021f-h*.012f);});
    }
  });
  for(int j=0;j<2;j++)pair(o.part[j?VP_DOOR_RL:VP_DOOR_FL],o.part[j?VP_DOOR_RR:VP_DOOR_FR],[&](Pen &k){
    float a=j?-.962f:-.156f,b=j?-.215f:.939f;
    silkMould(k,gun,a,b,.302f,.375f,.007f,.012f,.021f);
    if(hi)silkMould(k,blade,a+.018f,b-.019f,.357f,.367f,.018f,.002f,.004f);
    k.m.st=blade;
    k.grid(lin(j?-1.127f:a,b,hi?15:5),{.0f,.007f},[&](float x,float v){
      return sh.side(x,sh.sh(sh.uOf(x))-.058f+v,hi?.005f:.014f);
    });
  });
  mirror(sh.side(.747f,.876f),{.691f,1.008f,1.028f},{.071f,.04f,.104f},gun,blade);
  if(!hi)return;
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
    k.m.st=warm; k.m.cyl({.752f,1.010f,1.062f},{.734f,1.012f,1.112f},.0065f,.0045f,7);
  });
  // The stamped bonnet has a pair of fluted heat outlets. They leave with the lid.
  both(o.part[VP_HOOD],[&](Pen &k){
    k.hy=0;
    auto flute=[&](float a,float b,float h){
      const float x=1.392f+.48f*a+.03f*b,z=.251f+.137f*b+.061f*a;
      return sh.top(x,z)+vec3{0,h,0};
    };
    auto vent=[&](Finish f,float a,float b,float u,float v,float h,float j){
      k.m.st=f;
      k.grid(lin(a,b,5),lin(u,v,4),[&](float x,float z){return flute(x,z,lerpM(h,j,smooth(a,b,x)));});
    };
    vent(gun,0,1,0,1,.010f,.008f);
    vent(dark,.04f,.96f,.06f,.94f,.012f,.011f);
    for(int j=0;j<6;j++)vent(j==0?blade:gun,.065f+.15f*j,.162f+.15f*j,.07f,.93f,.021f,.014f);
    k.m.st=blade;
    k.grid(lin(1.365f,2.38f,25),{0,.009f},[&](float x,float b){
      return sh.top(x,.41f+.165f*(x-1.08f)+b)+vec3{0,.011f,0};
    });
  });
  cabInterior();
}

void CarBuild::cabInterior() {
  MB m(&o.body);
  const Finish gun=S(0x282f34,M_METAL,.37f,0,.49f), cream=S(0xd4c0a3,M_CLOTH,.65f),
        lit=S(0x8befeb,M_GLOW,.28f,.22f), warn=S(0xff9f2d,M_GLOW,.33f,.34f);
  // Laminated partition, payout terminal and stitched grab straps for the back seats.
  for(float side:{-1.f,1.f}){
    m.st=gun;
    m.cyl({-.35f,.48f,side*.67f},{-.38f,1.336f,side*.56f},.018f,.015f,9);
    m.st=cream;
    m.cyl({-.41f,1.04f,side*.625f},{-.42f,1.185f,side*.604f},.016f,.016f,8);
    m.st=gun;
    for(float y:{1.04f,1.185f})m.cyl({-.36f,y,side*(y>1.1f?.594f:.61f)},{-.42f,y,side*(y>1.1f?.604f:.625f)},.014f,.014f,8);
  }
  m.st=gun;
  m.cyl({-.365f,.954f,-.656f},{-.365f,.954f,.656f},.025f,.025f,10);
  MB g(&o.pane[VP_GLASS_L]);
  g.st=pane;g.quad({-.37f,.966f,-.649f},{-.37f,.966f,.649f},{-.385f,1.339f,.565f},{-.385f,1.339f,-.565f});
  m.st=trim;m.roundBox({-.383f,.891f,0},{.034f,.101f,.165f},.02f);
  m.st=dark;m.roundBox({-.412f,.897f,0},{.009f,.082f,.149f},.008f);
  for(int j=0;j<5;j++){
    m.st=j==0?warn:lit;
    m.box({-.422f,.946f-.023f*j,-.036f},{.001f,j==0?.007f:.0025f,.088f-.009f*j});
  }
  m.st=gun;m.roundBox({.795f,.987f,.060f},{.059f,.043f,.117f},.013f);
  m.st=dark;m.roundBox({.737f,.99f,.060f},{.004f,.035f,.109f},.004f);
  for(int i=0;i<8;i++){
    m.st=i<2?warn:lit;m.box({.731f,.996f,-.025f+.024f*i},{.002f,i<2?.012f:.006f,.009f});
  }
  // Rear shelf stop lamp, shielded from the occupants.
  m.st=trim;m.roundBox({-1.42f,1.024f,0},{.075f,.024f,.292f},.018f);
  MB l(&o.lit[LT_BRAKE]);l.st=S(0xff2914,M_GLOW,.24f,.62f);
  l.box({-1.496f,1.027f,0},{.003f,.009f,.27f});
}

void CarBuild::cabBeacon(Mesh &mesh, bool farShape) {
  const vec3 p = sh.roof(.39f, 0);
  const bool fine = hi && !farShape;
  MB m(&mesh);
  m.X = mTrans(p);
  const Finish phenolic = S(0x171c22, M_METAL, .34f, 0, .34f),
               nickel = S(0x818584, M_METAL, .31f, 0, .78f);
  const int steps = fine ? 3 : 1, count = 4*(steps+1);
  using Loop = std::array<vec3,16>;
  auto ring = [&](float y, float h, float w, float r) {
    Loop v{};
    for (int c=0; c<4; ++c) {
      const float x = (c==0 || c==3 ? 1.f : -1.f)*(h-r);
      const float z = (c<2 ? 1.f : -1.f)*(w-r);
      for (int j=0; j<=steps; ++j) {
        const float t = (c+float(j)/steps)*PI*.5f;
        v[c*(steps+1)+j] = {x+r*cosf(t), y, z+r*sinf(t)};
      }
    }
    return v;
  };
  Loop last = ring(-.032f,.143f,.459f,.10f);
  auto loft = [&](Loop next, Finish st) {
    m.st = st;
    for (int i=0; i<count; ++i) {
      const int j = (i+1)%count;
      m.quad(last[i],next[i],next[j],last[j]);
    }
    last=next;
  };
  if (fine) {
    loft(ring(.010f,.148f,.456f,.101f),rubber);
    loft(ring(.017f,.145f,.454f,.100f),phenolic);
    loft(ring(.021f,.139f,.449f,.098f),nickel);
  }
  loft(ring(.029f,.122f,.431f,.081f),phenolic);
  loft(ring(.161f,.100f,.391f,.067f),S(0x0d1318,M_METAL,.24f,0,.49f));
  if (fine) loft(ring(.166f,.098f,.385f,.066f),nickel);
  loft(ring(.177f,.083f,.363f,.062f),phenolic);
  const uint32_t hub=m.vert({0,.181f,0},{0,1,0},{0,0});
  for (int i=0; i<count; ++i) m.vert(last[i],{0,1,0},{last[i].x,last[i].z});
  for (int i=0; i<count; ++i) m.tri(hub,hub+1+(i+1)%count,hub+1+i);
  MB lit(&o.lit[LT_ROOF]);
  for (float face : {-1.f,1.f}) {
    const mat4 frame_ = mTrans(p+vec3{face*.1132f,.095f,0}) *
                        mQuat(qbasis({0,0,-face},{-face/6.f,1,0}));
    m.X=frame_;
    flag(m,mat4(),.569f,.125f,CarSigns::cabRoof[0],.073f);
    if (!farShape) {
      lit.X=frame_;
      flag(lit,mTrans({0,0,.0026f}),.569f,.125f,CarSigns::cabRoof[1],.46f);
    }
    if (!fine) continue;
    for (float edge : {-1.f,1.f}) {
      // Recessed optical pickups with a machined lip.
      const vec3 c{edge*.322f,0,0};
      m.st=nickel;
      m.cyl(c-vec3{0,0,.009f},c+vec3{0,0,.005f},.036f,.031f,14);
      m.st=rubber;
      m.cyl(c+vec3{0,0,.005f},c+vec3{0,0,.008f},.028f,.026f,14);
      m.st=S(0x19364b,M_METAL,.08f,0,.78f);
      m.cyl(c+vec3{0,0,.008f},c+vec3{0,0,.011f},.0175f,.014f,12);
      m.st=S(0x9fe5ee,M_GLOW,.16f,.14f);
      m.cyl(c+vec3{-.005f,.004f,.011f},c+vec3{-.005f,.004f,.012f},.004f,.004f,6);
    }
  }
  if (!farShape) for (float side : {-1.f,1.f}) {
    const mat4 x=mTrans(p+vec3{0,.095f,side*.412f})*mQuat(qbasis({side,0,0},{0,1,-side*.30303f}));
    m.X=x;
    lit.X=x;
    m.st=S(0x243b3d,M_METAL,.21f,0,.4f);
    m.box({0,0,0},{.042f,.019f,.002f});
    lit.st=S(0x65ffdc,M_GLOW,.23f,.58f);
    for (float b : {-.025f,0.f,.025f}) lit.box({b,0,.003f},{.010f,.014f,.0015f});
  }
}

void CarBuild::cabIdentity() {
  // Each half of the two-tone wrap stays attached to its own door.
  auto stripe = [&](Pen &k, float a, float b, float c, float d, float y0, float y1, Finish ink, float lift) {
    k.m.st=ink;
    const bool broad = fabsf(b-a)>.20f;
    k.grid(lin(0,1,broad ? (hi?20:7) : 2),lin(0,1,y1-y0>.03f ? (hi?14:7) : 1),[&](float u,float v) {
      return sh.side(lerpM(lerpM(a,c,v),lerpM(b,d,v),u),lerpM(y0,y1,v),hi ? lift : lift+.010f);
    });
  };
  const Finish carbon=S(0x14191c,M_METAL,.37f,0,.20f), orange=S(0xe85a16,M_PLAIN,.40f);
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k) {
    stripe(k,-.158f,.887f,-.169f,.777f,.424f,.743f,carbon,.004f);
    stripe(k, .903f,.931f,.793f,.821f,.424f,.743f,carbon,.004f);
    stripe(k,-.158f,.896f,-.158f,.893f,.402f,.412f,orange,.004f);
  });
  pair(o.part[VP_DOOR_RL],o.part[VP_DOOR_RR],[&](Pen &k) {
    stripe(k,-.803f,-.198f,-.913f,-.208f,.424f,.743f,carbon,.004f);
    stripe(k,-.855f,-.824f,-.965f,-.934f,.424f,.743f,carbon,.004f);
    stripe(k,-.789f,-.198f,-.792f,-.198f,.402f,.412f,orange,.004f);
  });
  for(int lr : {1,-1}) {
    decal(o.part[lr>0 ? VP_DOOR_FR : VP_DOOR_FL],sh.uOf(.309f),.586f,.833f,.214f,
          CarSigns::cabDoor,lr,.024f,{1,1,1},hi?.008f:.020f,hi?11:5);
    decal(o.part[lr>0 ? VP_DOOR_RR : VP_DOOR_RL],sh.uOf(-.515f),.586f,.443f,.232f,
          CarSigns::cabMedal,lr,.022f,{1,1,1},hi?.008f:.020f,hi?8:4);
  }
  cabBeacon(o.body,false);
}

} // namespace HAL
