// What the replay needs to redraw a vehicle.
struct VehS {
  Tune tune{};
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  vec4 blood{};  // x: how much blood is on the body, yzw: the last splash in the body frame
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1, crew = 0;
};
// Only the two factory liveries reserved for a crew use the special parts.
static bool signatureRide(const VehS &o);
struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst(). From 1000 on it is rubble, one of Arms' kinds, and dent its size in 1/1000
static const int DEB_N = 320;

