#include "vehicles/Builder.hpp"
namespace HAL {
#include "vehicles/QuarterMotors.inc"
#include "vehicles/Foundry.inc"
#include "vehicles/Velocity.inc"
template<class Coach> static void assembleRoad(int k, VehicleMeshes &q) {
  CarDef d = Coach::profile(k);
  for (int l = 0; l < 2; l++) {
    Coach b(k, l, d, q.m[l]);
    b.assemble();
    // Bake proximity to the wheel return, sill and downward-facing lips.
    // No projected detail is anchored to the ground or to the camera.
    auto finish=[&](Mesh &m){
      for(Vtx &v:m.v)if(v.c[3]==255 && (v.m[0]==M_CARPAINT||v.m[0]==M_METAL)){
        float cavity=.012f;
        if(k==VK_CIVIC && v.m[0]==M_CARPAINT){
          for(int j=0;j<3;++j)v.c[j]=uint8_t(.84f*v.c[j]);
          v.m[1]=MB::b8(.265f);
        }
        if(v.m[0]==M_CARPAINT){
          for(bool rear:{false,true}){
            float x=v.p.x-(rear?d.axR:d.axF), y=std::max(0.f,v.p.y-d.wy_(rear));
            float edge=fabsf(sqrtf(x*x+y*y)-d.ra_(rear));
            cavity+=.20f*(1.f-smooth(.002f,.065f,edge))*smooth(.55f,.81f,fabsf(v.p.z)/VEH[k].half.z);
          }
          cavity+=.10f*(1.f-smooth(.0f,.19f,v.p.y-d.y0))+.105f*sat(-v.n.y);
        }
        v.c[3]=MB::b8(1-std::min(.47f,cavity));
      }
    };
    CarModel &m=q.m[l];
    finish(m.body);for(auto &p:m.part)finish(p);for(auto &p:m.club)finish(p);
  }
  CarModel f;
  Coach(k, 1, d, f).distant(q.far);
  makeWheels(k,q);
}

// Share the exact production outline with the removable garage panels.
CarDef underProfile(int k){
  if(k>=VK_PEBBLE && k<=VK_REVUE)return FoundryCoach::profile(k);
  if(k>=VK_KITE && k<=VK_OBERON)return VelocityCoach::profile(k);
  return QuarterCoach::profile(k);
}

void makeVehicle(int k, VehicleMeshes &q) {
  if(k>=VK_PEBBLE && k<=VK_REVUE) assembleRoad<FoundryCoach>(k,q);
  else if(k>=VK_KITE && k<=VK_OBERON) assembleRoad<VelocityCoach>(k,q);
  else assembleRoad<QuarterCoach>(k,q);
}

void plateDecal(MB &b,int i) {
CarBuild::flag(b, mTrans({0, 0, .0015f}), .305f, .152f, CarSigns::plate[i], .01f);
}

Mesh makeLotCar(int kind) {
    const bool van = kind == VK_VAN;
    const auto &s = VEH[kind];
    const CarDef d = CarBuild::defOf(kind);
    CarModel parts;
    CarBuild car(kind, 1, d, parts);
    const BodySkin &sh = car.sh;
    Mesh mesh;
    car.both(mesh, [&](Pen &p) {
      p.m.st = car.paint;
      p.grid(lin(0, sh.L, 18), {0, 1, 2}, [&](float u, float v) {
        const float h = sh.sh(u) - d.rs;
        return sh.tub(u, v < 1 ? lerpM(d.y0, h, v) : lerpM(h, sh.wTop(u), v - 1));
      });
      auto side = [&](float a, float b, Finish f) {
        p.m.st = f;
        p.grid({a, b}, {0, 1}, [&](float u, float v) { return sh.G(u, v); });
      };
      side(0, .04f, car.paint);
      side(.04f, van ? .31f : .45f, car.pane);
      if (van)
        side(.31f, 1, car.paint);
      else {
        side(.45f, .50f, car.trim);
        side(.50f, .86f, car.pane);
        side(.86f, 1, car.paint);
      }
      const float y = van ? .74f : .61f, r = s.wheelR;
      auto nose = [&](float u, float v) { return car.F(u, v, -.036f); };
      auto tail = [&](float u, float v) { return car.B(u, v, -.045f); };
      p.m.st = car.dark;
      p.grid({0, van ? .53f : .26f}, {y - .055f, y + .055f}, nose);
      if (van) {
        p.m.st = car.trim;
        p.grid({0, .60f, 1.06f}, {.34f, .60f}, nose);
        p.grid({0, .80f, 1.03f}, {.34f, .59f}, tail);
        p.m.st = car.pane;
        p.grid({.08f, .85f}, {.18f, .8f}, [&](float z, float h) { return sh.screen(true, z, h) - vec3{.026f, 0, 0}; });
      } else
        p.grid({0, .56f}, {.26f, .36f}, nose);
      p.m.st = S(0xdce3e6, M_METAL, .21f, 0, .62f);
      p.grid({van ? .56f : .35f, .76f}, {y - .055f, y + .055f}, nose);
      p.m.st = S(0xe19a20, M_PLAIN, .29f);
      p.grid({.76f, 1.02f}, {y - .055f, y + .055f}, nose);
      p.m.st = S(0xa81418, M_PLAIN, .24f);
      p.grid({van ? .91f : .42f, 1.04f}, {van ? .66f : .72f, van ? 1.04f : .87f}, tail);
      if (!van) {
        p.m.st = S(0xe8e5df, M_PLAIN, .3f);
        p.grid({.42f, .71f}, {.66f, .72f}, tail);
      }
      for (float x : {s.axF, s.axR}) {
        p.m.st = S(0x151619, M_RUBBER, .89f);
        p.m.cyl({x, r, s.track - .1f}, {x, r, s.half.z + .012f}, r, r, 8);
        p.m.st = van ? car.trim : car.alu;
        p.turnFlat({x, r, s.half.z + .022f}, {r * .56f, 0, 0}, {0, r * .56f, 0}, 8);
      }
    });
    Pen p(&mesh);
    p.hy = 0;
    p.m.st = car.paint;
    p.grid({0, .5f, 1}, {-1, 0, 1}, [&](float u, float v) { return sh.roof(u, v); });
    for (bool rear : {false, true}) {
      p.m.st = van && rear ? car.paint : car.pane;
      p.grid({-1, 0, 1}, {0, 1}, [&](float u, float v) { return sh.screen(rear, u, v); });
      if (van && rear) continue;
      p.m.st = car.paint;
      p.grid({0, 1}, {-1, 0, 1}, car.lid(rear, rear ? -s.half.x + .3f : s.half.x - .34f, rear ? d.C[0].x : d.A[0].x, rear ? -d.bowR : d.bowF, 0));
    }
    return mesh;
}

} // namespace HAL
