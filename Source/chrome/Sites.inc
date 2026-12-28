// The open side of every surgery faces +Z. Coordinates are centre and half
// span of an existing hArcade bay, measured at its masonry face. The working
// floor, staff, collision, signage and map all derive from that lease.
namespace ChromeArt {
struct Site {
  vec3 wall;
  float half;
  const char *house;
  unsigned light, shell, hair;
  vec3 base=wall+vec3{0,0,1.06f};
  bool owns(vec3 a,vec3 normal,float width)const{
    return normal.z>.999f && fabsf(width-2.f*half)<.02f && len2(a-wall)<.0001f;
  }
};
static const Site sites[] = {
  {{64,CURB,296},        4.00f, "Blue Vein",   0x47fce2,0x19555e,0x52d2c7},
  {{746.25f,CURB,-229},  5.75f, "Second Kiss", 0xff548d,0x662543,0x371b2d},
  {{-419.5f,CURB,197},   7.50f, "Cold Forge",  0xffa43e,0x73432a,0x1d2125},
  {{1164.5f,CURB,-665},  5.50f, "Aftercare",   0x89c7ff,0x415677,0xede4dc},
  {{-419.5f,CURB,630},   7.50f, "Tidepool",    0xbe96ff,0x483e71,0xd78ada}
};
static constexpr int count = int(std::size(sites));
static vec3 point(int i) {return sites[i].base+vec3{0,0,1.90f};}
static const char *name(int i) {return sites[i].house;}
static unsigned accent(int i) {return sites[i].light;}
}
