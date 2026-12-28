// Camera-local atmospheric perspective. These are linear-light sky and
// haze values, independent of the clock and the street light grid. Mix
// neighbouring districts continuously so a road never crosses a grade cut.
static NightLight nightLight(vec3 eye) {
  // Ambient skylight, near-horizon aerosol, lamp tint, thickness.
  static const NightLight districts[]={
    {{.043f,.068f,.114f},{.104f,.081f,.041f},{1.21f,1.05f,.81f},.76f}, // gold on blue steel
    {{.060f,.051f,.116f},{.113f,.028f,.075f},{1.21f,.76f,1.15f},1.02f}, // Lantern Row
    {{.032f,.082f,.094f},{.085f,.073f,.041f},{1.23f,1.01f,.73f},.97f}, // Lowmarket
    {{.044f,.058f,.082f},{.141f,.059f,.025f},{1.31f,.85f,.63f},1.37f}, // Rustline
    {{.054f,.065f,.099f},{.106f,.064f,.052f},{1.12f,1.01f,.83f},1.09f}, // Stacks
    {{.032f,.078f,.121f},{.030f,.087f,.124f},{.78f,1.07f,1.25f},.77f}, // Glassworks
    {{.031f,.086f,.077f},{.046f,.109f,.062f},{.85f,1.17f,.83f},1.35f}, // Greenhollow
    {{.031f,.057f,.104f},{.083f,.058f,.092f},{1.19f,.89f,1.02f},1.49f}, // Blackwater
    {{.028f,.078f,.095f},{.036f,.091f,.103f},{.81f,1.13f,1.14f},1.16f}, // The Current
    {{.041f,.062f,.113f},{.089f,.048f,.070f},{1.22f,.95f,.89f},1.04f}, // The Span
    {{.044f,.056f,.083f},{.154f,.052f,.020f},{1.32f,.79f,.58f},1.57f}, // Cinderfields
    {{.043f,.052f,.116f},{.075f,.052f,.131f},{.94f,.84f,1.32f},1.77f}, // Drowned Quarter
    {{.028f,.078f,.085f},{.108f,.078f,.041f},{1.34f,.93f,.57f},1.56f}, // Old Town
    {{.033f,.066f,.112f},{.054f,.078f,.121f},{.81f,1.04f,1.22f},1.29f}  // Rookery
  };
  static_assert(sizeof districts / sizeof *districts==sizeof hHub / sizeof *hHub);
  NightLight result{};
  float sum=0;
  for(int i=0;i<DS_COUNT;i++){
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