// Camera-local atmospheric perspective. These are linear-light sky and
// haze values, independent of the clock and the street light grid. Mix
// neighbouring districts continuously so a road never crosses a grade cut.
static NightLight nightLight(vec3 eye) {
  // Ambient skylight, near-horizon aerosol, lamp tint, thickness.
  static const NightLight districts[]={
    {{.047f,.066f,.094f},{.096f,.078f,.050f},{1.17f,.99f,.71f},.80f}, // Spire
    {{.045f,.059f,.105f},{.092f,.039f,.070f},{1.09f,.83f,1.08f},.95f},
    {{.041f,.076f,.097f},{.085f,.069f,.053f},{1.13f,.98f,.79f},1.f},
    {{.047f,.060f,.079f},{.112f,.060f,.034f},{1.20f,.83f,.64f},1.42f},
    {{.045f,.068f,.090f},{.092f,.068f,.052f},{1.06f,1.f,.82f},1.06f},
    {{.038f,.075f,.113f},{.040f,.081f,.115f},{.79f,1.03f,1.14f},.79f},
    {{.039f,.079f,.081f},{.054f,.097f,.064f},{.88f,1.11f,.88f},1.4f},
    {{.040f,.058f,.102f},{.076f,.059f,.087f},{1.04f,.86f,1.08f},1.60f},
    {{.041f,.072f,.095f},{.042f,.077f,.099f},{.91f,1.f,1.1f},1.19f},
    {{.043f,.064f,.101f},{.078f,.053f,.071f},{1.08f,.96f,.86f},1.18f},
    {{.045f,.058f,.080f},{.127f,.054f,.031f},{1.26f,.80f,.63f},1.64f},
    {{.038f,.057f,.095f},{.070f,.057f,.105f},{.91f,.86f,1.24f},1.93f}
  };
  static_assert(sizeof districts / sizeof *districts==sizeof hHub / sizeof *hHub);
  NightLight result{};
  float sum=0;
  for(int i=0;i<12;i++){
    const auto &s=districts[i];
    float x=eye.x-hHub[i].x,z=eye.z-hHub[i].y;
    float f=16000.f/(16000.f+x*x+z*z);
    f*=f;
    sum+=f;
    result.sky+=s.sky*f;result.haze+=s.haze*f;
    result.lamp+=s.lamp*f;result.depth+=s.depth*f;
  }
  float k=1.f/sum;
  return {result.sky*k,result.haze*k,result.lamp*k,result.depth*k};
}