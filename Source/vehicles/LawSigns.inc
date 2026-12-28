// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
  inline static vec4 side, tail;
  static void paint() {
    side = gAtlas.add(620, 150, [](Paint &p) { p.text("H C P D", F_FUTURA, 114, 310, 42, 0xf2f4f8, 592); });
    tail = gAtlas.add(300, 110, [](Paint &p) { p.text("AIR 4", F_HELV, 84, 150, 28, 0xf2f4f8, 280); });
  }
};
