// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
  inline static vec4 side, tail;
  static void paint() {
    side = gAtlas.add(620, 150, [](Paint &p) { p.text("POLICE", F_FUTURA, 132, 310, 34, 0xf2f4f8, 600); });
    tail = gAtlas.add(300, 110, [](Paint &p) { p.text("AIR 4", F_HELV, 84, 150, 28, 0xf2f4f8, 280); });
  }
};
