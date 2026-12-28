
// The helpers of the picture: one crew for everything that can be split. Pieces are taken in the order they came in, each writes only into places of its own, and whoever waits
// for them takes part instead of sleeping. On machines with few cores there are no helpers and the main thread does it all in wait().
struct Team {
  struct Job {
    void (*run)(void *who, int k);
    void *who;
    int k, *left;
  };
  static const unsigned ROOM = 1024;
  std::mutex guard;
  std::condition_variable news, over;
  std::vector<std::thread> crew;
  Job ring[ROOM];
  unsigned in = 0, out = 0;
  int idle = 0, waiting = 0;
  bool hired = false, stop = false, called = false;  // called: one of the idle is on his way. He calls the next if there is more to do, so that the sender need not
  static int hands() {  // how many helpers this machine can spare
    const unsigned cores = std::thread::hardware_concurrency();
    return cores >= 12 ? 5 : cores >= 8 ? 4 : cores >= 6 ? 3 : cores >= 4 ? 2 : 0;
  }
  void hire() {
    hired = true;
    for (int i = 0, n = hands(); i < n; i++) try {
      crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        while (!stop)
          if (!one(l)) {
            idle++;
            news.wait(l);
            idle--;
            called = false;
          }
      });
    } catch (const std::system_error &) {
      break;  // whoever waits does the work of those who did not come
    }
  }
  bool one(std::unique_lock<std::mutex> &l) {
    if (in == out) return false;
    const Job j = ring[out++ % ROOM];
    const bool more = in != out && idle > 0 && !called;
    called |= more;
    l.unlock();
    if (more) news.notify_one();
    j.run(j.who, j.k);
    l.lock();
    if (--*j.left == 0 && waiting) over.notify_all();
    return true;
  }
  // left counts what has been sent and is not done yet. It belongs to the sender, and only the team touches it. urgent: before everything else that waits.
  void send(void (*run)(void *, int), void *who, int k, int &left, bool urgent = false) {
    std::unique_lock<std::mutex> l(guard);
    if (!hired) hire();
    ++left;
    if (in - out == ROOM) one(l);
    ring[(urgent ? --out : in++) % ROOM] = {run, who, k, &left};
    const bool wake = idle > 0 && !called, tell = waiting > 0;
    called |= wake;
    l.unlock();
    if (wake) news.notify_one();
    if (tell) over.notify_all();
  }
  void wait(int &left) {
    std::unique_lock<std::mutex> l(guard);
    while (left > 0)
      if (!one(l)) {
        waiting++;
        over.wait(l, [&] { return left <= 0 || in != out; });
        waiting--;
      }
  }
  ~Team() {
    {
      std::lock_guard<std::mutex> l(guard);
      stop = true;
    }
    news.notify_all();
    for (auto &t : crew) t.join();
  }
};
static Team gTeam;
// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
static const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; vec4 uProbe[3]; mat4 uLampM[6]; vec4 uLampK[6]; vec4 uTurf[12],uTurfC[12]; };
#define uSun uSunT.xyz
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
#define uIndoor uProbe[0].w
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat; uniform usampler2D uLIdx;
// The table of lamps, four rows each: place and 1 / reach^2, colour and cone, direction and whether it is a headlight, half a tube.
#ifdef LAMPROWS
layout(std140) uniform Lamps{ vec4 uLRow[1920]; };
vec4 lampRow(int k,int i){ return uLRow[i*4+k]; }
#else
vec4 lampRow(int k,int i){ return texelFetch(uLDat,ivec2(k,i),0); }
#endif
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float ign(vec2 p,float f){ p+=5.588238*mod(f,64.); return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }      // even noise for pixel p of picture f
// The thin sheet beside the picture: a normal in two numbers, and in the third how rough a surface is and how much it mirrors.
vec2 octE(vec3 n){ n/=abs(n.x)+abs(n.y)+abs(n.z); vec2 p=n.y>=0.?n.xz:(1.-abs(n.zx))*(step(vec2(0.),n.xz)*2.-1.); return (p*511.+512.)/1023.; }
vec3 octD(vec2 e){ vec2 p=(e*1023.-512.)/511.; vec3 n=vec3(p.x,1.-abs(p.x)-abs(p.y),p.y); if(n.y<0.) n.xz=(1.-abs(n.zx))*(step(vec2(0.),n.xz)*2.-1.); return normalize(n); }
vec2 glossOf(vec4 g){ float k=floor(g.b*1023.+.5); vec2 r=vec2(floor(k/32.),mod(k,32.))/31.; return vec2(r.x,r.y*r.y); }
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  return c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1);
}
// Light from all round (Renderer::Probe). uEnv: what a mirror sees, blurrier in each level as a rougher surface sees it. uIrr: what falls on a matt surface.
uniform samplerCube uEnv,uIrr;
vec3 envAt(vec3 d,float rough,float y){
  if(uIndoor<.5) d.y*=1.+max(y-6.,0.)*.016;        // higher up the street below sinks away
  return textureLod(uEnv,d,rough*4.).rgb; }
// Below ground the probe stands in a box: a ray from p is followed to the wall it meets, and looked up from the middle of the probe.
vec3 roomRay(vec3 p,vec3 d){ if(uIndoor<.5||any(lessThan(p,uProbe[1].xyz-.3))||any(greaterThan(p,uProbe[2].xyz+.3))) return d; vec3 e=d+1e-5*(step(0.,d)*2.-1.),k=max((uProbe[1].xyz-p)/e,(uProbe[2].xyz-p)/e); return p+d*max(min(k.x,min(k.y,k.z)),0.)-uProbe[0].xyz; }
// The picture for the probe in the city, from a point low in a street: sky, plus a believable canyon near the horizon with its windows lit at night.
vec3 cityAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  float w=mix(.004,.25,rough), b=1.-smoothstep(top-w,top+w,d.y);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough)), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=mix(vec3(.022,.52,.86),vec3(.91,.047,.35),step(.58,h11(id*3.1)))*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-(d*uFog.x*h+uFog.z*(1.-exp(-d/170.))*min(h,1.))*(1.-.67*uNight*(1.-smoothstep(8.,85.,d)))); }
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- how a rough surface throws light back: GGX with the height-correlated shadowing of Smith ----
float ggxV(float nl,float nv,float a2){ return .5/max(nl*sqrt(nv*nv*(1.-a2)+a2)+nv*sqrt(nl*nl*(1.-a2)+a2),1e-4); }
vec3 gF0=vec3(.04);                                // what the surface at hand mirrors at right angles, for lamps()
#ifdef P_BASE
float gCoat=0.; vec3 gShine=vec3(0.);              // cars: whether there is clear coat over the paint, and how the lamps shine in it
#endif
float gFilm=0.;                                   // how wet the ground at hand is: there lamps leave narrow streaks that fade to the sides, not a white field cut off at the top
#ifdef LAMPSHADE
uniform sampler2DArrayShadow uLampSh;
// How much of the lamp in layer l of the shadow maps reaches p. uLampK: how wide a texel is a metre from the lamp, how much the shadow counts, and for a tube or a globe the two numbers that turn a distance into a depth.
float lampShade(int l,vec3 p,vec3 n){
  mat4 M=uLampM[l]; vec4 q=uLampK[l],h=M*vec4(p,1.); if(h.w<.05) return 1.;
  float px=1./float(textureSize(uLampSh,0).x),tx=2.*px*h.w*q.x; h=M*vec4(p+n*(tx*1.22+.004),1.); vec3 t=h.xyz/h.w*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.497||t.z>=1.) return 1.;
  float an=ign(gl_FragCoord.xy,uProbe[1].w)*6.2832,r=0.,w=px*clamp(.037/max(tx,.004),1.12,3.4),z=float(l),far_=0.,ref=t.z-.00012; int N=6; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  const vec2 K[7]=vec2[7](vec2(.707,.0),vec2(-.903,.827),vec2(.138,-1.575),vec2(1.138,1.485),vec2(-2.089,-.369),vec2(1.979,-1.259),vec2(-.662,2.462)),Z[3]=vec2[3](vec2(.005,.0),vec2(-.0075,.01299),vec2(-.0075,-.01299));
  if(q.x>1.){      // a tube or a globe, not a narrow beam: what hangs close under it throws an edge half a metre wide, what stands on the floor a crisp one
    float half_=.5+.5*(q.z+q.w/(h.w*.64)); for(int k=0;k<3;k++) far_+=(1.-texture(uLampSh,vec4(t.xy+R*Z[k],z,half_)))/3.;
    if(far_>0.){ N=7; w=mix(w,.021,far_); ref=min(ref,.5+.5*(q.z+q.w/(h.w*(1.-.09*far_)))); } }
  R*=w*inversesqrt(float(N)); for(int k=1;k<4;k++) r+=texture(uLampSh,vec4(t.xy+R*K[N-k],z,ref));      // three on the rim agree nearly everywhere; the others are for the edges
  if(r>0.&&r<3.){ for(int k=N-4;k>=0;k--) r+=texture(uLampSh,vec4(t.xy+R*K[k],z,ref)); r/=float(N); } else r/=3.;
  return mix(1.,r,q.y*(1.-smoothstep(.44,.497,m))); }
#endif
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; uvec4 four=texelFetch(uLIdx,ivec2(c.x*6,c.y),0); if(four.x==0u||p.y>float(four.x)*.03125-1024.) return;      // the first number of a cell says how high its lights reach
  float a=max(rough*rough,.02),a2=a*a,fv=dot(n,v),nv=clamp(abs(fv),.03,1.),seen=smoothstep(-.20,.06,fv),f9=min(1.,.06+1.5*(1.-rough)); bool low=uIndoor>.5; vec3 R=reflect(-v,n);      // seen: a fold that leans away from the eye shows it no glint. f9: how much a surface mirrors at a grazing look; wool never becomes a mirror
  for(int k=1;k<24;k++){ four=four.yzwx; if((k&3)==0) four=texelFetch(uLIdx,ivec2(c.x*6+(k>>2),c.y),0); uint q=four.x; if(q==0u) return; int i=int(q&1023u)-1;      // bits 10 to 12: 1 + its layer in the shadow maps, 13: a beam that does not point straight down, 15: a tube, whose half is less than .08 of its reach
    vec4 A=lampRow(0,i); vec3 L=A.xyz-p,S=L,T=S; float tt=0.; if(q>32767u){ if(dot(L,L)*A.w>1.17) continue; T=lampRow(3,i).xyz; tt=dot(T,T); }
    if(tt>0.){ L+=T*clamp(-dot(L,T)/tt,-1.,1.); float rt=dot(R,T); S+=T*clamp((dot(R,S)*rt-dot(S,T))/max(tt-rt*rt,1e-4),-1.,1.); }      // a tube lights from its nearest point and shines from the one that comes closest to the mirrored ray
    float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; L*=inversesqrt(d2+1e-4); float nl=dot(n,L); if(nl<=-wrap&&(tt<=0.||dot(n,S)<=0.)) continue; vec4 B=lampRow(1,i);      // out of reach or behind the surface: nothing more to read
    float at=low?w*w*1.5/(1.+d2*A.w*18.):w*w*1.075/(1.+d2*A.w*9.5),gz=low?0.:.22,hi=low?mix(6.,1.,smoothstep(.08,.40,A.w)):6.;      // below ground the light falls with the square of the distance; up in the streets it reaches further than that. A small light held close makes no glint, or wool would sparkle
    if(B.w>0.){ vec4 D=vec4(0.,-1.,0.,0.); if((q&8192u)!=0u) D=lampRow(2,i); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):low?smoothstep(0.,.88,c)*(.27+.66*c*c)*(.16+.84*d2/(d2+22.))*smoothstep(.2,.9,d2)*(A.w<.0004?1.-.5*max(n.y,0.):1.):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=1.8; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
#ifdef LAMPSHADE
    int z=int(q>>10u)&7; if(z>0&&nl>-wrap&&at*lum(B.rgb)>.012){ at*=lampShade(z-1,p,nl>0.?n:-n); if(at<.002) continue; }
#endif
    if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(tt>0.){ L=normalize(S); nl=dot(n,L); }
    if(nl>0.){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.,f=1.-clamp(dot(v,H),0.,1.); f=f*f*f*f*f; float x=a2/(dd*dd)*ggxV(nl,nv,a2); spe+=B.rgb*(gF0*(1.-f)+max(gF0,vec3(f9))*f)*(at*nl*seen*mix(min(x,hi),x*hi/(x+hi*26.),gFilm));
#ifdef P_BASE
      if(gCoat>0.){ dd=nh*nh*(4e-4-1.)+1.; x=4e-4/(dd*dd)*ggxV(nl,nv,4e-4); gShine+=B.rgb*((.04+.96*f)*at*nl*seen*min(x,hi)); }
#endif
    } }
}
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d); if(f<=0.||uNight<=.01) return 0.; vec2 q=p.xz; float in_=step(-1770.,q.x)*step(q.x,1670.),lo=p.y; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return f*uNight*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
vec4 river(vec2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; vec4 a=texture(uWave,(p+w*1.7)/11.),b=texture(uWave,(p.yx*vec2(1.,-1.)+w.yx*2.6)/37.+.3),c=texture(uWave,(p+w*4.1)/131.+.6); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w > 0: use it, w - 1: wiper travel) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
static const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
#ifdef COLOUR
layout(location=15) in vec4 aCoat;
#ifdef P_BASE
flat out vec4 vCoat;
#endif
layout(location=14) in vec4 aBlood;  // car blood: x amount, yzw last splash in the body frame
#endif
uniform mat4 uVP; uniform vec2 uClipDepth; uniform sampler2D uDef; uniform float uGust;
invariant gl_Position;      // the main view lays down the depth first: both programs have to agree to the last bit
#if defined(COLOUR)&&!defined(LOW)
// The same place a picture ago: the instance's rows then, and for the mesh that is built anew each time how far each vertex has come, in units of 4 m.
layout(location=10) in vec4 aJ0; layout(location=11) in vec4 aJ1; layout(location=12) in vec4 aJ2; layout(location=13) in vec4 aWas; uniform mat4 uVPw; uniform float uGustW; out vec3 vWas;
#endif
vec3 sway(vec3 w,float g){ float a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); return w; }      // foliage stirs in the wind
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC; out vec4 vBlood;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK; out float vRecess;
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5);
  if(aDef!=0.){  // 0 rigid, -1 sweeping, positive rows carry collision damage
#if defined(P_BASE) || (!defined(COLOUR) && !defined(CUTDEPTH))
    // The spindle turns in the plane of the screen. Follow the actual glass along its normal, then dent both together.
    if(aC.a<1.5/255.){
      int side=int(aC.a*255.+.5);
      vec4 h=texelFetch(uDef,ivec2(side,int(aUV.y)),0);
      vec2 axis=vec2(h.y,-h.x);
      if(aDef>.5 && aUV.x>2.5) p.xy+=.0004*axis;  // leave clearance for the creases in a damaged screen
      if(aTint.w>1.){
        vec4 b=textureLod(uDef,(aUV+vec2(.5,aTint.w-.5))/vec2(textureSize(uDef,0)),0.);
        vec2 r=normalize(b.zw);
        mat2 turn=mat2(r.y-1.,r.x,-r.x,r.y-1.);
        vec2 d=turn*(vec2(p.z,dot(p.xy,h.xy))-h.zw),k=turn*vec2(n.z,dot(n.xy,h.xy));
        p.z+=d.x; p.xy+=h.xy*d.y+axis*b[side];
        n.z+=k.x; n.xy+=h.xy*k.y;
      }
    }
#endif
    if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); }
  }
  vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12) w.xyz=sway(w.xyz,uGust);
  gl_Position=uVP*w;
  // Far from the world origin the two translated rows of VP round differently.
  // For a perspective view w is already -eye.z. Project z from that same value
  // so nearby layers keep their ordering while the camera turns.
  if(uClipDepth.x!=0.) gl_Position.z=fma(uClipDepth.x,gl_Position.w,uClipDepth.y);
#if defined(COLOUR)&&!defined(LOW)
  vec4 q0=vec4(p-aWas.xyz*4.,1.); vec3 w0=vec3(dot(aJ0,q0),dot(aJ1,q0),dot(aJ2,q0)); if(m==12) w0=sway(w0,uGustW); vWas=(uVPw*vec4(w0,1.)).xyw;
#endif
#ifdef COLOUR
  vBlood=aBlood;
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),m>=31?aC.a:amt); vec3 c=aC.rgb; if((m==17&&aTint.w>0.)||aTint.w<0.) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vCoat=aCoat;
  vB=aP; vK=sq; vRecess=(aC.a>.49 && aC.a<.998)?1.-aC.a:0.;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|int(aM.z*255.+.5)<<16;
  // A metallic finish belongs to the whole car. Dirt and light can change the
  // albedo across a panel, so only the original tint selects the paint type.
  if(m==17&&aTint.w>0.&&max(aTint.r,max(aTint.g,aTint.b))<.88&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24;
  if(aDef>.5) vId|=1<<25;  // bent body
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
)GLSL";

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
static const char *LEAF_GLSL = R"GLSL(
uniform sampler2DArray uLeaf;
float leafLayer(float par,float metres){ return par>.75?2.:par>.4?3.:par>.15?4.:metres>1.15?0.:1.; }
vec2 leafUV(vec2 uv,float par){ if(par>.75) return uv; vec2 k=floor(uv),f=uv-k; float h=fract(sin(dot(k,vec2(12.98,78.23)))*437.5); if(h>.5) f.x=1.-f.x; if(fract(h*7.)>.5) f.y=1.-f.y; return f; }
)GLSL";

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
static const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId; in vec4 vBlood;
#ifdef P_BASE
flat in vec4 vCoat;
in vec3 vB; in vec3 vK; in float vRecess; uniform sampler2D uEnamel;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
#ifndef LOW
layout(location=1) out vec2 oV; layout(location=2) out vec4 oG; in vec3 vWas; uniform vec3 uJit;        // how far this point moved on the screen; normal, roughness and mirror share. uJit: shift of this picture in uv, and its number if pictures are smoothed over time
vec3 gN=vec3(0.); float gR=1.,gS=0.;                // what shade() leaves for the sheet
#endif
uniform sampler2DArray uAtlas,uGrain; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(roomRay(vP,d),r,vP.y)
#if defined(P_PANE) || defined(P_BASE)
#ifndef LOW
uniform samplerCube uCarCity; uniform float uCarStrength; uniform vec3 uCarAt;
// World-space ray against a radial depth field. March in metres, then
// bisect the first crossing of a surface. Sky, occlusions and the far side
// of a discontinuity fall back to the uncorrected reflection.
vec3 districtTrace(vec3 origin,vec3 ray, float rough) {
  vec3 delta=origin-uCarAt;
  float t=.055, prev=0., level=clamp(.24+rough*11.,.4,4.7);
  vec3 result=ray;float correction=0.;
  float start=length(delta);
  if(start>.08&&start<25.){
    for(int i=0;i<16;++i){
      vec3 v=delta+t*ray;
      float radius=length(v);
      float surface=textureLod(uCarCity,v,0.).a-2.;
      if(surface<.01) { prev=t;t=t*1.72+1.6; if(t>120.)break;continue; }
      float gap=surface-radius;
      if(gap<.035){
        if(i==0)break;
        float a=prev,b=t;
        for(int j=0;j<5;++j){
          float mid=(a+b)*.5;
          vec3 q=delta+ray*mid;
          float d=textureLod(uCarCity,q,0.).a-2.;
          if(d>.0 && d<length(q)+.025)b=mid;else a=mid;
        }
        vec3 h=delta+ray*b;
        float err=abs(textureLod(uCarCity,h,0.).a-2.-length(h));
        float trust=(1.-smoothstep(.06,.42+length(h)*.035,err))*smoothstep(.23,.71,dot(normalize(h),ray));
        result=normalize(h); correction=trust;
        break;
      }
      prev=t; t+=clamp(gap*.79,.105,1.3+t*.78);
      if(t>165.)break;
    }
  }
  vec3 base=textureLod(uCarCity,ray,level+.35).rgb;
  vec3 hit=textureLod(uCarCity,result,level).rgb;
  return min(mix(base,hit,.87*correction),vec3(7.5));
}
#endif
vec3 bodyReflection(vec3 ray,float rough){
  vec3 horizon=ENV(ray,rough);
#ifndef LOW
  if(uCarStrength>0.){
    vec3 delta=vP-uCarAt; float nearCar=1.-smoothstep(5.,23.,length(delta));
    if(nearCar>0.){
      vec3 city=districtTrace(vP,ray,rough);
      return mix(horizon,city,nearCar*uCarStrength*.94);




    }
  }
#endif
  return horizon;
}
#endif
vec3 projOn(vec3 v,vec3 n){ return v-n*dot(v,n); }
// ---- the grain of surfaces, see struct Grain. xy: slope, z: roughness, w: tone, 1 leaves the colour alone. Metres across one picture stand in the comments ----
const float G_GLAZE=0.,G_BRICK=1.,G_CONCRETE=2.,G_ASPHALT=3.,G_SLAB=4.,G_STONE=5.,G_TERRAZZO=6.,G_PAINT=7.,G_BRUSHED=8.,G_RUST=9.,G_WOOD=10.,G_CLOTH=11.,G_LEATHER=12.,G_PORES=13.,G_FLESH=14.,G_GRIME=15.;      // .6 .5 1.5 .9 1.5 1 .6 .8 .5 .8 1 .05 .12 .05 .25
vec4 gr(vec2 p,float l){ vec4 gt=texture(uGrain,vec3(p,l)); return vec4(gt.rg*2.-1.,gt.b,gt.a*2.); }
// How place and texture place change from pixel to pixel. Taken once at the start, where all four pixels of a block run together: inside a branch that a neighbour has not
// taken a derivative is anything at all, on some cards not even a number.
vec3 gPx,gPy; vec2 gUx,gUy;
// Tilts n by the slope s, given along u and v of the surface.
vec3 onto(vec3 n,vec2 s){ vec3 dx=gPx,dy=gPy; vec2 a=gUx,b=gUy; float det=a.x*b.y-a.y*b.x; vec3 T=projOn((dx*b.y-dy*a.y)*sign(det),n),B=projOn((dy*a.x-dx*b.x)*sign(det),n); return normalize(n-T*(s.x*inversesqrt(max(dot(T,T),1e-20)))-B*(s.y*inversesqrt(max(dot(B,B),1e-20)))); }
#if defined(P_BASE)||defined(P_CUT)
// Direction in which v grows over the surface: along a lock of hair, up a cheek or round an eye.
vec3 along(vec2 a,vec2 b,vec3 N){ vec3 px=dFdx(vP),py=dFdy(vP); vec3 t=(py*a.x-px*b.x)*sign(a.x*b.y-a.y*b.x); return normalize(projOn(t,N)+N*1e-5); }
// Single hairs across a lock: x 0..1 over its width, v along it.
float hairs(float x,float s){ float i=floor(x),f=fract(x); return mix(h21(vec2(i,s)),h21(vec2(i+1.,s)),f*f*(3.-2.*f)); }
float lockOf(float x,float v,float s){ x+=.05*sin(v*5.+s*2.); return clamp(.5+(hairs(x*9.,s)-.5)*.75+(hairs(x*23.,s+7.)-.5)*.85+.12*sin(v*9.+s),0.,1.); }
#endif
vec4 out_(vec3 c,float a){ return vec4(fogged(c.r+c.g+c.b<1e6?min(c,vec3(48.)):vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture. Asked before min(), which on some cards makes 48 of what is no number
float ns(vec2 p){return texture(uNoise,p).r;}
// The same for broad patches, k texture sizes a metre: one plain look-up at the size of the pixel instead of up to eight along its slant, which fine grain needs and clouds do not. May stand in a branch.
float gSize=0.;                                    // log2 of the pixel's footprint in 1/512 m
float nb(vec2 p,float k){ return textureLod(uNoise,p,gSize+k).r; }

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
#ifdef LOW
  return texture(uShadow,vec4(t.xy,c,t.z));
#endif
  float r=0.; R*=1./float(textureSize(uShadow,0).x); for(int i=0;i<8;i+=2) r+=texture(uShadow,vec4(t.xy+R*K[i],c,t.z)); if(r<=0.||r>=4.) return r*.25;      // four all round agree nearly everywhere; the others are for the edges
  for(int i=1;i<8;i+=2) r+=texture(uShadow,vec4(t.xy+R*K[i],c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  if(uSunCol.g<=.002) return 0.;
  float an=ign(gl_FragCoord.xy,uProbe[1].w)*6.2832,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){                            // the first moves in steps, but what is asked of it stays centred on the player
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5-(c==0?uRainP.zw:vec2(0.))); float m=max(e.x,e.y)+(c==0?.04:0.); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?2.3:c==1?1.62:1.21)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=gPx,dy=gPy,r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1); vec2 e=vec2(dFdx(h),dFdy(h)); if(!(abs(e.x)+abs(e.y)<8.)) return n;      // next to the edge of a material the neighbour has no height
  vec3 g=sign(det)*(e.x*r1+e.y*r2); return normalize(abs(det)*n-g*k);
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
vec3 ambient(vec3 n,float y){ if(uIndoor>.5){ vec3 a=texture(uIrr,n).rgb; float l=lum(a); return mix(a,l*vec3(.62,1.03,1.42),.6*smoothstep(.18,.02,l))+vec3(.0028,.0058,.0085); }      // below ground: what the lamps and lit walls round here send, and cold where hardly anything does. Above: sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x-21.)-88.,abs(p.y-284.)-49.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif
#ifdef P_DEEP
// Water on a platform. x: damp, y: standing, z: depth
vec3 laid(vec3 w){ if(abs(w.y)>.05) return vec3(0.); vec2 p=w.xz; float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; L=max(L,1.-length((p-q.xy)/vec2(1.4,q.w))/q.z); } if(L<-1.2) return vec3(0.); L+=(nsl(p*.17,1.)-.5)*1.1+(nsl(p*.71+.3,1.)-.5)*.55+(nsl(p*2.9+.7,1.)-.5)*.12;
  return vec3(smoothstep(-.50,.03,L),smoothstep(.0,.07,L),clamp(L*2.,0.,1.)); }
#endif

// ---- rooms behind glass ----
vec3 ndSpectrum(float x) {
  return x<.19 ? vec3(.034,.65,1.) : x<.36 ? vec3(1.,.026,.255) : x<.52 ? vec3(.38,.09,1.) :
         x<.65 ? vec3(1.,.45,.095) : x<.78 ? vec3(.05,1.,.71) : x<.92 ? vec3(.13,.33,1.) : vec3(.9,.08,.91);
}
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office) {
  float h=h11(r*53.);
  vec3 tube=ndSpectrum(h11(r*31.));
  return mix(tube,h>.55?vec3(1.,.66,.35):vec3(.61,.84,.93),smoothstep(.09,.49,h)*.96);
}
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  tone=mix(tone,ndSpectrum(h21(floor(vP.xz/8.))),.34);
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1||ch==5||ch==12){
    vec2 g=p*vec2(.94,1.); float d=length(g);
    vec3 cyan=vec3(.02,.94,1.),magenta=vec3(1.,.04,.39);
    c=vec3(.05,.024,.15)+.15*cyan*(1.-smoothstep(.0,.48,d));
    float l=abs(g.y)-(.23-.94*g.x*g.x);
    c+=magenta*(1.-smoothstep(.0,.016,abs(l)));
    g.x+=.073*sin(t*1.35); d=length(g);
    float rad=atan(g.y,g.x+.0001)/6.283+ .5;
    c+=cyan*step(d,.203)*step(.071,d)*(.6+.4*sin(rad*301.59+t));
    c+=vec3(.86,1.,1.)*step(length(g-vec2(.05,.06)),.034);
    c+=magenta*step(abs(d-.34),.008)*step(.25,fract(7.*rad+t*.2));
    c+=cyan*.32*step(abs(d-.43),.006);
  }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.94,.06,.47):n<1.5?vec3(.10,.52,.56):vec3(.47,.13,1.); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }

  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }

  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

// The share of light from all round that a surface mirrors: x times what it mirrors head on, plus y (Karis' fit of the integral over GGX).
vec2 splitSum(float r,float nv){ vec4 k=r*vec4(-1.,-.0275,-.572,.022)+vec4(1.,.0425,1.04,-.04); float a=min(k.x*k.x,exp2(-9.28*nv))*k.x+k.y; return vec2(-1.04,1.04)*a+k.zw; }
float burley(float nl,float nv,float vh,float r){ float f=.5+2.*vh*vh*r-1.,x=1.-nl,y=1.-nv; x*=x*x*x*x; y*=y*y*y*y; return (1.+f*x)*(1.+f*y)*(1.-.33*r*.5); }
void shade(){
  gPx=dFdx(vP); gPy=dFdy(vP); gUx=dFdx(vUV); gUy=dFdy(vUV); vec3 V=uCam-vP; float dist=length(V); V/=dist; vec3 Ng=cross(gPx,gPy); Ng=dot(Ng,Ng)>0.?normalize(Ng):V; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=dot(vN.xyz,vN.xyz)>1e-8?normalize(vN.xyz):Ng; if(dot(N,Ng)<0.) N=-N;      // where normals cancel each other out, the surface itself says which way it faces
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw); int kind=0; vec3 grain=vec3(0.,1.,0.); float strand=.5,gleam=1.;      // kind: 1 skin, 2 hair, 3 eye

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14,known=false; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); known=dot(N,uSun)>0.; sh=known?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if((!off||st==4)&&far<1.&&q.y<lo.y){ float str=textureLod(uNoise,vec2(q.x*.9+r*3.,uv.y*.05),log2(max(fw,1e-5))+7.9).r; alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*textureLod(uNoise,uv*.23,log2(max(fw,1e-5))+6.3).r;
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      b=mix(b,ndSpectrum(fract(r*7.+bh)),.39); vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  gSize=log2(max(fw,1e-5))+8.4;
  if(pane<.996&&brick){                            // running bond, sooty and uneven
    vec2 sz=vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.25,.9,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x)); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far);
    alb=desat(alb,.80); vec3 bc=alb*(.70+.52*v)*mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2); bc*=mix(1.,.55,step(.95,v2)*(1.-far)); vec3 mort=mix(vec3(.21,.195,.18),alb,.25);
    alb=mix(bc,mort,m); float soot=nb(uv*vec2(.35,.035),-2.), blot=nb(uv*.09,-3.5); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,nb(uv*vec2(.22,.11)+.4,-2.7))*.6);
    rough=.92; vec4 gt=gr(uv/.5+v*.37,G_BRICK); alb*=mix(1.,gt.a,.55*(1.-m)); rough=mix(rough,gt.b,1.-m); if(hi&&fb.y<.8){ if(fw<.010) N=onto(N,gt.rg*(.8*(1.-m)*(1.-smoothstep(.002,.010,fw)))); N=bump(N,v*.25*(1.-m)-m,.0032*(1.-far)); }
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=texture(uNoise,uv*1.1).b,l=nb(uv*.13,-2.9); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,nb(uv*vec2(.5,.05)+.2,-1.5))); vec4 gt=gr(uv,G_STONE); alb*=mix(1.,gt.a,.55); rough=gt.b+.05; if(hi){ if(fw<.014) N=onto(N,gt.rg*(.9*(1.-j)*(1.-smoothstep(.003,.014,fw)))); N=bump(N,g*.3*close-j,.003); }
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02)))),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  gSize=log2(max(fg,1e-5))+8.4;
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=nb(p*.045,-4.5), q=nb(p*.23+.4,-2.1); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.,drain=0.,polish=0.; bool block=abs(p.x-21.)<73.&&abs(p.y-312.)<7.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y-312.)-2.4);
      drain=smoothstep(5.55,6.85,abs(p.y-312.)+.55*(q-.5));
      polish=1.-smoothstep(.08,.47,abs(ln-.78)+.12*(l-.5));
      a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,nb(vec2(p.x*.05,3.7),-4.3)); a*=1.-.42*smoothstep(5.9,7.,abs(p.y-312.)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,nb(p*.052+.23,-4.3)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,nb(p*.031+.6,-5.0))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,nb(p*.027+.1,-5.2)),smoothstep(.030+fg,.012,abs(p.y-312.+.10*(nb(p*.05,-4.3)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,nb(p*.052+.23,-4.3)); oil=max(smoothstep(.70,.82,nb(p*.13+.7,-2.9)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      float east=(p.x<20.5?(p.x<-900.0?(p.x<-1455.0?(p.x<-1620.0?(-1700.0):(-1540.0)):(p.x<-1240.0?(-1370.0):(p.x<-1065.0?(-1110.0):(-1020.0)))):(p.x<-434.5?(p.x<-702.5?(-780.0):(p.x<-556.5?(-625.0):(-488.0))):(p.x<-295.0?(-381.0):(p.x<-138.5?(-209.0):(-68.0))))):(p.x<775.0?(p.x<390.0?(p.x<160.0?(109.0):(p.x<265.5?(211.0):(320.0))):(p.x<519.5?(460.0):(p.x<634.5?(579.0):(690.0)))):(p.x<1197.5?(p.x<917.5?(860.0):(p.x<1042.5?(975.0):(1110.0))):(p.x<1372.5?(1285.0):(p.x<1535.0?(1460.0):(1610.0)))))),south=(p.y<-162.0?(p.y<-693.5?(p.y<-921.5?(p.y<-1039.5?(-1098.0):(-981.0)):(p.y<-799.5?(-862.0):(-737.0))):(p.y<-482.5?(p.y<-593.5?(-650.0):(-537.0)):(p.y<-381.5?(-428.0):(p.y<-274.5?(-335.0):(-214.0))))):(p.y<353.5?(p.y<59.5?(p.y<-55.0?(-110.0):(0.0)):(p.y<165.5?(119.0):(p.y<262.0?(212.0):(312.0)))):(p.y<583.0?(p.y<458.0?(395.0):(521.0)):(p.y<690.0?(645.0):(p.y<792.5?(735.0):(850.0))))));
      float ax=p.x-east,sz=p.y-south;
      bool av=abs(ax)<abs(sz),isl=vP.y<2. && min(abs(ax),abs(sz))<14.;
      float hw=av?(east==320.?13.:east==-780.||east==1610.?11.:8.):(south==0.?13.:south==-1098.||south==850.?11.:7.);
      float s=av?p.y:p.x,t=av?ax:sz,e=isl?abs(t)-hw:-9.;
      vec2 blk=av?vec2(east,floor(p.y/128.)):vec2(floor(p.x/128.),south);
      float age=h21(blk+(av?31.:0.)),big=nb(p*.0063+.2,-7.3),mid=nb(p*.017+.7,-5.9);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=isl||vP.y>3.?min(abs(abs(t)-2.4),hw>10.?abs(abs(t)-6.35):9.):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,nb(vec2(s*.031,floor(t/3.5+.5)*.13+.3),-5.0));      // polished wheel tracks, a darker drip line between them
      // Kerbs hold water. Paired wheel tracks break the film crossing a block.
      drain=smoothstep(-1.45,-.08,e+(q-.5)*1.25)*(1.-smoothstep(.05,.70,e));
      polish=(1.-smoothstep(.06,.46,abs(ln-.78)+.12*(l-.5)))*smoothstep(hw,hw+4.,max(abs(ax),abs(sz)));
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      if(max(w1.r,max(w1.g,w1.b))>.008){ float m1=smoothstep(.54,.70,nb(p*.0137+.4,-6.2))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,nb(p*.0191+.23,-5.7))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,nb(p*.0113+.1,-6.5))*.8); }
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,nb(r2*.057+.7,-4.1)*.55+nb(p*.0127+.2,-6.3)*.45),0.)*.7; float dr=smoothstep(.55,.70,nb(p*.0091+.5,-6.8)); if(dr>0.) oil=max(oil,textureLod(uWear,r2/23.+.2,gSize-1.9).a*dr*.7);
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+nb(p*.17,-2.6)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    vec4 gt=gr(p/.9,G_ASPHALT); float gk=(1.-seal)*(1.-.6*oil); a*=mix(1.,gt.a,.45*gk); rough+=(gt.b-.84)*gk; alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p);
    if(film.x>0.){
      float wetTrack=polish*(.35+.65*q);
      float hold=drain*smoothstep(.22,.74,l*.44+q*.56)*smoothstep(.18,.85,uWet);
      film.y=mix(film.y,1.,hold)*(1.-.68*wetTrack);
      film.z=max(film.z,hold*.92);
      film.x*=clamp(.65+.43*q+.17*hold-.17*wetTrack-.22*ck,.45,1.);
      rough=mix(rough,.64,.65*polish);
    }
    if(hi&&fg<.016) N=normalize(N-vec3(gt.r,0.,gt.g)*(.75*gk*(id==19?.5:1.)*(1.-smoothstep(.003,.016,fg))));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=nb(p*.07,-3.8),q=nb(p*.31,-1.7); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,nb(p*.043+.6,-4.5))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,nb(p*.11+.3,-3.2)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(.88,.52,.86);
    film.y*=1.-.84*j;
    film.x*=.84+.16*h21(ci+1.);
    bool turn=h21(ci+11.)>.5; vec4 gt=gr((turn?p.yx:p)/1.5,G_SLAB); alb*=mix(1.,gt.a,.55); rough=gt.b+.06; if(hi&&fg<.05){ vec2 sl=(turn?gt.gr:gt.rg)*(.8*(1.-smoothstep(.003,.016,fg))); N=normalize(N-vec3(sl.x,0.,sl.y)); N=bump(N,-j,.0035*(1.-smoothstep(.01,.05,fg))); }
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=nb(vP.xz*.06,-4.1),g=texture(uNoise,vP.xz*1.4).b,q=nb(vP.xz*.27+.1,-1.9),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,nb(vP.xz*.10+.5,-3.3)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); vec4 gt=gr(vP.xz,G_STONE); alb*=mix(1.,gt.a,.5); rough=gt.b+.06; if(hi&&k<.5){ N=normalize(N-vec3(gt.r,0.,gt.g)*(.8*(1.-smoothstep(.003,.016,fg)))); N=bump(N,-j,.0045*fd); }
    film=pools(vP.xz)*vec3(.83,.46*(1.-.85*j),.90);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 tube=ndSpectrum(fract(float(ch)*.382+.01));
    float sweep=smoothstep(.88,1.,fract(uv.y*.73-uTime*.14+float(ch)*.19));
    c=mix(c,lum(c)*tube*1.52,.46)+tube*.12*sweep;
    c*=1.-.19*led*step(.49,fract(uv.y*cell.y*.5));
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.40,.64,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(p,amp); float shore=min(min(min(min(min(min(length(p-clamp(p,vec2(-850.,486.),vec2(1670.,920.))),length(p-clamp(p,vec2(-850.,432.),vec2(790.,486.)))),length(p-clamp(p,vec2(-850.,-254.),vec2(1670.,432.)))),length(p-clamp(p,vec2(170.,-298.),vec2(1670.,-254.)))),length(p-clamp(p,vec2(-850.,-1180.),vec2(1670.,-298.)))),length(p-clamp(p,vec2(-1158.,-154.),vec2(-976.,162.)))),length(p-clamp(p,vec2(-1770.,-470.),vec2(-1290.,450.)))); 
    shore=min(shore,length(p-clamp(p,vec2(-1040.,162.),vec2(-976.,414.))));
    shore=min(shore,length(p-clamp(p,vec2(-976.,100.),vec2(-850.,414.))));
    shore=min(shore,length(p-clamp(p,vec2(300.,920.),vec2(710.,1096.)))); vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004); alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.99)*vC.rgb; emi=alb*em*(1.+.35*uNight); alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else if(id==33){                               // a lock of hair: many fine ones, thinning out towards the tip. par .5: short ones lying on skin
    kind=2; float x=fract(uv.x),sd=floor(uv.x),v=uv.y,e=abs(x-.5)*2.; float n=lockOf(x,v,sd),far=smoothstep(.0014,.0045,length(fwidth(vP)));
    float th=par>.3?.36+.5*smoothstep(.5,1.,abs(v-.5)*2.):.10+.62*v*v+.55*smoothstep(.55,1.,e)+.95*(1.-smoothstep(0.,.20,v)); alpha=mix(smoothstep(th-.16,th+.16,n+.10),clamp(1.32-th*1.15,0.,1.),far*.75); if(par>.3) alpha*=.8; if(alpha<.03) discard;
    strand=mix(n,.5,far*.6); alb*=.60+.80*strand; N=normalize(vN.xyz); grain=along(vec2(dFdx(uv.x),dFdx(uv.y)).xy,vec2(dFdy(uv.x),dFdy(uv.y)),N); wrap=.32; rough=.95; spec=.02; emi=vec3(0.);
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
#ifndef LOW
    if(uJit.z>0.) alpha=.30+.40*mix(1.-smoothstep(.10-k*.7,.10+k*.7,d),.36,smoothstep(.4,1.,k));      // one sample a pixel (see main): kept as often as wire covers the pixel, or the fence closes into a grey sheet some metres away
#endif
  }
#endif
#ifdef P_PANE
  {
    vec3 R=reflect(-V,N); float nv=clamp(dot(N,V),0.,1.);
    bool tinted=par>.08&&rough<.13;  // laminated windscreens and side windows
    float base=tinted?.098:.045, F=base+(1.-base)*pow(1.-nv,5.);
    float tint=tinted?min(.92,.47+par*.92):.095+par, alpha=F+(1.-F)*min(tint,1.);
    vec3 ref=tinted?bodyReflection(R,.088):ENV(R,.06);
    // Straight alpha: the blend stage applies alpha once. Reflections should
    // retain Fresnel weight even on a nearly transparent headlamp cover.
    vec3 c=mix(alb*(tinted?.17:.25)*uPal[16].w,ref,F/max(.001,alpha));
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl);
    float sun=dot(R,uSun);
    if(uSunCol.g>.002&&sun>.965) c+=uSunCol*pow(min(sun,1.),700.)*4.*shadowAt(vP,N);
    oC=out_(c+sl*.65,alpha); return;
  }
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; gSize=log2(max(fw,1e-5))+8.4; float s=nb(uv*vec2(.7,3.),.5); vec4 gt=gr(uv/(par>.5?.5:.8),par>.5?G_BRUSHED:G_PAINT); gt=mix(gt,vec4(0.,0.,par>.5?.36:.40,1.),smoothstep(.006,.030,fw)); float chip=par>.5?0.:smoothstep(.52,.36,gt.a)*smoothstep(.34,.62,nb(uv*.061+vP.xz*.017,-4.)); rough=clamp(rough*(.75+.5*s)+(gt.b-(par>.5?.36:.40))*.5,.05,1.); alb*=(.82+.3*s)*mix(1.,max(gt.a,.55),.6); if(hi&&fw<.012) N=onto(N,gt.rg*((par>.5?.38:.7)*(1.-smoothstep(.002,.012,fw)))); float rust=smoothstep(.60,.86,nb(uv*vec2(.37,.21)+vP.zx*.043,-1.8)*.65+nb(uv*vec2(1.9,.55),0.)*.45)*(1.-par); rust=max(rust,chip*.8); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); rough=mix(rough,.85,rust*.5); clear=(1.-par)*.35*(1.-rust);
#ifdef P_BASE
    if(vRecess>.001){
      // A fine brushed finish on the vehicle trim. Its grain moves with the strip.
      vec2 uv0=vec2(vB.x+.54*vB.z,vB.y+.15*vB.z)*vec2(.11,1.8);
      float grain0=hi?texture(uEnamel,uv0).a-.5:0.;
      alb=mix(alb,vC.rgb*(.98+grain0*.14),.74);
      rough=clamp(mix(rough,vC.a,.78)+grain0*.074,.15,.78);
      metal=max(metal,par*.94);
      N=normalize(mix(N,normalize(vN.xyz+vec3(1.e-7))*sign(dot(N,vN.xyz)),.75));
    }else if(hi&&dist<1.6){
      vec2 along=vec2(vB.x+.17*vB.z,vB.y+.46*vB.z);
      float streak=ns(along*vec2(4.,154.));
      float oil=ns(along*vec2(22.,16.));
      float pits=h21(floor(along*1250.));
      alb*=.75+.29*streak+.18*oil+.066*(pits-.5);
      rough=clamp(rough+.13*(oil-.5)+.086*(streak-.5),.16,.65);
    }
#endif
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) N=bump(N,br*close,.010); }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; vec4 gt=texture(uGrain,vec3(uv+h11(k)*3.,G_WOOD)); gt.rg=gt.rg*2.-1.; alb*=mix(1.,gt.a*2.,.5); rough=(id==8?.75:.55)+(gt.b-.62)*.7; if(hi){ N=onto(N,gt.rg*(.9*(1.-smoothstep(.002,.010,fw)))); N=bump(N,-j,.0016); }
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==35){                               // clothes on a body. uv in metres; alpha: how much the cloth is gathered here; par: 0 jersey 1 denim 2 fleece 3 nylon 4 leather 5 wool 6 suit 7 twill
    float px=length(fwidth(vP)),near1=1.-smoothstep(.0004,.0018,px),near2=1.-smoothstep(.004,.016,px),fold=vN.w; int fab=int(par*16.);
    vec2 p=uv*vec2(1.,1.)+.13*floor(em*0.); float lf=max(3.6,log2(px*620.)); float a1=textureLod(uNoise,vec2(p.x*.62+p.y*.40,p.y*1.15-p.x*.30),lf).r,a2=textureLod(uNoise,vec2(p.x*.55-p.y*.46,p.y*1.05+p.x*.34)+.37,lf).g,a3=textureLod(uNoise,p*vec2(1.6,2.6)+.7,max(2.6,lf)).a;
    float r1=1.-abs(a1*2.-1.),r2=1.-abs(a2*2.-1.); r1*=r1; r2*=r2; float h=(r1*.55+r2*.45)*(.35+.65*smoothstep(.25,.75,a3))+.18*a3; float stiff=fab==4||fab==3?1.25:fab==5||fab==2?.65:fab==6?.55:1.;
    N=bump(N,h*near2,.0085*stiff*(.10+.90*fold)); alb=desat(alb,.94)*(1.-(.17*fold+.02)*(1.-smoothstep(.10,.55,h))*near2)*(.97+.06*a3); wrap=.22; rough=.93; spec=.03; emi=vec3(0.);
    float nvw=clamp(dot(N,V),0.,1.); if(fab==1){ float t=fract((p.x+p.y*.8)*520.); alb*=mix(1.,.80+.40*smoothstep(.2,.8,t)*texture(uNoise,p*60.).r*1.6,near1); alb=mix(alb,alb*1.28+vec3(.012),smoothstep(.55,.95,h)*.55); alb*=.93+.14*texture(uNoise,p*vec2(9.,1.2)).r; rough=.88; }
    else if(fab==2||fab==5){ float f=texture(uNoise,p*22.).b; if(hi) N=bump(N,f*near1,.0009); alb*=1.+(f-.5)*.35*near1; alb+=alb*.55*pow(1.-nvw,3.); rough=.97; }
    else if(fab==3){ rough=.60; spec=.04; alb*=.96+.08*h; }
    else if(fab==4){ vec4 gt=gr(p/.12,G_LEATHER); if(hi) N=onto(N,gt.rg*(.8*near1)); rough=mix(.52,gt.b,near1); spec=.045; alb*=(.82+.35*h)*mix(1.,gt.a,.8*near1); }
    else if(fab==8){ float rb=sin(p.x*70.*6.2832); N=bump(N,rb*near2,.0016); alb*=1.-.28*near2*(1.-smoothstep(-1.,.2,rb)); float kn=sin(uv.y*900.+rb*1.6); alb*=1.+.10*kn*near1; alb+=alb*.5*pow(1.-nvw,3.); rough=.97; }
    else if(fab==6){ alb*=1.+.10*near1*(fract(p.x*640.)-.5); alb+=alb*.25*pow(1.-nvw,3.); rough=.82; }
    else { vec4 gt=gr(p/.05,G_CLOTH); float k=1.-smoothstep(.00015,.0007,px); if(hi) N=onto(N,gt.rg*(.30*k)); alb*=mix(1.,gt.a+.05,.45*k); alb+=alb*.22*pow(1.-nvw,3.); }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03; float k=1.-smoothstep(.0002,.0011,length(fwidth(vP)));
    if(uIndoor>.5) alb/=1.+2.2*max(max(alb.r,max(alb.g,alb.b))-.22,0.);      // under old tubes no dye glows
    if(k>0.){ vec4 gt=gr(uv/.05,G_CLOTH); alb*=mix(1.,gt.a+.02,.75*k); if(hi){ float f=textureLod(uNoise,uv*vec2(3.1,1.7),2.).r; N=bump(onto(N,gt.rg*(.45*k)),(1.-abs(f*2.-1.))*k,mix(.0035,.0006,par)); } }           // cloth
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
    // Dedicated instance flags keep the street lamps and factory lights unchanged.
    int lampMode=int(vCoat.w*255.+.5);
    if(lampMode==224)emi*=.57+1.12*pow(max(0.,cos(4.4*vB.x-uTime*4.7)),3.);
    if(lampMode==225)emi*=.73+.61*smoothstep(.35,1.,cos(15.*abs(vB.z)-uTime*2.7));
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    // The paint stays on the panel as it moves and crumples. Only the light should travel across it.
    int garage=int(vCoat.w*255.+.5), finish=garage&7, decal=(garage>>3)&7;
    bool cycle=(garage&192)==64;
    vec3 b=vB; bool flakes=finish==0?(vId>>24&1)!=0:finish<=2; clear=1.; rough=max(rough,.305);
    alb=desat(alb,.965)*(.79+.013*ns(b.xz*.5+b.y*vec2(.13,.21)));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.19); clear=1.-dust*.32;
    if(flakes){ alb*=mix(.82,1.19,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.37; rough=max(.3,rough);
       }
    // Triplanar gradient in undeformed panel coordinates. Combine the two
    // derivatives into a surface gradient, so highlights follow dents and doors.
    if(hi&&dist<13.){
      vec3 dx=dFdx(b),dy=dFdy(b),loc=cross(dx,dy);
      vec3 w=abs(loc)/max(1e-12,length(loc));w*=w;w*=w;w/=max(dot(w,vec3(1)),1e-6);
      float sc=1./2.048;
      vec4 x=textureGrad(uEnamel,b.zy*sc,dx.zy*sc,dy.zy*sc)-.5;
      vec4 y=textureGrad(uEnamel,b.xz*sc,dx.xz*sc,dy.xz*sc)-.5;
      vec4 z=textureGrad(uEnamel,b.xy*sc,dx.xy*sc,dy.xy*sc)-.5;
      vec4 coat=x*w.x+y*w.y+z*w.z;
      vec3 slope=vec3(0.,x.g,x.r)*w.x+vec3(y.r,0.,y.g)*w.y+vec3(z.r,z.g,0.)*w.z;
      vec3 r1=cross(gPy,N),r2=cross(N,gPx);
      float det=dot(gPx,r1);
      vec3 d=(r1*dot(slope,dx)+r2*dot(slope,dy))*sign(det)/max(abs(det),1e-10);
      float cover=1.-smoothstep(.0012,.011,max(length(dx),length(dy)));
      float v=clamp(dot(N,V)*4.,0.,1.)*cover;
      N=normalize(N+clamp(d,vec3(-.25),vec3(.25))*(.022*v));
      float pearl=flakes?.11:.024;
      alb*=1.+(pearl*coat.b+.049*coat.a)*cover;
      rough=clamp(rough+cover*(coat.b*.048+coat.a*.063),.24,.94);
    }
    // Die-cut masks in undeformed panel space. The same outlines continue
    // around the hood, over the doors and across the rear quarter. Smooth
    // their edges over one pixel to keep the fine rules stable at speed.
    if(garage!=0&&garage<255){
      bool coach=(garage&192)==128, armoured=(garage&192)==192;
      vec3 ink=pow(vCoat.rgb,vec3(2.2));
      float a=clamp(dot(N,V),0.,1.), side=abs(b.z);
      float width=clamp(.65*length(fwidth(b)),.001,.05);
      float close=1.-smoothstep(.006,.036,width);
      if(finish==1){metal=.56;rough*=.95;}
      if(finish==2){
        float edge=pow(1.-a,1.3);
        alb=mix(alb,mix(ink,ink.gbr,.31*edge),.42*edge);
        metal=.28;rough*=.84;
      }
      if(finish==3){rough=max(.54,rough);clear=.16;metal=.12;}
      if(finish==4){rough*=.73;clear=1.;}
      if(finish==5){
        float cut=b.y-(cycle?.49:.735)+.053*b.x;
        alb=mix(alb,ink*.86,smoothstep(-width,width,cut));
        alb=mix(alb,vec3(.39,.38,.35),close*(1.-smoothstep(.003,.003+width,abs(cut+.014))));
      }
      if(finish==6){
        // Milky oxide base with a cool, hard glaze and a warm grazing edge.
        float glaze=pow(1.-a,2.);
        alb=mix(alb*1.12,vec3(.60,.66,.72),.063+.20*glaze);
        alb+=ink*(.16*glaze);
        metal=.09;rough=max(.18,.67*rough);clear=1.;
      }
      if(decal>0){
        // The tall doors on the Kestrel and Bastion have a separate
        // lower ballistic plate. Run the strip above it across both doors.
        float beltY=armoured?b.y-.48-.05*b.x:b.y;
        float lane=beltY-.496+.074*b.x-.103*smoothstep(-.45,1.35,-b.x);
        float axis=side-.182;
        float belt=abs(lane), slash=b.x+.94*b.y, flash=0.;
        float sd=min(belt-.048,abs(axis)-.024);
        float fine=1.,stripe=0.;
        if(decal==1&&coach){
          // Idle's black lacquer and a tapered champagne needle. A long
          // etched arc follows the outboard intake on the Vanta.
          float q=b.y-.562+.085*b.x;
          float span=.036+.034*smoothstep(-1.5,.1,b.x);
          sd=max(abs(q)-span,abs(b.x+.25)-1.77);
          sd=min(sd,abs(axis-.085)-.007);
          float oval=length(vec2((b.x+.68)*.59,b.y-.617));
          fine=max(abs(oval-.197)-.004,.745-side);
          fine=min(fine,max(abs(q+.101)-.005,abs(b.x-.12)-1.16));
          ink*=vec3(1.,.85,.78);metal=.68;rough*=.92;
        }
        if(decal==2){
          float slope=beltY-.51+(armoured?.108:.218)*b.x;
          sd=min(abs(slope)-.064,abs(slope-.112)-.009);
          sd=max(sd,max(slash-1.42,-2.16-slash));
          sd=min(sd,abs(axis-.135)-.054);
          if(coach){
            // Salvaged enamel: a cropped stencil, oxide and worn edges.
            float q=b.y-.733+.13*b.x, slant=b.x-.82*q;
            float ribs=abs(fract(slant*5.4)-.5);
            float bars=max(abs(q)-.092,(ribs-.276)*.18);
            sd=min(sd,max(max(bars,.8-side),abs(b.x+.18)-.72));
            float rust=ns(b.xy*vec2(4.,2.)+b.z*.8);
            float bite=smoothstep(.57,.84,rust)*smoothstep(.98,.36,b.y);
            alb=mix(alb,vec3(.21,.067,.028),.53*bite);
            sd+=.037*close*smoothstep(.65,.93,ns(b.xy*47.));
            ink*=mix(.9,1.14,rust);
          }
        }
        if(decal==3){
          float bend=lane+.054*sin(b.x*2.15);
          sd=min(min(abs(bend)-.034,abs(bend-.105)-.008),abs(side-.37)-.018);
          if(coach){
            // Halo's open eclipse and three parallel coach lines in gold.
            vec2 crest=vec2(b.x-.17,b.y-.711);
            float rad=length(crest);
            float ring=min(abs(rad-.201)-.011,abs(rad-.173)-.004);
            float blade=abs(crest.y+.027*crest.x)-.011;
            ring=max(ring,.020-abs(crest.y));
            sd=min(max(sd,.225-rad),max(.77-side,min(ring,max(blade,abs(crest.x)-.58))));
            fine=max(.82-side,abs(bend+.064)-.004);
            ink=mix(ink,vec3(1.,.72,.29),.39);
            stripe=.72;
          }
        }
        if(decal==4){
          sd=min(min(belt-.034,abs(lane+.083)-.011),abs(axis)-.036);
          flash=.07+.85*pow(max(0.,cos(b.x*3.55+uTime*4.4)),3.);
          if(coach){
            // Wick's swept tail vanes. Their negative space is punched
            // out of the side ribbon rather than laid over the windows.
            float spear=lane-.065;
            float gate=abs(b.x+.24)-1.43;
            float blade=max(abs(spear)-(.055-.022*b.x),gate);
            float cut=fract((b.x-1.27*spear)*4.3);
            float fins=max(.14-cut,cut-.77)*.233;
            blade=max(blade,min(fins,-b.x-.24));
            sd=min(sd,max(blade,.66-side));
            fine=max(abs(lane-.166)-.006,abs(b.x+.41)-1.15);
            flash*=.71+.28*smoothstep(-.03,.06,lane);
          }
        }
        if(decal==5){
          // Continuous per-trace motion instead of flashing random cells.
          float q=(lane+.101)*27.,row=floor(q);
          float seed=h21(vec2(row,21.));
          float pos=fract(b.x*.78+seed+uTime*(.32+.17*seed));
          float gap=min(pos,1.-pos);
          float trace=max((.136-gap)*.64,(abs(fract(q)-.5)-.32)/27.);
          sd=max(trace,belt-.101);
          sd=min(sd,min(abs(lane-.133)-.008,abs(axis-.075)-.025));
          float scan=pow(max(0.,cos((pos-.28)*6.28318)),6.);
          flash=.12+.83*scan*close;
          if(coach){
            // Two traces meet in a pulsing optical bus on the door.
            float arch=abs(b.x+.12);
            float path=lane+.116+.088*smoothstep(.14,.37,arch);
            fine=min(abs(path)-.007,abs(path+.033)-.004);
            fine=max(fine,max(arch-1.,.714-side));
            float node=length(vec2(arch-.111,lane+.116));
            sd=min(sd,max(abs(node-.033)-.011,.715-side));
            ink=mix(ink,vec3(.81,1.,1.),.43*scan);
          }
        }
        if(decal==6){
          float wave=sin(b.x*3.+side*5.-uTime*2.1)*.5+.5;
          sd=min(min(abs(lane)-.082,abs(lane-.13)-.009),abs(axis-.091)-.074);
          ink=mix(ink,vec3(1.,.32,.035),wave*.71);flash=.15+.58*wave;
        }
        if(decal==7){
          float flow=b.x*.105+side*.24+.062*uTime+.30*(1.-a);
          vec3 film=.54+.46*cos(6.28318*(flow+vec3(0.,.666,.333)));
          ink=mix(ink,film,.76);
          float sweep=lane-.021*sin(4.7*b.x);
          sd=min(min(abs(sweep)-.062,abs(sweep+.101)-.009),abs(axis-.108)-.048);
          fine=min(abs(sweep-.115)-.007,abs(side-.38)-.005);
          stripe=.57;flash=.25;
        }
        if(cycle){
          float ribbon=b.y-.528+.215*b.x+.036*sin(5.*b.x);
          float wid=.012+.005*float(decal%3);
          sd=max(min(abs(ribbon)-wid,abs(ribbon-.057)-.006),
                 max(-b.x-.84,max(b.x-.48,.02-side)));
          if(decal==2||decal==5)sd=max(sd,.22-abs(fract(b.x*9.+b.y*1.6)-.5));
          sd=min(sd,abs(side-.036)-.007+.20*(1.-smoothstep(.54,.75,b.y)));
          fine=max(abs(ribbon+.054)-.004,abs(b.x+.06)-.405);
        }else{
          // Cut the side vinyl into the wheel opening, where it belongs.
          // Otherwise it reappears as stray strips on the nose and inside
          // radiator vents. The bonnet lanes are a separate print area.
          float endX=armoured?1.39:1.248;
          float shoulder=b.y-(armoured?1.079:.655);
          float flank=min(max(side-.63,shoulder),endX-b.x-.32*(beltY-.54));
          float bonnet=min(.533-side,shoulder);
          float margins=min(b.y-.273,max(flank,bonnet));
          sd=max(sd,-margins);
          fine=max(fine,-margins);
        }
        float detail=close*(1.-smoothstep(-width,width,fine));
        float mask=max(1.-smoothstep(-width,width,sd),detail);
        float key=1.-smoothstep(-width,width,sd-.008);
        vec3 foil=mix(ink,vec3(.92,.94,.98),.22*detail);
        alb=mix(mix(alb,vec3(.014,.019,.027),key),foil*.77,mask);
        metal=mix(metal,.82,stripe*mask);
        rough=mix(rough,.235,(.40+.60*stripe)*mask);
        emi+=ink*(flash*mask*.43);
      }
    }
    alb*=1.-vRecess*.77;
    clear*=1.-vRecess;
    rough+=vRecess*.135;
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
    if(vBlood.x>.001){                        // blood on the bodywork: broad spatter, with a wetter splash where the last body was struck
      float bloodAmt=clamp(vBlood.x,0.,1.);
      float bloodSeed=fract(dot(vC.rgb,vec3(3.17,5.53,7.91)))*37.;
      vec2 bloodQ=vec2(b.x*2.9+b.z*1.7,b.y*2.6+b.z*1.2)+bloodSeed;
      float bloodN=nb(bloodQ,-1.2)*.55+nb(bloodQ*2.35+7.1,-2.4)*.45;
      float bloodBlot=smoothstep(.56-.22*bloodAmt,.77-.20*bloodAmt,bloodN);
      float bloodNear=(1.-smoothstep(.22,2.35,length(b-vBlood.yzw)))*smoothstep(.22,.65,bloodN+.24);
      float bloodDrip=smoothstep(.62,.74,nb(vec2((b.x*.8+b.z)*5.8+bloodSeed,b.y*.22+bloodSeed),-1.8))*(1.-smoothstep(.35,1.35,b.y))*smoothstep(.28,.78,bloodAmt);
      float bloodSpeck=smoothstep(.69,.76,ns(vec2(b.x*15.7+b.z*9.3,b.y*12.1+b.z*14.7)+bloodSeed))*.55;
      float bloodMix=clamp(bloodBlot*bloodAmt*.85+bloodNear*(.35+.65*bloodAmt)+bloodDrip*bloodAmt*.55+bloodSpeck*bloodAmt,0.,1.);
      vec3 bloodCol=vec3(.32,.012,.008)*(.72+.34*ns(bloodQ*4.1+bloodSeed));
      alb=mix(alb,bloodCol,bloodMix); metal=mix(metal,0.,bloodMix); rough=mix(rough,.34,bloodMix); clear=mix(clear,.68,bloodMix);
    }
  } else if(id==18||id==31){                       // skin: light goes in and comes out redder; pores, freckles and stubble up close
    kind=1; float px=length(fwidth(vP)),fine=1.-smoothstep(.0003,.0014,px); vec2 su=id==31?uv:uv*.12; vec4 t1=texture(uNoise,su*5.),t2=texture(uNoise,su*1.9+.3);
    alb=desat(alb,1.0)*(.86+.14*t2.r); alb=mix(alb,alb*vec3(1.03,.95,.93),smoothstep(.40,.74,t2.g)*.5); wrap=.36; spec=.034; emi=vec3(0.);
    if(id==31){
      float age=floor(em*0.+float((vId>>16)&15))/15.,frk=float((vId>>20)&15)/15.,m=vN.w; vec2 a=abs(uv);
      if(frk>0.){ vec2 g=uv*330.,i=floor(g); float h=h21(i),d=length(fract(g)-.5-(h22(i)-.5)*.5); alb*=1.-vec3(.22,.34,.42)*frk*step(.52,h)*(1.-smoothstep(.10,max(.36*h,.12),d))*(1.-smoothstep(.010,.036,abs(uv.y+.012)))*(1.-smoothstep(.05,.085,a.x)); }
      if(hi&&age>.12){ float y=uv.y+.0022*sin(uv.x*70.+1.)+.003*(t2.r-.5),l=0.; l+=smoothstep(.045,.052,uv.y)*(1.-smoothstep(.070,.080,uv.y))*(1.-smoothstep(.035,.055,a.x))*(1.-smoothstep(.0,.0022,abs(fract(y*118.+.10*sin(uv.x*160.))-.5)*.0085))*(.15+.75*smoothstep(.30,.62,t1.a)); vec2 c=vec2(a.x-.050,uv.y-.0145); float an=atan(c.y,c.x); l+=smoothstep(.0,.004,c.x)*(1.-smoothstep(.006,.016,length(c)))*(1.-smoothstep(.0,.22,abs(fract(an*1.55+.5)-.5)))*.8; l*=age*(.55+.6*t2.g); alb*=1.-.13*l; N=bump(N,-l*fine,.00055); }
      if(m>.02){ vec2 g=uv*1050.; g.y*=.62; vec2 i=floor(g); float h=h21(i),d=length((fract(g)-.5-(h22(i)-.5)*.6)*vec2(1.,.62)); float s=(1.-smoothstep(.12,.34,d))*step(h,.35+.65*m),k=mix(.42,s,1.-smoothstep(.00025,.0009,px)); vec3 tint=mix(vec3(.018,.015,.014),vec3(.30,.27,.23),par*par*1.4); alb=mix(alb,tint,clamp(m*(.32+.95*k),0.,.94)); rough=mix(rough,.62,m*.7); }
    } else rough=.52;
    vec4 gt=gr(su/.05,G_PORES); if(hi&&dot(fwidth(su),vec2(1.))>0.) N=onto(N,gt.rg*(.55*fine)); alb*=mix(1.,gt.a,.5*fine); rough=clamp(rough+(t1.r-.5)*.16+(gt.b-.52)*fine,.2,.9);
  } else if(id==32){                               // an eye. uv: the place on the ball seen from where it is looking, in radii
    kind=3; float r=length(uv); vec3 Ty=along(vec2(dFdx(uv.x),dFdx(uv.y)),vec2(dFdy(uv.x),dFdy(uv.y)),N),Tx=normalize(cross(Ty,N)); if(dot(dFdx(vP),Tx)*dFdx(uv.x)+dot(dFdy(vP),Tx)*dFdy(uv.x)<0.) Tx=-Tx;
    vec2 Vt=vec2(dot(V,Tx),dot(V,Ty)); const float I=.50; float w=max(fwidth(r),.004); vec2 g=uv-Vt*.085*(1.-smoothstep(.2,I,r)); float ir=length(g)/I,an=atan(g.y,g.x); float fb=texture(uNoise,vec2(an*.42,ir*.07+.2)).r*.6+texture(uNoise,vec2(an*1.1,ir*.12)).r*.4;
    alb*=1.+1.1*(1.-smoothstep(.03,.13,dot(alb,vec3(.3,.55,.15)))); vec3 iris=alb*mix(1.55,.75,smoothstep(.45,1.,ir))*(.22+.75*fb); iris=mix(iris*vec3(1.35,1.02,.70),iris,smoothstep(.36,.62,ir)); iris*=1.-.80*smoothstep(.80,1.02,ir); vec2 Lt=vec2(dot(uSun,Tx),dot(uSun,Ty)); iris*=1.+.9*max(dot(-g/(length(g)+.02),Lt),0.)*max(dot(N,uSun),0.); float pup=mix(.36,.46,uNight); iris*=smoothstep(pup-.05-w*2.,pup+.05+w*2.,ir);
    vec3 wh=mix(vec3(.37,.335,.31),vec3(.37,.235,.195),smoothstep(.62,1.05,abs(uv.x))*.55); float vein=smoothstep(.60,.72,texture(uNoise,uv*vec2(.10,.42)+.3).r); wh=mix(wh,vec3(.50,.17,.13),vein*.30*par*smoothstep(.5,.9,r));
    alb=mix(iris,wh,smoothstep(I-w-.02,I+w+.03,r))*mix(.30,1.,vN.w); gleam=vN.w; float dome=(1.-smoothstep(I-.12,I+.06,r)); N=normalize(N+(Tx*uv.x+Ty*uv.y)*.55*dome); rough=mix(.24,.10,dome); spec=.035; wrap=.25; emi=vec3(0.);
  } else if(id==34){                               // hair seen as one mass, plaits and single hairs
    kind=2; if(par<.9){ float x=uv.x,v=uv.y; strand=mix(lockOf(fract(x),v,floor(x)),.5,smoothstep(.0014,.0045,length(fwidth(vP)))*.6); alb*=.58+.8*strand; } grain=along(vec2(dFdx(uv.x),dFdx(uv.y)),vec2(dFdy(uv.x),dFdy(uv.y)),N); wrap=.32; rough=.95; spec=.02; emi=vec3(0.); gleam=vN.w*(par>.9?.35:1.);
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); alb*=(.6+.6*l)*(.8+.4*g); vec4 gt=gr(uv/1.1,G_ASPHALT); alb*=mix(1.,gt.a,.4); rough=gt.b; if(hi&&fw<.016) N=onto(N,gt.rg*(.6*(1.-smoothstep(.003,.016,fw))));
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004); float bare=smoothstep(.5,.9,par); metal=mix(.35,.95,bare); rough=mix(.5,rough,bare); if(bare>0.) alb*=mix(1.,.82+.3*ns(uv*vec2(.7,3.)),bare);
  } else if(id==23){ rough=.72+.2*texture(uNoise,uv*.7).r; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#endif

#ifdef P_DEEP
  // Below the streets. Everything here is made for a lamp close by: relief in the normal, dirt and wear in the roughness.
  float near2=1.-smoothstep(.002,.010,fw); vec4 grime=gr(uv*vec2(.43,.23),G_GRIME); float run=1.-.5*grime.a,smear=grime.b;      // run: what has run down the wall, smear: where a rag or a shoulder went
  if(id==36){                                      // glazed tile, each set a little crooked, with chipped edges and black grout
    int pt=int(par*4.+.5); vec2 sz=pt==0?vec2(.152,.076):pt==1?vec2(.108):pt==2?vec2(.025):vec2(.305); float gw=pt==2?.0011:pt==3?.0022:.0014;
    vec2 b=uv/sz,fb=f2/sz; if(pt==0) b.x+=.5*mod(floor(b.y),2.); vec2 c=floor(b),q=b-c,h=h22(c+.7),ed=min(q,1.-q)*sz; float far=smoothstep(.25,.9,max(fb.x,fb.y)),v=mix(h21(c),.5,far),edge=min(ed.x,ed.y),tight=1.-smoothstep(.0010,.0050,fw);
    float m=max(pline(b.x,gw/sz.x,fb.x),pline(b.y,gw/sz.y,fb.y)); vec4 t=gr(uv/.6,G_GLAZE),bi=gr(uv/.5,G_BRICK); float ch=texture(uNoise,uv*1.9+h*.1).r;
    float chip=pt==2?0.:step(.93,h21(c+5.))*smoothstep(.0008+fw,-.0008,edge-(ch-.56)*.050)*(1.-far)*(1.-m),bad=pt==2?0.:step(.965,h21(c+9.))*(1.-far); vec2 cr=q-.5-(h-.5)*.4; float crack=bad*smoothstep(.0011+fw,.0004,abs(cr.x*sz.x*(h.y*2.-1.)+cr.y*sz.y+(ch-.5)*.05))*(1.-m);
    float dirt=clamp(run*run*(.75+.5*ch)+.07*(1.-smoothstep(0.,.010,edge)),0.,1.); vec3 body=alb;
    alb=desat(alb*(.93+.11*v),.95+.1*h.x)*t.a*mix(1.,.84,step(.94,h.y)*(1.-far)); alb=mix(alb,alb*vec3(.52,.43,.32)+vec3(.010,.008,.005),dirt*.75);
    rough=clamp(t.b+.04*h.x+.40*dirt+.10*(smear-.45),.055,.8); rough=mix(rough,max(rough,.20),far); spec=.055;
    vec2 tilt=(h-.5)*.034*(1.-far),bev=smoothstep(vec2(gw+.0032),vec2(gw),ed)*.60*tight*(step(q,vec2(.5))*2.-1.),sl=t.rg*near2+tilt+bev;
    vec3 grout=mix(vec3(.21,.195,.17),body*.5,.15)*(.40+.75*ch)*(1.-.45*run); alb=mix(alb,grout,m); rough=mix(rough,.90,m); sl=mix(sl,bi.rg*.6*near2,m);
    float open_=max(chip,crack*.8); alb=mix(alb,mix(vec3(.42,.33,.25),vec3(.12,.10,.08),crack)*bi.a,open_); rough=mix(rough,.92,open_); sl=mix(sl,bi.rg*near2,chip); N=onto(N,sl);
  } else if(id==37){                               // poured concrete: the boards of the form, tie holes, stains, water on its way down. par: how wet and dirty
    vec4 t=gr(uv/1.5,G_CONCRETE),t2=gr(uv/.47+.3,G_CONCRETE); float big=ns(uv*.043+.2),mid=ns(uv*.17+.6),bd=pline(uv.y/.30,.006,f2.y/.30),lift=pline(uv.y/2.4,.0022,f2.y/2.4); vec2 th=(fract(uv/vec2(1.2,.9))-.5)*vec2(1.2,.9); float hole=smoothstep(.016+fw,.012,length(th));
    alb=desat(alb,.85)*mix(1.,t.a,.9)*mix(1.,t2.a,.35)*(.66+.44*big+.24*mid); alb*=1.-.16*bd; alb*=1.-.45*lift; alb*=1.-.75*hole;
    float wetk=smoothstep(.62-.42*par,.78-.36*par,mid*.55+big*.45+.18*(run-.3)),dirt=clamp(run*(.35+.9*par),0.,1.); alb=mix(alb,alb*vec3(.42,.38,.31),dirt); alb=mix(alb,vec3(.52,.50,.46),smoothstep(.62,.80,ns(uv*vec2(.55,.045)+.7))*smoothstep(.5,.7,big)*.35);      // lime that has seeped out
    alb*=mix(1.,.46,wetk); rough=mix(t.b+.05,.16+.20*t.b,wetk); spec=mix(.04,.045,wetk); N=onto(N,(t.rg*.9+t2.rg*.35)*near2*(1.-.75*wetk)+vec2(0.,.10*bd));
  } else if(id==38){                               // terrazzo: chips of marble in cement, brass strips, gum trodden black. par: how dirty
    vec4 t=gr(uv/.6,G_TERRAZZO); vec2 cell=floor(uv/1.22); float far=smoothstep(.004,.016,fw),big=ns(uv*.031),mid=ns(uv*.13+.4),cv=h21(floor(uv/.022)); float st=max(pline(uv.x/1.22,.0014,f2.x/1.22),pline(uv.y/1.22,.0014,f2.y/1.22));
    alb=desat(alb,1.)*mix(t.a,1.,far*.6)*(.86+.16*h21(cell))*(.80+.40*big); float dirt=clamp((par*.9+.15)*(smoothstep(.40,.72,mid)+.35*big),0.,1.); alb=mix(alb,alb*vec3(.50,.45,.38),dirt);
    vec2 gc=uv*2.7,gi=floor(gc),go=h22(gi); float gz=h21(gi+4.),gum=step(.84-.30*par,gz)*smoothstep(.012+fw*2.7,-.008,length((fract(gc)-.2-.6*go)*vec2(1.,.8+.5*go.x))-.028-.10*max(gz-.75,0.)); alb=mix(alb,vec3(.045,.042,.038),gum*.8);
    rough=clamp(t.b+.30*dirt-.06+.12*(smear-.5),.10,.85); float slick=smoothstep(.66-.16*par,.78-.16*par,big*.6+mid*.4); alb*=mix(1.,.62,slick); rough=mix(rough,.07,slick*.9); rough=mix(rough,.55,gum); spec=.045;
    N=onto(N,t.rg*near2*(1.-slick)); alb=mix(alb,vec3(.42,.30,.13),st*.8); metal=st*.8; rough=mix(rough,.32,st);
    if(uIndoor>.5&&uNPud>0&&Ng.y>.6){ vec3 w=laid(vP); if(w.x>.004){ alb*=mix(1.,.50,w.x)*mix(1.,.66,w.y*(.5+.5*w.z)); rough=mix(mix(rough,.24,w.x*.8),.045,w.y); spec=mix(spec,.055,w.y); metal*=1.-w.y; vec2 g=(vec2(nsl(vP.xz*.83+uTime*.013,1.),nsl(vP.zx*.83-uTime*.011+.4,1.))-.5)*.022; N=normalize(mix(N,vec3(-g.x,1.,-g.y),max(w.y,w.x*.5))); } }      // what has leaked through the vault lies in the hollows
  } else if(id==39){                               // steel: painted over and over, going to rust, or brushed bare
    vec4 pa=gr(uv/.8,G_PAINT),br=gr(uv/.5,G_BRUSHED),ru=gr(uv/.8+.4,G_RUST); float n=ns(uv*.31+.1)*.6+ns(uv*vec2(1.3,.4)+.5)*.4,bare=smoothstep(.55,.95,par),old=clamp(1.-abs(par-.5)*2.,0.,1.); float off=smoothstep(.62,.36,pa.a),rust=clamp(smoothstep(.74-.50*old,.86-.40*old,n+.10*(run-.3)+.20*off)+off*(.35+.65*old),0.,1.)*(1.-bare*.85);
    vec3 paint=alb*pa.a*mix(1.,.72,run*.8),steel=mix(vec3(.50,.49,.47),alb,.55)*br.a,rc=mix(vec3(.045,.021,.012),vec3(.185,.076,.028),clamp(ru.a*.9-.45+.5*n,0.,1.)); metal=bare*(1.-rust); alb=mix(paint,steel,bare); alb=mix(alb,rc,rust); alb=mix(alb,alb*.6,run*.3*bare);
    rough=mix(clamp(pa.b+.18*run+.1*(smear-.5),.15,.9),clamp(br.b+.18*run*run+.08*(smear-.5),.16,.8),bare); rough=mix(rough,ru.b,rust); N=onto(N,mix(mix(pa.rg,br.rg,bare),ru.rg*.9,rust)*near2);
  } else if(id==40){                               // the dead: skin gone grey and blotched, and where it has come open, wet meat. par: how much of it is open
    vec4 t=gr(uv/.05,G_PORES),me=gr(uv/.16,G_FLESH); float px=length(fwidth(vP)),fine=1.-smoothstep(.0004,.0020,px),n=ns(uv*1.7+.3),n2=ns(uv*5.3+.1),blo=ns(uv*.71+.6); float gash=smoothstep(.0,.10,par*1.25-.08-(n*.55+n2*.45)),rim=smoothstep(-.12,.0,par*1.25-.08-(n*.55+n2*.45))*(1.-gash);
    float vein=smoothstep(.055,.0,abs(ns(uv*2.3+.9)-.5))*smoothstep(.42,.60,blo); alb=desat(alb,.92)*(.72+.55*n)*mix(1.,t.a,.8*fine); alb=mix(alb,alb*vec3(.62,.60,.74),smoothstep(.52,.72,blo)*.8); alb=mix(alb,alb*vec3(.45,.50,.62),vein*.7); alb=mix(alb,vec3(.16,.035,.028),rim*.75);
    vec3 meat=mix(vec3(.13,.010,.009),vec3(.34,.17,.09),smoothstep(1.05,1.6,me.a)*.8)*(.45+.75*me.a); alb=mix(alb,meat,gash); rough=mix(clamp(t.b-.08+.2*(n2-.5),.24,.8),me.b*.8+.03,gash); rough=mix(rough,.22,rim*.7); spec=.038; wrap=.30; kind=gash>.5?0:1;
    N=onto(N,mix(t.rg*.7*fine,me.rg*1.1*(1.-smoothstep(.0008,.005,px)),gash));
  } else {                                         // blood: a dark lacquer while it is fresh, going brown and dull from the thin places inwards
    vec4 me=gr(uv/.4,G_FLESH); float n=ns(uv*2.1),n2=ns(uv*7.3+.4),fresh=smoothstep(.0,.30,par*1.3-.55*n2-.10+.25*vN.w),clot=smoothstep(.50,.72,n); alb=mix(alb*vec3(.40,.60,.65)+vec3(.018,.009,.005),alb*mix(vec3(1.),vec3(.42,.38,.40),clot),fresh)*mix(.8,1.25,n2);
    rough=mix(.70+.2*n2,mix(.045,.20,clot),fresh); spec=mix(.035,.05,fresh); N=onto(N,me.rg*(mix(.35,.16,fresh)+.45*clot*fresh)*near2); emi=vec3(0.);
  }
#endif

#if defined(P_CUT)&&!defined(LOW)
  if(uJit.z>0.&&alpha<.30+.40*ign(gl_FragCoord.xy,uJit.z)) discard;      // one sample a pixel: the edge of a leaf comes together over several pictures
#endif
  // ---- lighting
#ifdef P_GROUND
  if(uIndoor<.5 && Ng.y>.6 && (id==2||id==3||id==19)) {
    float sheet=uWet*(.14+.86*smoothstep(.22,.72,nsl(vP.xz*.27,1.)*.67+nsl(vP.xz*1.75,0.)*.33));
    float cover=max(sheet,film.y);
    film.x=mix(cover,film.x,.52);
    film.y=max(film.y,sheet*(id==3?.09:.20));
  }
#endif
#ifdef P_GROUND
  // The cut vertices carry local coordinates. Through lane markings as well
  // as paving, expose a dark substrate, crushed stone and fissures at the lip.
  // Pigment and water follow the carved triangles, never a floating quad.
  int fractureTag=(vId>>8)&255;
  if(uIndoor<.5 && (fractureTag==252 || fractureTag==253)){
    bool smallHit=fractureTag==252;
    vec2 p=vP.xz;
    float grit=nsl(p*(smallHit?4.7:1.7),.2);
    float salt=nsl(p*(smallHit?28.:7.4),.15);
    float q=length(uv)+(grit-.5)*.23+(salt-.5)*.11;
    float broken=1.-smoothstep(.72,.89,q);
    float dust=1.-smoothstep(.63,1.29,q);
    float lip=smoothstep(.43,.69,q)*(1.-smoothstep(.70,.97,q));
    vec2 stonePos=p*(smallHit?37.:5.2)+(grit-.5)*.41;
    vec2 blockID=floor(stonePos),cellUV=fract(stonePos);
    float first=4.,second=4.,tone=0.;
    for(int zz=-1;zz<=1;++zz)for(int xx=-1;xx<=1;++xx){
      vec2 b=vec2(xx,zz);
      vec2 h=h22(blockID+b);
      vec2 d=b+.15+.70*h-cellUV;
      float r=dot(d,d);
      if(r<first){second=first;first=r;tone=h.x;}
      else second=min(second,r);
    }
    float aa=clamp(fg*(smallHit?39.:5.8),.025,.40);
    float split=(1.-smoothstep(.015,.045+aa,second-first))*(1.-smoothstep(.06,.40,aa));
    float ray=atan(uv.y,uv.x+.00001)*1.75+(grit-.5)*.24;
    float crack=(1.-smoothstep(.001,.022+min(fw,.09),abs(fract(ray+.5)-.5)))*smoothstep(.41,.78,q)*(1.-smoothstep(.89,1.39,q));
    vec3 fill=mix(vec3(.013,.012,.014),vec3(.066,.056,.049),tone)*(.4+.9*salt);
    fill+=lip*mix(vec3(.025,.025,.024),vec3(.18,.16,.134),tone)*(.3+salt);
    fill*=mix(.67,1.,smoothstep(.16,.71,q));
    alb=mix(alb*(1.-.56*dust),fill,broken);
    alb*=1.-.82*max(crack,split*max(lip,.7*broken));
    N=normalize(mix(N,Ng,dust*.73));
    rough=mix(rough,.965,dust);
    wet*=1.-.88*dust;
    film*=1.-.88*dust;
  }
#endif
#ifdef P_GROUND
  // Water drains off steep surfaces. Preserve the underlying aggregate and joints.
  film.y*=smoothstep(.90,.998,Ng.y);
  film.x*=smoothstep(.51,.91,Ng.y);
  float beads=0.;
  if(hi&&uRain>.04&&film.y>.07&&dist<17.&&fg<.048){
    vec2 impact=dropRings(vP.xz,.42,1.7);
    float cover=film.y*uRain*(1.-smoothstep(.009,.048,fg));
    beads=dot(impact,impact)*cover;
    N=normalize(N+vec3(impact.x,0.,impact.y)*(.24*cover));
  }
#endif
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  if(!(dot(N,N)>.5)) N=Ng; { vec3 u=dFdx(N),v=dFdy(N); float a=rough*rough; rough=sqrt(sqrt(min(a*a+min(.35*(dot(u,u)+dot(v,v)),.16)*(1.-.85*film.x),1.))); }      // normals that turn within a pixel widen the highlight instead of making it sparkle
#ifdef P_GROUND
  // Perceptual roughness also drives the reflected footprint in the half-res pass.
  float waterFill=film.y*(.72+.28*film.z);
  rough=mix(rough,mix(.345,.144,waterFill),film.x*.66+.32*waterFill);
#endif
  gF0=mix(vec3(spec),alb,metal);
#ifdef P_WALL
  if(uIndoor<.5){
    if(fac||cur||brick||stone) alb*=mix(vec3(.69,.75,.88),vec3(.47,.52,.67),uNight);
    if(fac||cur) {
      // Service spines and addressable light belts, filtered in metres for distant towers.
      float key=h11(floor(dot(vP.xz,Ng.xz)*.48)+floor(par*32.));
      vec3 led=ndSpectrum(key);
      float interval=cur?15.6:19.2;
      float y=abs(mod(uv.y+.21,interval)-.25);
      float thick=.09+.07*step(.72,key);
      float belt=clamp((thick-y)/max(.01,f2.y)+.5,0.,1.)*min(1.,thick*2./f2.y);
      float x=abs(mod(uv.x+.14,19.2)-.14);
      float spine=clamp((.078-x)/max(.01,f2.x)+.5,0.,1.)*min(1.,.15/f2.x);
      float line=max(spine*step(.64,key),belt*(cur?1.:step(.22,key)));
      emi+=led*line*uGain*(1.28+.22*sin(uTime*.9+key*41.+vP.y*.18));
      glass*=mix(vec3(1.),vec3(.49,.72,1.)+led*.58,.64);
    }
  }
  if(pane>=.999){                                  // nothing but glass in this pixel: what lies behind it is reckoned already, only the shine of the lamps is missing
    vec3 ld=vec3(0.),ls=ld; lamps(vP,N,V,rough,wrap,ld,ls); if(!hi&&uIndoor>.5) emi=min(emi,vec3(2.)); oC=out_(glass+ls*.5+emi,0.);
#ifndef LOW
    gN=N; gS=(.04+.96*pow(1.-clamp(dot(N,V),.03,1.),5.))*(1.-hazeAmt(vP)); gR=.06;
#endif
    return;
  }
#else
  const bool known=false; const float sh=0.;
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?known?sh:shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*(id==35?sn*smoothstep(0.,.45,ndl):sn); vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); gFilm=Ng.y>.6?film.x:0.;
#ifdef P_BASE
  gCoat=clear;
#endif
  lamps(vP,N,V,rough,wrap,ld,ls); gFilm=0.; if(uIndoor>.5) ld/=1.+.7*max(lum(ld)-.6,0.); vec3 amb=ambient(N,vP.y); vec3 dif3=vec3(dif); if(kind==1){ const vec3 w3=vec3(.36,.24,.18); dif3=max((ndl+w3)/(1.+w3),0.)*mix(sn,1.,.10); amb=mix(amb,ambient(normalize(N+vec3(0.,.8,0.)),vP.y)*vec3(1.05,.99,.95),.5); } if(kind==3) dif3*=.66;
  vec3 F0=mix(vec3(spec),alb,metal),dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.),nl=max(ndl,0.),a2=a*a; vec2 ab=splitSum(rough,nv); vec3 ec=1.+F0*(1./max(ab.x+ab.y,.05)-1.),own=F0*ab.x+ab.y;      // own: what the surface mirrors of light from all round. ec: light that bounces more than once between its facets
  vec3 c=dcol*(1.-own)*(uSunCol*dif3*burley(nl,nv,vh,rough)+amb+ld)+(kind==2?.2:1.)*ls*ec;
  if(sn>0.&&kind!=2){ float dd=nh*nh*(a2-1.)+1.,f=1.-vh; f=f*f*f*f*f; c+=uSunCol*(F0*(1.-f)+f)*ec*(min(a2/(dd*dd)*ggxV(nl,nv,a2)*.6,18.)*nl*sn); }
  vec3 R=reflect(-V,N);
#ifdef P_GROUND
  if(Ng.y>.6){
    float angle=1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.);
    float sheen=uNight*(id==2||id==19?.205:.086)*angle*angle*angle;
    float fresnel=.043+.957*pow(angle,3.8);
    float level=mix(film.x*.87,1.,waterFill);
    mw=mix(sheen,fresnel,level)*(1.-wet.y);
    c*=1.-.26*waterFill*film.z;
    // The short glints use incident light, rather than a white particle sprite.
    c+=beads*(min(ld,vec3(2.))*.28+uPal[8].rgb*.21);
  }
  if(!hi||mw==0.||film.x<=0.)
#endif
  c+=ENV(normalize(mix(R,N,a*rough*.6)),rough)*own*ec*(uIndoor>.5?smoothstep(-.35,.25,dot(R,Ng)):mix(.55,1.,metal)*(1.-.45*smoothstep(.5,1.,rough)));      // little of the open sky reaches a surface down in a street
#ifdef P_BASE
  if(clear>0.){
    float f0=id==17?.061:.04, Fc=f0+(1.-f0)*pow(1.-nv,5.);
    float lacquer=mix(.129,.086,uWet)+clamp((rough-.3)*.31,0.,.21);
    vec3 coat=id==17?bodyReflection(R,lacquer):ENV(R,mix(.05,.20,uNight));
    c=mix(c,coat,Fc*clear);
    c+=(uSunCol*pow(clamp(dot(R,uSun),0.,1.),410.)*3.1*sn+gShine)*clear;
  }
  if((kind==1||id==11||id==35||id==17||id==7)&&dist<28.){
    vec3 side=normalize(cross(V,vec3(.0001,1.,0.))+vec3(.00001));
    vec3 overhead=vec3(0.,1.,0.);
    vec3 fill=normalize(.54*V+.47*overhead-.72*side);
    vec3 rim=normalize(-.54*V+.35*overhead+.74*side);
    float near=1.-smoothstep(6.,28.,dist);
    float fres=pow(max(0.,1.-nv),2.6);
    vec3 e=mix(vec3(.045,.069,.081),vec3(.035,.089,.125),uNight);
    // Cloth picks up a grazing sheen. Use the actual light grid and soften
    // the boundary on a wet panel at the far end of the reflection LOD.
    float litEdge=fres*(1.-smoothstep(15.,28.,dist))*uNight;
    vec3 local=ld/(1.+lum(ld));
    if(id==35||id==11) c+=litEdge*(.065*local+.21*e)*(.6+dcol);
    if(id==17)c+=litEdge*clear*(.045+.063*uWet)*local;
    if(kind==1)c+=litEdge*vec3(.13,.072,.052)*dcol*(.4+local);
    c+=near*(e*(.47+max(dot(N,fill),0.))*dcol
         +vec3(.33,.216,.135)*pow(max(dot(N,rim),0.),2.)*fres*(.65+.35*uNight));
#ifndef LOW
    // A broad, prefiltered sample of the last city capture supplies off-camera fill.
    if(uCarStrength>0. && uIndoor<.5 && dist<15.){
      vec3 bounce=textureLod(uCarCity,normalize(N+.19*overhead),5.).rgb;
      c+=dcol*min(bounce,vec3(1.12))*uCarStrength*.30*(1.-smoothstep(5.,15.,dist));
    }
#endif
  }
#endif
#if defined(P_BASE)||defined(P_CUT)
  if(kind==2){                                     // hair shines along bands that lie across it, a white one and one in its own colour
    float k0=(strand-.5)*.26; vec3 t1=normalize(grain+N*(k0-.07)),t2=normalize(grain+N*(k0+.10)); vec3 H2=normalize(V+normalize(vec3(uSky.x*.3,1.,uSky.z*.3)));
    vec4 d4=vec4(dot(t1,H),dot(t2,H),dot(t1,H2),dot(t2,H2)); d4=sqrt(max(1.-d4*d4,0.)); d4=vec4(pow(d4.x,120.),pow(d4.y,24.),pow(d4.z,60.),pow(d4.w,14.));
    c+=gleam*(uSunCol*sn*smoothstep(-.15,.5,ndl)*(vec3(.013)*d4.x+alb*.30*d4.y)+amb*(vec3(.018)*d4.z+alb*.20*d4.w)*smoothstep(-.3,.6,N.y+.3)); }
  if(kind==1){ float f5=pow(1.-max(dot(N,V),0.),4.),lu=dot(alb,vec3(.3,.55,.15)); c+=ambient(reflect(-V,N),vP.y)*mix(alb/max(lu,.02),vec3(1.),.45)*(.034+.11*f5*smoothstep(-.35,.25,N.y))*mix(1.55,.75,smoothstep(.06,.30,lu))*smoothstep(.012,.05,lu); }      // skin has a sheen of its own, which is most of what one sees of dark skin in the shade
  if(kind==3){ vec3 K=normalize(V*.8+vec3(0.,.46,0.)+cross(V,vec3(0.,1.,0.))*.42); c+=gleam*(amb*2.6+ld+uSunCol*.35*sn)*smoothstep(.9905,.9955,dot(N,normalize(K+V*.35)))*.8; }      // every living eye holds a window
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
#ifdef LOW
  if(uIndoor>.5) emi=min(emi,vec3(2.));             // the lamps themselves are reckoned with as lights
#endif
  c+=emi;
#if defined(P_GROUND)||defined(P_WALL)
  if(uIndoor<.5){  // the corner belongs to a crew: its road, pavement and façades take on that crew's colour. Below the street, nothing
    float tw=0.; vec3 tc=vec3(0.);
    for(int i=0;i<12;i++){
      if(uTurfC[i].a<.001) continue;
      vec2 td=vP.xz-uTurf[i].xy; float tr=uTurf[i].z, tl2=dot(td,td);
      if(tl2>=tr*tr) continue;
      float t0=uTurf[i].w*(1.-smoothstep(tr*.32,tr,sqrt(tl2)));
      if(t0>tw){tw=t0; tc=uTurfC[i].rgb;}
    }
    if(tw>.001){
      float tl=dot(c,vec3(.299,.587,.114));
      c=mix(c, c*mix(vec3(1.),tc,.62) + tc*(tl*.18+.006+.019*uNight), tw*.45);
    }
  }
#endif
#ifndef LOW
  gN=N; gR=rough; gS=lum(own*ec)*(uIndoor>.5?1.:mix(.55,1.,metal));
#ifdef P_BASE
  if(clear>0.){ float k0=(.05+.95*pow(1.-nv,5.))*clear; if(k0>gS*.5){ gS=max(gS,k0); gR=id==17?clamp(.115+(rough-.31)*.27,.1,.33):.08; } }
#endif
#ifdef P_WALL
  gS*=1.-pane; if(pane>.5){ gS=.04+.96*pow(1.-nv,5.); gR=.06; }
#endif
  gS*=1.-hazeAmt(vP);
#endif
#ifdef P_CUT
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
void main(){ shade();
#ifdef LOW
  if(uPlane < -15000.) oC.a=2.+length(vP-uCam);
#endif
#ifndef LOW
  oV=vWas.z>.05?gl_FragCoord.xy/uRes-uJit.xy-(vWas.xy/vWas.z*.5+.5):vec2(9.); if(!(dot(gN,gN)>.5)) gN=normalize(vN.xyz+vec3(0.,1e-4,0.));
  oG=vec4(octE(gN),(floor(clamp(gR,0.,1.)*31.+.5)*32.+floor(sqrt(clamp(gS,0.,1.))*31.+.5))/1023.,0.);
#endif
}
)GLSL";
// ---- helper, particle and post shaders ----

// Puts rectangles of a kept shadow map back into the one that is drawn on. uRun: x and y of both corners in 32nds of the map, six bits each.
static const char *VS_AGAIN = R"GLSL(
uniform ivec4 uRun[64];
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6,r=uRun[i>>2][i&3]; vec2 a=vec2(r&63,(r>>6)&63),b=vec2((r>>12)&63,(r>>18)&63); gl_Position=vec4(vec2(c==1||c==2||c==4?b.x:a.x,c>1&&c!=3?b.y:a.y)/16.-1.,0.,1.); }
)GLSL";
static const char *FS_AGAIN = R"GLSL(
uniform sampler2DArray uShadow; uniform int uLayer;
void main(){ gl_FragDepth=texelFetch(uShadow,ivec3(ivec2(gl_FragCoord.xy),uLayer),0).r; }
)GLSL";
static const char *FS_DEPTH = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId;
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>.13) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy).a<.5) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
)GLSL";

// The same for the main view, see Renderer::lay(): depth only where the scene shader is sure to keep its pixel. It asks as that does and is a little stricter. Locks of hair are left to it.
static const char *FS_KEEP = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId; uniform sampler2DArray uAtlas; uniform float uTurn;
float ign(vec2 p,float f){ p+=5.588238*mod(f,64.); return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }
void main(){ int id=vId&255; float par=float((vId>>8)&255)/255.,alpha=1.; vec2 uv=vUV,dx=dFdx(uv),dy=dFdy(uv);
  if(id==6){ alpha=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))).a; if(alpha<.36) discard; if(par>.5) alpha=1.; }
  else if(id==12){ vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); }
  else if(id==33) discard;
  else { vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085,f=abs(fract(g)-.5),f2=max(abs(dx),abs(dy))+1e-6; float d=.5-max(f.x,f.y),k=max(f2.x,f2.y)/.085; if(mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k))<.07) discard; alpha=.30+.40*mix(1.-smoothstep(.10-k*.7,.10+k*.7,d),.36,smoothstep(.4,1.,k)); }
  if(alpha<.303+.40*ign(gl_FragCoord.xy,uTurn)) discard; }
)GLSL";

static const char *VS_FULL = R"GLSL(
out vec2 q;
#ifdef EYE
flat out float vEye; uniform sampler2D uMeter;
#endif
void main(){ q=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(q*2.-1.,.99999,1.);
#ifdef EYE
  vEye=texelFetch(uMeter,ivec2(0),0).r;
#endif
}
)GLSL";

static const char *FS_SKY = R"GLSL(
in vec2 q; out vec4 o; uniform mat4 uIVP;
float dens(vec2 p){ vec2 w=vec2(texture(uNoise,p*.7+.31).g,texture(uNoise,p*.7+.77).g)-.5; return texture(uNoise,p+w*.05).r*.72+texture(uNoise,p*3.1+w*.12+.4).r*.28; }
void main(){ vec4 f=uIVP*vec4(q*2.-1.,1.,1.); vec3 d=normalize(f.xyz/f.w-uCam); vec3 c=skyCol(d); float s=dot(d,uSky.xyz),mu=max(s,0.),ms=max(dot(d,uMoon.xyz),0.);
  if(uSky.w>.01&&d.y>0.){ vec3 a=abs(d); vec3 k=a.x>a.y&&a.x>a.z?vec3(d.yz/a.x,sign(d.x)):a.y>a.z?vec3(d.xz/a.y,sign(d.y)*2.):vec3(d.xy/a.z,sign(d.z)*3.); vec2 g=k.xy*95.,gi=floor(g); vec2 h=h22(gi+k.z*37.); float m=h21(gi+k.z*11.); float r=length(fract(g)-.2-.6*h),w=max((fwidth(g.x)+fwidth(g.y))*.55,.03); if(w<.8) c+=vec3(.85,.92,1.)*uSky.w*pow(max(0.,(m-.95)*20.),3.)*smoothstep(w,0.,r)*.30*smoothstep(.06,.55,d.y)*(.75+.25*sin(uTime*(2.+m*5.)+m*90.)); }      // stars, few of them over a lit city
  if(uMoon.w>.001){ float md=smoothstep(.99990,.99994,ms); vec3 mx=normalize(cross(uMoon.xyz,vec3(0,1,0))),my=cross(mx,uMoon.xyz); vec2 mp=vec2(dot(d,mx),dot(d,my))*70.; float mr=.72+.5*(nsl(mp*.11+.2,1.)-.5)-.35*smoothstep(.5,.62,nsl(mp*.05+.6,1.)); c+=uMoon.w*(vec3(1.,.96,.88)*md*mr*1.6+vec3(.20,.24,.34)*(pow(ms,900.)*.30+pow(ms,60.)*.05)); }
  if(d.y>.004){ vec2 p=d.xz/(d.y+.11); vec2 e=normalize(uSky.xz+1e-5);
    float ci=texture(uNoise,vec2(dot(p,vec2(.8,.6))*.012,dot(p,vec2(-.6,.8))*.060)+uTime*.0002).r; c=mix(c,uPal[12].rgb*.74+uPal[14].rgb*.53*mu*mu,smoothstep(.52,.80,ci)*.34*smoothstep(.05,.3,d.y));                          // high streaks
    vec2 u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32; float cl=smoothstep(.515,.625,n)*smoothstep(.015,.13,d.y); float lit=clamp(.5+(n-n2)*5.5,0.,1.)*mix(1.,.62,smoothstep(.60,.80,n))*(1.-.55*uCloud);       // fair-weather heaps, lit from the sun side
    vec3 cc=mix(uPal[13].rgb,uPal[12].rgb,lit)+uPal[14].rgb*pow(mu,6.)*(1.-.6*cl)*(1.-uCloud)+uMoon.w*vec3(.10,.12,.17)*pow(ms,24.)*(1.-cl*.7); c=mix(c,mix(cc,hazeCol(d),smoothstep(.22,.03,d.y)*.7),cl*.90); }
  c+=uPal[15].rgb*smoothstep(.99955,.99985,s)*(1.-uCloud); if(d.y<0.) c=mix(c,hazeCol(d),smoothstep(0.,-.03,d.y)); o=vec4(mix(c,hazeCol(d),uFog.w*exp(-max(d.y,0.)*5.)),0.); }
)GLSL";

static const char *VS_PART = R"GLSL(
layout(location=0) in vec4 aPS; layout(location=1) in vec4 aCol; layout(location=2) in vec2 aQ; layout(location=3) in vec2 aK;
uniform mat4 uVP; out vec4 vC; out vec2 vQ; flat out vec2 vK; flat out float vS; out vec3 vP; out vec3 vL;
void main(){ vC=aCol; vQ=aQ; vK=aK; vS=aPS.w; vP=aPS.xyz; vL=vec3(0.); if(aK.x<7.5){ vL=uPal[17].rgb*lampGlow(vP); vec3 sp=vec3(0.); lamps(vP,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,vL,sp); vL/=max(1.,max(vL.r,vL.g)); } gl_Position=uVP*vec4(aPS.xyz,1.); }
)GLSL";
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim, 10 the star of a muzzle flash
static const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; layout(location=0) out vec4 o; layout(location=2) out vec4 oR; uniform sampler2DArrayShadow uShadow; uniform sampler2D uZ; uniform float uSoft;
// oR.a: how little the past says about this pixel (quick bright things). uSoft 1: uZ holds the depth of the scene in metres, half size, for a soft meeting with walls and floor
float soften(float d){ return uSoft>.5?clamp((texture(uZ,gl_FragCoord.xy/uRes).r-1./gl_FragCoord.w)/d,0.,1.):1.; }
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb; oR=vec4(0.,0.,0.,k>1.5&&k<2.5||k>5.5&&k<6.5||k>9.5?1.:k<.5||k>3.5&&k<5.5?.34:0.);
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>9.5){ vec2 w=vQ+(vec2(nsl(vQ*.21+sd,0.),nsl(vQ*.21+sd+.5,0.))-.5)*.30; float an=atan(w.y,w.x),n=nsl(vec2(cos(an),sin(an))*.55+sd,0.),p=pow(abs(cos(an*(4.+floor(h11(sd)*3.))*.5+sd*9.)),9.); a=clamp(1.-r/(.18+.85*p*smoothstep(.25,.75,n)),0.,1.); a=a*(.35+1.1*a)+exp(-r*r*34.)*1.3; o=vec4(mix(c,vec3(1.),smoothstep(.3,1.1,a))*a*14.*mix(uGain,1.,.4)*vC.a,min(a*.35,.5)*vC.a); return; }      // 10 the star of a shot
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r)*soften(.1+vS*.35); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float n1=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.),n2=nsl(vQ*.24+sd*.71+(n1-.5)*.10,1.),n=n1*.62+n2*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*max(smoothstep(-.10,.12+vS*.3,vP.y),step(vP.y,-1.))*soften(.12+vS*.7); vec3 rt=normalize(cross(vd,vec3(0.,1.,0.))+vec3(1e-4,0.,0.)),N=normalize(rt*(vQ.x*.9+(n1-.5)*2.2)+cross(rt,vd)*(vQ.y*.9+(n2-.5)*2.2)-vd*(sqrt(max(1.-r*r,0.))+.3)); c*=sky*(1.15+.42*N.y)*mix(.80,1.22,n)+uSunCol*sh*(.16+.34*max(dot(N,uSun),0.)*smoothstep(.05,.5,vS)+.75*pow(mu,5.)); }      // billows with a lit and a shaded side
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }
)GLSL";

// Falling rain: streaks in a box that travels with the camera, placed from their number alone. They catch the light of lamps they fall past.
static const char *VS_RAIN = R"GLSL(
uniform mat4 uVP; uniform sampler2D uRoof; out vec2 vQ; out vec3 vC; 
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i); vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(30.,16.,30.); vec3 v=vec3(-1.1,-8.6-1.6*h.x,.7);
  vec3 p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; vec3 dir=normalize(v); vec4 k=uVP*vec4(p+dir*.15,1.); vec2 m=.25+.25*vec2(length(vec3(uVP[0].x,uVP[1].x,uVP[2].x)),length(vec3(uVP[0].y,uVP[1].y,uVP[2].y)));
  gl_Position=vec4(0.,0.,2.,1.); vQ=vec2(0.); vC=vec3(0.); if(h.z>uRain*1.05||k.w<-.25||any(greaterThan(abs(k.xy),k.w+m))) return;      // most fall beside the picture and need no lamps
  vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; if(min(u.x,u.y)>0.&&max(u.x,u.y)<1.&&textureLod(uRoof,u,0.).r<t.z*.5+.5-.0005) return;
  vec3 e=p-uCam; float d=length(e); vec3 sd=normalize(cross(dir,e)); float radius=.0011+.00135*h.y;
  float w=max(radius,d*.90/uRes.y),al=min(radius/w*2.,1.)*(1.-smoothstep(8.,15.,d))*smoothstep(.85,3.6,d); vec3 l=uPal[8].rgb*.50+uSunCol*.05,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); vC=(l/(1.+max(l.r,max(l.g,l.b))*.72))*(al*(.9+.32*h.y)); vQ=vec2(q.x,q.y);
  p+=sd*q.x*w+dir*(q.y*(.14+.15*h.x)); gl_Position=uVP*vec4(p,1.); }
)GLSL";
static const char *FS_RAIN = R"GLSL(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; layout(location=2) out vec4 oR; void main(){ float a=(1.-abs(vQ.x))*smoothstep(0.,.48,vQ.y)*(1.-smoothstep(.77,1.,vQ.y))*.65;
  oR=vec4(0.,0.,0.,clamp(.85*a,0.,.45)); o=vec4(vC*a,a*.13); }
)GLSL";

static const char *FS_LINZ = R"GLSL(
out vec4 o; uniform sampler2D uDepth; uniform mat4 uP; void main(){ o=vec4(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy)*2,0).r*2.-1.+uP[2][2])); }        // half-size view depth
)GLSL";
// A pattern of eight levels in the stencil bits, another one every picture. Things that dissolve or stand in the way of the camera are drawn where their share allows.
static const char *FS_STIPPLE = R"GLSL(
out vec4 o; uniform float uFrame; uniform int uBit; void main(){ if(((int(ign(gl_FragCoord.xy,uFrame)*8.)>>uBit)&1)==0) discard; o=vec4(0.); }
)GLSL";
// Reflections, half size: follows the mirrored ray through the picture itself. Wet ground, water and dark asphalt mark themselves in the picture's alpha and get
// everything from here; what is not found comes from the sky and the stand-in canyon. All other glossy things already hold their share of the surroundings, so
// they get the difference between what the ray finds and that.
static const char *FS_SSR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ,uNrm,uDim; uniform mat4 uVP; uniform vec3 uRight,uUp,uFwd; uniform float uFrame;
uniform samplerCube uCarCity; uniform float uCarStrength; uniform vec3 uCarAt;
// World-space ray against a radial depth field. March in metres, then
// bisect the first crossing of a surface. Sky, occlusions and the far side
// of a discontinuity fall back to the uncorrected reflection.
vec3 districtTrace(vec3 origin,vec3 ray, float rough) {
  vec3 delta=origin-uCarAt;
  float t=.055, prev=0., level=clamp(.24+rough*11.,.4,4.7);
  vec3 result=ray;
  float start=length(delta);
  if(start>.08&&start<25.){
    for(int i=0;i<16;++i){
      vec3 v=delta+t*ray;
      float radius=length(v);
      float surface=textureLod(uCarCity,v,0.).a-2.;
      if(surface<.01) { prev=t;t=t*1.72+1.6; if(t>120.)break;continue; }
      float gap=surface-radius;
      if(gap<.035){
        if(i==0)break;
        float a=prev,b=t;
        for(int j=0;j<5;++j){
          float mid=(a+b)*.5;
          vec3 q=delta+ray*mid;
          float d=textureLod(uCarCity,q,0.).a-2.;
          if(d>.0 && d<length(q)+.025)b=mid;else a=mid;
        }
        vec3 h=delta+ray*b;
        float err=abs(textureLod(uCarCity,h,0.).a-2.-length(h));
        float trust=(1.-smoothstep(.06,.42+length(h)*.035,err))*smoothstep(.23,.71,dot(normalize(h),ray));
        result=mix(ray,normalize(h),trust);
        break;
      }
      prev=t; t+=clamp(gap*.79,.105,1.3+t*.78);
      if(t>165.)break;
    }
  }
  return min(textureLod(uCarCity,result,level).rgb,vec3(7.5));
}
vec3 at(vec2 u,float z){ return uCam+(uFwd+uRight*(u.x*2.-1.)+uUp*(u.y*2.-1.))*z; }
vec3 boxedAt(vec3 w,vec3 d){ if(uIndoor<.5||any(lessThan(w,uProbe[1].xyz-.3))||any(greaterThan(w,uProbe[2].xyz+.3))) return d; vec3 i=d+1e-5*(step(0.,d)*2.-1.),k=max((uProbe[1].xyz-w)/i,(uProbe[2].xyz-w)/i); return w+d*min(k.x,min(k.y,k.z))-uProbe[0].xyz; }      // as boxed() in the scene
void main(){
  ivec2 centre=ivec2(gl_FragCoord.xy)*2;
  float m=texelFetch(uTex,centre,0).a;
  vec4 g=uFrame<0.?vec4(0.):texelFetch(uNrm,centre,0); vec2 rs=glossOf(g); bool own=m<.004; if(own&&(rs.y<.02||rs.x>.62)){ o=vec4(0.); return; }
  float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec2 sampleUV=(vec2(centre)+.5)/vec2(textureSize(uTex,0));
  vec3 p=at(sampleUV,z),V=normalize(uCam-p); float d=length(uCam-p); ivec2 t4=ivec2(gl_FragCoord.xy)&3; int b4=(t4.x^t4.y)&1,c4=t4.y&1,d4=((t4.x^t4.y)>>1)&1,e4=t4.y>>1; vec2 r=(vec2(b4*8+c4*4+d4*2+e4,e4*8+d4*4+c4*2+b4)+h21(gl_FragCoord.xy+7.))/16.;      // sixteen directions in every 4 x 4 pixels, which the pass that adds the reflections averages
  if(uFrame>=0.) r=fract(r+vec2(.754878,.569840)*mod(uFrame,64.)); vec3 n,R,c; float rg;
  if(own){ if(z>160.){ o=vec4(0.,0.,0.,rs.y); return; } n=octD(g.xy); if(dot(n,V)<0.) n=reflect(n,V); rg=rs.x*rs.x; vec3 X=normalize(cross(n,abs(n.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.))),Y=cross(n,X); float a=6.2832*r.x,k=rg*sqrt(r.y/(1.03-r.y))*.48; R=reflect(-V,normalize(n+(X*cos(a)+Y*sin(a))*min(k,.7))); if(dot(R,n)<.02) R=normalize(R+n*(.03-dot(R,n))); c=vec3(0.); }
  else {
    if(p.y<-1.2&&uCam.y>-30.&&uSky.y>-2.&&uPal[16].w!=.05){ vec4 w=river(p.xz,.55+.25*uRain); n=normalize(vec3(-w.x,1.,-w.y)); rg=clamp(sqrt(max(w.z,0.))*.73,.006,.15); }      // open water
    else {
      // Ground roughness carries the drainage and wheel-track masks from the
      // material pass. For MSAA there is no normal sheet, so reuse pools().
      float wetness=uWet;
      float puddle=uFrame<0.?pools(p.xz).y:1.-smoothstep(.18,.37,rs.x);
      float nearWater=(1.-smoothstep(8.,23.,d))*puddle;
      float level=clamp(wetness*.76+puddle*.24,0.,1.);
      float lod=clamp(log2(max(.12*d,1.)),0.,4.);
      vec2 textureSlope=textureLod(uNoise,p.xz*.87,lod).rg-.5;
      vec2 b=textureSlope*(.046-.039*puddle)/(1.+d*.075);
      if(uRain>.04&&nearWater>.025)
        b+=dropRings(p.xz,.42,1.7)*(.055*nearWater*uRain);
      n=normalize(vec3(b.x,1.,b.y));
      float textureRoughness=uFrame<0.?.38:rs.x;
      rg=mix(.064,mix(.019,.032,smoothstep(.22,.62,textureRoughness)),level);
      rg=mix(rg,.005+.006*uRain,puddle);
    }
    // A longer lobe in the incidence plane stretches lights down the street.
    // Avoid a wide screen-space blur that crosses cars, paint and kerbs.
    vec3 f=normalize(vec3(-V.x,0.,-V.z)+1e-5);
    n=normalize(n+f*(r.x-.5)*rg*.72+cross(f,vec3(0,1,0))*(r.y-.5)*rg*.13);
    R=reflect(-V,n); if(R.y<.01) R=normalize(vec3(R.x,.01,R.z));
    c=envAt(R,clamp(.07+rg*4.2,.09,.55),p.y+1.);
  }
  float t=(own?.04:.12)+z*.012,s0=0.,L=0.;
  bool hit=false,hid=false;
  float grow=1.19+.016*r.x,most=own?90.:760.;
  vec4 h0=uVP*vec4(p,1.),hd=uVP*vec4(R,0.);
  float bias=own?.012*z:0.;
  // The farther the current segment, the larger its permissible crossing.
  for(int i=0;i<36;i++){
    vec4 h=h0+hd*t;
    if(h.w<.1)break;
    vec2 u=h.xy/h.w*.5+.5;
    if(min(u.x,u.y)<0.||max(u.x,u.y)>1.)break;
    float dz=h.w-textureLod(uZ,u,0.).r;
    if(dz>bias&&dz<(own?.16:.36)+(t-s0)*1.12){hit=true;L=t;break;}
    hid=hid||dz>0.;s0=t;
    t=t*grow+(own?.05:.10);
    if(t>most)break;
  }
  if(hit){
    float a=s0,b=L;
    for(int i=0;i<5;i++){
      float mt=(a+b)*.5;vec4 h=h0+hd*mt;
      vec2 u=h.xy/h.w*.5+.5;
      if(h.w>textureLod(uZ,u,0.).r+bias)b=mt;else a=mt;
    }
    vec4 h=h0+hd*b;
    vec2 u=h.xy/h.w*.5+.5;
    vec2 e=smoothstep(vec2(.003),vec2(.068,.086),min(u,1.-u));
    // Reject crossings behind thin poles and moving car silhouettes. Near
    // the screen border the remaining weight fades into the local probe.
    float error=abs(h.w-textureLod(uZ,u,0.).r-bias);
    float slack=.12+.018*h.w+2.*(b-a);
    float trust=e.x*e.y*(1.-smoothstep(slack,slack*3.,error));
    float sp=rg*b/max(.01,z+b*.6)*uRes.y*(own?.91:.30);
    float ml=clamp(log2(max(sp,1.)),own?.85:.22,own?4.6:3.3);
    vec2 at_=u+(r.yx-.5)*exp2(ml)*(own?vec2(.38):vec2(.16,.42))/uRes;
    vec3 k=textureLod(uDim,at_,max(ml-1.,0.)).rgb;
    if(ml<1.)k=mix(textureLod(uTex,at_,0.).rgb,k,ml);
    float l=lum(k)*uExp;
    if(own){
      k*=min(1.,mix(3.5,.8,smoothstep(.10,.34,rs.x))/max(l,1e-3));
      float f=trust*(1.-smoothstep(.42,.62,rs.x))*(1.-smoothstep(.35,.75,dot(R,V)))*(1.-smoothstep(100.,160.,z));
      c=(k-envAt(boxedAt(p,R),rs.x,p.y))*f;
    }else{
      float well=mix(4.5,1.55,smoothstep(.012,.065,rg));
      float gain=1.+uNight*.85*smoothstep(.06,.48,l);
      k*=gain*well/(well+max(l-.55,0.)*gain);
      if(trust<.997&&uCarStrength>.001&&uIndoor<.5){
        float nearProbe=1.-smoothstep(8.,23.,distance(p,uCarAt));
        if(nearProbe>.01)c=mix(c,min(textureLod(uCarCity,R,clamp(1.45+rg*42.,1.5,4.7)).rgb,vec3(6.)),nearProbe*uCarStrength*.63);
      }
      c=mix(c,k,trust);
    }
  }else if(!own){
    if(hid)c*=mix(.9,.56,uNight);
    float k=uCarStrength*(1.-smoothstep(8.,23.,distance(p,uCarAt)));
    if(k>.01&&uIndoor<.5)c=mix(c,districtTrace(p+vec3(0,.045,0),R,.09+rg*4.),k*.72);
  }
  if(own) m=rs.y; o=vec4(c*m,m); }
)GLSL";
// Averages the reflections of neighbours, half size, since every pixel followed another ray. rgb: what is mirrored, times a: how much of it this place takes.
static const char *FS_MELLOW = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uSsr,uZ,uNrm; uniform float uFrame;
void main(){
  ivec2 px=ivec2(gl_FragCoord.xy);
  vec4 middle=texelFetch(uSsr,px,0);
  float m=middle.a;
  if(m<.004){o=vec4(0.);return;}
  vec2 e=1./vec2(textureSize(uZ,0));
  vec2 rs=uFrame<0.?vec2(1.,0.):glossOf(texelFetch(uNrm,px*2,0));
  float z=texelFetch(uZ,px,0).r;
  bool own=rs.y>.004&&rs.x<=.62&&abs(m-rs.y)<.004;
  int N=own&&rs.x<.14?1:2;
  float an=ign(gl_FragCoord.xy,max(uFrame,0.))*1.5708;
  mat2 T=own?mat2(cos(an),sin(an),-sin(an),cos(an))*(.4+rs.x*3.):mat2(.79,0.,0.,1.11);
  vec4 s=middle*(own?.14:.43);
  for(int y=0;y<=N;y++)for(int x=0;x<=N;x++){
    vec2 g=(vec2(x,y)-float(N)*.5)*(N>1?(own?1.25:1.):1.),u=q+T*g*e;
    if(N==2&&x==1&&y==1)continue;
    vec4 t=texture(uSsr,u);
    float dz=abs(texture(uZ,u).r-z);
    float bilateral=1./(1.+dz*(own?6.:3.2)+abs(t.a-m)*3.);
    float k=step(.004,t.a)*bilateral/((1.+.45*dot(g,g))*(1.+abs(lum(t.rgb))*uExp*.31));
    s+=t*k;
  }
  o=vec4(s.rgb*(m/max(s.a,1e-5)),m);
}
)GLSL";
// Puts the picture together: occlusion, contact shadows, what the ground mirrors, the light in the air. uOn: reflections, light in the air, and whether to squeeze
// what is bright, as the smoothing over time wants it.
static const char *FS_COMP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uSsr,uAir,uAO,uNrm; uniform float uFrame; uniform vec3 uOn;
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); vec4 s=texelFetch(uTex,px,0); vec3 c=s.rgb,a=texture(uAO,q).rgb; c*=mix(1.,a.r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp))*a.b;        // occlusion mostly dims ambient light
  if(uOn.x>0.){ vec4 r=texture(uSsr,q); if(r.a>0.){ if(s.a>=.004) c+=r.rgb*min(1.85,s.a/max(.043,r.a))*.78; else if(uFrame>=0.){ vec2 rs=glossOf(texelFetch(uNrm,px,0)); if(rs.y>.004&&rs.x<=.62) c=max(c+r.rgb*min(1.4,rs.y/max(.012,r.a)),c*.25); } } }
  if(uOn.y>0.) c+=texture(uAir,q).rgb;
  c=clamp(mix(c,vec3(0.),isnan(c)),0.,60.); if(uOn.z>0.) c/=1.+lum(c)*uExp; o=vec4(c,1.); }
)GLSL";
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view. uDust: how much floating dust breaks it up. uShaft: sunlight that
// comes between the houses, followed through the shadow maps.
#include "render/Air.inc"
// The probe (Renderer::Probe). uFace: which side of the cube. uMode -2: paints the sky and the street of the city; -1: what falls on a matt surface; 0..1: what a surface this rough mirrors.
static const char *FS_PROBE = R"GLSL(
in vec2 q; out vec4 o; uniform samplerCube uSrc; uniform int uFace; uniform float uMode,uSide,uBlend;
vec3 dirOf(vec2 p){ return normalize(uFace==0?vec3(1.,-p.y,-p.x):uFace==1?vec3(-1.,-p.y,p.x):uFace==2?vec3(p.x,1.,p.y):uFace==3?vec3(p.x,-1.,-p.y):uFace==4?vec3(p.x,-p.y,1.):vec3(-p.x,-p.y,-1.)); }
float dens(vec2 p){ vec2 w=vec2(textureLod(uNoise,p*.7+.31,2.).g,textureLod(uNoise,p*.7+.77,2.).g)-.5; return textureLod(uNoise,p+w*.05,2.).r*.72+textureLod(uNoise,p*3.1+w*.12+.4,2.).r*.28; }
void main(){ vec3 d=dirOf(q*2.-1.);
  if(uMode<-1.5){ vec3 c=cityAt(d,.03,0.);
    if(d.y>.14){ vec2 p=d.xz/(d.y+.11),e=normalize(uSky.xz+1e-5),u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32,cl=smoothstep(.515,.625,n)*smoothstep(.14,.36,d.y),lit=clamp(.5+(n-n2)*5.5,0.,1.)*(1.-.55*uCloud); c=mix(c,mix(uPal[13].rgb,uPal[12].rgb,lit),cl*.8); }
    o=vec4(c,1.); return; }
  vec3 up=abs(d.y)<.99?vec3(0.,1.,0.):vec3(1.,0.,0.),X=normalize(cross(up,d)),Y=cross(d,X),s=vec3(0.); float w=0.,a=max(uMode*uMode,.003),a2=a*a; if(uMode==0.){ o=vec4(textureLod(uSrc,d,0.).rgb,uBlend); return; }
  const int K=40; float rot=h21(gl_FragCoord.xy)*.5;
  for(int i=0;i<K;i++){ float u=(float(i)+.5)/float(K),f=(float(i)*.618034+rot)*6.28318; vec3 l; float pdf,k;
    if(uMode<0.){ float r=sqrt(u),z=sqrt(1.-u); l=X*(r*cos(f))+Y*(r*sin(f))+d*z; pdf=z/PI; k=1.; }
    else { float z=sqrt((1.-u)/(1.+(a2-1.)*u)),r=sqrt(max(1.-z*z,0.)); vec3 h=X*(r*cos(f))+Y*(r*sin(f))+d*z; l=2.*z*h-d; k=dot(d,l); if(k<=0.) continue; float dd=z*z*(a2-1.)+1.; pdf=a2/(PI*dd*dd)*.25; }
    float lod=max(.5*log2(6.*uSide*uSide/(4.*PI*float(K)*max(pdf,1e-3)))+.8,0.); s+=min(textureLod(uSrc,l,lod).rgb,vec3(12.))*k; w+=k; }
  o=vec4(s/max(w,1e-3),uBlend); }
)GLSL";
static const char *FS_COPY = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ o=vec4(texture(uTex,q).rgb,0.); }
)GLSL";
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once. It looks at the picture before that is smoothed over time, uSqz 1: with what is bright squeezed.
static const char *FS_METER = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform float uRate,uSqz; uniform vec2 uLim; void main(){ float s=0.,w=0.; for(int y=0;y<11;y++){ vec4 t[17]; for(int x=0;x<17;x++){ vec2 u=(vec2(x,y)+.5)/vec2(17.,11.); t[x]=vec4(textureLod(uTex,u,0.).rgb,texture(uZ,u).r); }      // a row of reads at once
    for(int x=0;x<17;x++){ vec2 c=(vec2(x,y)+.5)/vec2(17.,11.)-vec2(.5,.42); float k=exp(-dot(c,c)*5.)*(t[x].a>3000.?.25:1.); float l=lum(t[x].rgb)*uExp; l/=max(1.-l*uSqz,.015); // Do not let a passing sign or single-frame muzzle flash pull down the whole street.
      k*=1.-.43*smoothstep(.55,2.1,l);
      s+=k*log2(clamp(l,.006,1.8)); w+=k; } }
  float want=exp2(clamp((log2(mix(.175,.066,uNight))-s/max(w,.001))*mix(.39,.265,uNight),uLim.x,uLim.y)); if(!(want>.05&&want<20.)) want=1.; float m=s/w; if(!(abs(m)<50.)) m=0.; o=vec4(want,m,0.,clamp(uRate,0.,1.)); }
)GLSL";
// Occlusion of the light from all around, half size: along a line through each pixel it finds how far the horizon rises on both sides and takes the share of
// the sky between them (ground truth ambient occlusion). b: a short shadow ray through the picture towards the sun, or towards whichever lamp lights the place
// most, for the contact that shadow maps are too coarse for. Other angles every picture; the smoothing over time adds them up.
static const char *FS_AO = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ,uNrm; uniform mat4 uP,uVP; uniform vec3 uRight,uUp,uFwd; uniform float uFrame,uTouch; uniform sampler2DArrayShadow uShadow;
vec3 pos(vec2 u){ ivec2 i=clamp(ivec2(u*uRes),ivec2(0),ivec2(uRes)-1); vec2 t=(vec2(i)+.25)/uRes*2.-1.; return (uFwd+uRight*t.x+uUp*t.y)*texelFetch(uZ,i,0).r; }      // from the eye, rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); float z=texelFetch(uZ,px,0).r; if(z>140.){ o=vec4(1.); return; } vec3 p=pos(q),V=normalize(-p),n; vec2 e=1./uRes;
  vec4 g=uFrame<0.?vec4(0.):texelFetch(uNrm,px*2,0); if(g.x+g.y>0.) n=octD(g.xy); else { vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); n=normalize(cross(dot(a,a)<dot(b,b)?a:b,dot(c,c)<dot(d,d)?c:d)); }
  if(dot(n,V)<.02) n=normalize(n+V*(.03-dot(n,V)));
  const float R=1.62; float N1=ign(gl_FragCoord.xy,max(uFrame,0.)),N2=fract(N1*7.13+h21(gl_FragCoord.xy)),sr=min(R*uP[1][1]*.5/max(z,.3),.22),ph=N1*PI; vec2 om=vec2(cos(ph),sin(ph));
  vec3 D=normalize(uRight)*om.x+normalize(uUp)*om.y,oD=D-V*dot(D,V),ax=normalize(cross(oD,V)),pn=n-ax*dot(n,ax); float ln=length(pn)+1e-5,cn=clamp(dot(pn,V)/ln,-1.,1.),sd=sign(dot(oD,pn)),an=sd*acos(cn),sn=sd*sqrt(1.-cn*cn); vec2 hz=vec2(-sn,sn),st=vec2(om.x*uRes.y/uRes.x,om.y);
  for(int k=0;k<7;k++){ float t=(float(k)+.15+.85*N2)/7.; t=t*t*sr+1.2*e.y; vec3 A=pos(q+st*t)-p,B=pos(q-st*t)-p; float la=length(A)+1e-4,lb=length(B)+1e-4; hz=max(hz,mix(vec2(-sn,sn),vec2(dot(A,V)/la,dot(B,V)/lb),clamp(2.-2.*vec2(la,lb)/R,0.,1.))); }
  float h1=min(acos(clamp(hz.x,-1.,1.))-an,1.5708)+an,h2=max(-acos(clamp(hz.y,-1.,1.))-an,-1.5708)+an,vis=ln*(2.*(cn+(h1+h2)*sn)-cos(2.*h1-an)-cos(2.*h2-an))*.25;
  float touch=1.;      // one line alone may see more than all there is: only the average of many is cut off at that, in FS_BLUR
  if(uTouch>0.&&z<45.*uTouch){ vec3 w=uCam+p,L=vec3(0.),sum=L; float all=lum(mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)),top=0.;
    float nl=dot(n,uSun); if(uSunCol.g>.01&&nl>0.&&(uNight<.5||uGridP.w<.5)){ float v=1.; for(int c=0;c<3;c++){ vec3 t=(uSh[c]*vec4(w+n*.06*float(1+c*2),1.)).xyz*.5+.5; vec2 f=abs(t.xy-.5); if(max(f.x,f.y)<.48&&t.z<1.){ v=texture(uShadow,vec4(t.xy,float(c),t.z-.0006)); break; } } top=lum(uSunCol)*nl*v; all+=top; L=uSun; }
    else if(uGridP.w>.5){ ivec2 c=ivec2(floor((w.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)>=0&&max(c.x,c.y)<96) { uvec4 four=texelFetch(uLIdx,ivec2(c.x*6,c.y),0); for(int k=1;k<9;k++){ if((k&3)==0) four=texelFetch(uLIdx,ivec2(c.x*6+(k>>2),c.y),0); uint i=four[k&3]; if(i==0u) break; i&=1023u; vec4 A=lampRow(0,int(i)-1); vec3 l=A.xyz-w; float d2=dot(l,l),t=1.-d2*A.w,nl=dot(n,l); if(t<=0.||nl<=0.) continue; vec4 B=lampRow(1,int(i)-1); float r=inversesqrt(d2+1e-4),v=t*t/(1.+d2*A.w*9.5)*nl*r*lum(B.rgb); l*=r; if(B.w>0.) v*=smoothstep(0.,.45,(-dot(l,lampRow(2,int(i)-1).xyz)-B.w)/(1.-B.w)); all+=v; sum+=l*v; if(v>top){ top=v; L=l; } } } }
    float share=top/max(all,1e-5); if(uIndoor>.5){ float many=length(sum)/max(all,1e-5)*.80*smoothstep(.45,.85,n.y); if(share<many){ share=many; L=normalize(sum+n*1e-4); } }      // many tubes of one strength: towards the middle of them, for what lies flat
    if(share>.08){ float len=.144+min(z*.04,.68),j=N2; vec4 h0=uVP*vec4(w+n*(.004+z*.0016)+L*.004,1.),hd=uVP*vec4(L*len,0.); for(int i=0;i<13;i++){ float t=(float(i)+j)/13.; vec4 h=h0+hd*(t*t); vec2 u=h.xy/h.w*.5+.5; if(h.w<.1||min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float dz=h.w-textureLod(uZ,u,0.).r; if(dz>.004+z*.0025&&dz<.10+len*.6){ touch=1.-min(share*.88,.71)*(1.-t*t)*(1.-smoothstep(28.,45.,z/uTouch)); break; } } } }
  o=vec4(vis,z/120.,touch,1.); }
)GLSL";
static const char *FS_BLUR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform vec3 uSunS;
float rays(vec2 u){ vec2 d=uSunS.xy-u; float g=0.,jt=h21(gl_FragCoord.xy); for(int i=0;i<16;i++){ vec2 v=u+d*(float(i)+jt)/16.*.85; if(v.x<0.||v.y<0.||v.x>=1.||v.y>=1.) break; g+=step(3000.,texture(uZ,v).r)*(1.-float(i)/21.); } vec2 a=d*vec2(uRes.x/uRes.y,1.); return g/16.*exp(-dot(a,a)*2.2); }      // open sky between this pixel and the sun
void main(){ vec2 e=1./uRes,s=vec2(0.); float z=texture(uTex,q).g,w=1e-4; for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){ vec3 t=texture(uTex,q+vec2(x,y)*1.5*e).rgb; float k=(.02+max(0.,1.-abs(t.g-z)/(.004+z*.06)))*(x==0?.67:1.)*(y==0?.67:1.); s+=t.rb*k; w+=k; } o=vec4(mix(pow(clamp(s.x/w+.02,0.,1.),1.70),1.,smoothstep(.58,1.17,z)),uSunS.z>0.?rays(q):0.,s.y/w,1.); }
)GLSL";
// Where each pixel was a picture ago, in units of the screen. What did not say so itself stands still, and only the camera moved.
static const char *VEL_GLSL = R"GLSL(
uniform sampler2D uVel,uDepth; uniform mat4 uRe; uniform vec3 uJit; uniform vec2 uLin;
vec2 velOf(vec2 v,ivec2 p,float d){ if(v.x>8.){ vec2 u=(vec2(p)+.5)/vec2(textureSize(uVel,0))-uJit.xy; vec4 h=uRe*vec4(u*2.-1.,d*2.-1.,1.); v=h.w>0.?u-(h.xy/h.w*.5+.5):vec2(0.); } return v; }
vec2 velAt(ivec2 p,float d){ return velOf(texelFetch(uVel,p,0).rg,p,d); }
float zOf(float d){ return uLin.y/(d*2.-1.+uLin.x); }
uniform sampler2D uReach; uniform float uHand,uShut; uniform vec2 uOut;
// Motion blur at q of the smoothed picture t, whose alpha is the distance: a gather along the longest way that anything around here came. c, z: what t holds at q. j: a number for this pixel.
// Gives back how long the way is, in pixels; 0: nothing moves, c stays.
float smeared(sampler2D t,vec2 q,float z0,float j,inout vec3 c){ vec2 S=vec2(textureSize(uVel,0)); ivec2 ts=textureSize(uReach,0),sz=ivec2(S)-1,to=textureSize(t,0); vec2 v=texelFetch(uReach,clamp(ivec2(q*S/20.+(vec2(j,fract(j*7.7))-.5)*.6),ivec2(0),ts-1),0).rg*uShut; float L=length(v*uOut); if(L<1.2||z0<uHand) return 0.; if(L>.05*uOut.y){ v*=.05*uOut.y/L; L=.05*uOut.y; }
  float l0=max(length(velAt(clamp(ivec2((q+uJit.xy)*S),ivec2(0),sz),(uLin.y/z0-uLin.x)*.5+.5)*uShut*uOut),.5)*.5,w=1./max(l0,1.); c*=w;
  for(int i=0;i<8;i++){ float k=(float(i)+j)/8.-.5; vec2 u=q+v*k; if(min(u.x,u.y)<0.||max(u.x,u.y)>=1.) continue; float z=abs(texelFetch(t,ivec2(u*vec2(to)),0).a); if(z<uHand) continue; vec3 s=textureLod(t,u,0.).rgb; float l=max(length(velAt(clamp(ivec2((u+uJit.xy)*S),ivec2(0),sz),(uLin.y/z-uLin.x)*.5+.5)*uShut*uOut),.5)*.5,r=abs(k)*L,sp=.04*min(z0,z)+.05,f=clamp(1.-(z-z0)/sp,0.,1.),bk=clamp(1.-(z0-z)/sp,0.,1.);
    k=f*clamp(1.-r/l+.3,0.,1.)/max(l,1.)+bk*clamp(1.-r/l0+.3,0.,1.)/max(l0,1.)+step(r,l)*step(r,l0)/max(min(l,l0),1.); c+=min(s,vec3(24.))*k; w+=k; }
  c/=w; return L; }
)GLSL";
// Smoothing over time, at the size of the window whatever the size of the scene. Every picture is shifted by a part of a pixel; this gathers them, follows what
// moves, and drops from the past whatever the neighbourhood of a pixel cannot explain. uTex comes squeezed (FS_COMP), so that one glint does not outweigh its neighbours.
static const char *FS_TAA = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uHist,uNrm; uniform float uFresh,uClearLens;
vec3 yc(vec3 c){ float t=(c.r+c.b)*.25,g=c.g*.5; return vec3(t+g,(c.r-c.b)*.5,g-t); }
vec3 cy(vec3 y){ float t=y.x-y.z; vec3 c=max(vec3(t+y.y,y.x+y.z,t-y.y),0.); return c/max(1.-lum(c)*uExp,.015); }
vec4 past(vec2 u){ vec2 p=u*uOut,c=floor(p-.5)+.5,f=p-c,w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w12=w1+w2; vec2 a=(c-1.)/uOut,b=(c+w2/w12)/uOut,d=(c+2.)/uOut;
  vec4 s=textureLod(uHist,b,0.); float z=s.a; s=vec4(s.rgb,1.)*(w12.x*w12.y); s+=vec4(textureLod(uHist,vec2(a.x,b.y),0.).rgb,1.)*(w0.x*w12.y)+vec4(textureLod(uHist,vec2(d.x,b.y),0.).rgb,1.)*(w3.x*w12.y)+vec4(textureLod(uHist,vec2(b.x,a.y),0.).rgb,1.)*(w12.x*w0.y)+vec4(textureLod(uHist,vec2(b.x,d.y),0.).rgb,1.)*(w12.x*w3.y); return vec4(max(s.rgb/s.a,0.),z); }
void main(){ ivec2 sz=textureSize(uTex,0),top=sz-1; vec2 s=(q+uJit.xy)*vec2(sz),e=1./vec2(sz); ivec2 b=ivec2(floor(s)),dp; vec3 m1=vec3(0.),m2=m1,acc=m1,lo=vec3(1e9),hi=-lo; float wa=0.,wm=0.,up=max(1.,uOut.y*e.y),re=0.;
  vec2 f=(fract(s)-.5)*up; vec3 wx=vec3(-up,0.,up)-f.x,wy=vec3(-up,0.,up)-f.y; wx=exp(-2.29*wx*wx); wy=exp(-2.29*wy*wy);
  for(int y=0;y<3;y++)for(int x=0;x<3;x++){ vec3 c=yc(texelFetch(uTex,clamp(b+ivec2(x,y)-1,ivec2(0),top),0).rgb); float w=wx[x]*wy[y]; acc+=c*w; wa+=w; wm=max(wm,w); m1+=c; m2+=c*c; lo=min(lo,c); hi=max(hi,c); }
  vec4 A=textureGather(uDepth,vec2(b)*e),B=textureGather(uDepth,vec2(b+ivec2(1,0))*e),C=textureGather(uDepth,vec2(b+ivec2(0,1))*e),D=textureGather(uDepth,vec2(b+1)*e);      // the nearest of the nine says how this place moves
  vec3 n=vec3(-1.,-1.,A.w); if(A.z<n.z) n=vec3(0.,-1.,A.z); if(B.z<n.z) n=vec3(1.,-1.,B.z); if(A.x<n.z) n=vec3(-1.,0.,A.x); if(A.y<n.z) n=vec3(0.,0.,A.y); if(B.y<n.z) n=vec3(1.,0.,B.y); if(C.x<n.z) n=vec3(-1.,1.,C.x); if(C.y<n.z) n=vec3(0.,1.,C.y); if(D.y<n.z) n=vec3(1.,1.,D.y);
  float dn=n.z,z=zOf(dn); dp=clamp(b+ivec2(n.xy),ivec2(0),top); vec3 cur=acc/max(wa,1e-5); if(uFresh>.5){ o=vec4(cy(cur),z); return; }
  re=texelFetch(uNrm,clamp(b,ivec2(0),top),0).a; vec2 uv=(vec2(dp)+.5)*e-uJit.xy,v=texelFetch(uVel,dp,0).rg; vec4 cm=uRe*vec4(uv*2.-1.,dn*2.-1.,1.); vec2 cv=cm.w>1.e-5 ? uv-(cm.xy/cm.w*.5+.5) : vec2(0.); if(v.x>8.) v=cv; vec2 h=q-v; float mv=length(v*uOut),a,ob=smoothstep(.2,1.5,length((v-cv)*uOut));      // ob: it moves by itself, bends and turns, and the past is worth less
  if(min(h.x,h.y)<0.||max(h.x,h.y)>1.){ o=vec4(cy(cur),z); return; }
  vec4 H=mv<.004?texelFetch(uHist,ivec2(gl_FragCoord.xy),0):past(h); float left=step(H.a,-1e-3)*(1.-smoothstep(.05,.4,ob)),zs=ob>.5?-z:z; H.a=abs(H.a); vec3 old=yc(H.rgb/(1.+lum(H.rgb)*uExp)); m1/=9.; vec3 sg=sqrt(max(m2/9.-m1*m1,0.)); float still=(1.-smoothstep(.05,.6,mv))*(1.-ob),lost=smoothstep(.10,.22,(z-H.a)/z-.04)*step(1e-3,H.a); // Catch newly arriving silhouettes too, without discarding still subpixel lines.
  float arrival=smoothstep(.085,.35,(H.a-z)/max(.01,H.a))*max(ob,smoothstep(.55,3.5,mv));
  lost=max(lost,max(arrival,left));      // the depth is kept with a minus for what moved by itself: where such a thing has just left the ground behind it, nothing of it may stay, however close it was
  float gm=mix(mix(mix(1.5,1.,smoothstep(1.,16.,mv)),.75,ob),.6,lost); vec3 bl=max(m1-sg*gm,lo),bh=min(m1+sg*gm,hi),mid=(bl+bh)*.5,ex=(bh-bl)*.5+1e-4,of=old-mid,un=abs(of/ex); float far_=max(un.x,max(un.y,un.z)); vec3 cl=far_>1.?mid+of/far_:old; old=mix(cl,old,still*(1.-lost)*.55*(1.-re));      // a wire that this picture missed is still there in the last one
  float df=abs(cur.x-old.x)/max(max(cur.x,old.x),.12),k=1.-df; a=mix(.13,.045,k*k); a=mix(a,max(a,.10),smoothstep(2.,24.,mv)); a*=mix(1.,wm,min((up-1.)*4.,1.)); a=max(a,max(ob*.27,max(lost*.62,max(re*.76,left*.9)))); // Tighter history for translucent edges in motion, no additional reads.
  a=max(a,smoothstep(.20,.68,df)*max(re,ob)*.46);
  // Prefer fresh samples on the tool and moving faces. Static details
  // still accumulate subpixel coverage normally.
  a=max(a,uClearLens*.30*smoothstep(.35,2.4,mv));
  cur=mix(cur,m1,left*.32);
  o=vec4(cy(mix(old,cur,a)),zs); if(any(isnan(o))) o=vec4(cy(cur),z); }
)GLSL";
// Motion blur: the longest way anything went within each tile, then in the tiles around it. The gather along it is smeared() above; FS_BLURM is for pictures out of focus or on tape, else FS_POST does it.
static const char *FS_TILE = R"GLSL(
out vec4 o; void main(){ ivec2 sz=textureSize(uVel,0),t=ivec2(gl_FragCoord.xy)*20; vec2 m=vec2(0.),v[16]; float l=0.,d[16]; for(int i=0;i<16;i++){ ivec2 p=min(t+ivec2(i&3,i>>2)*5+2,sz-1); d[i]=texelFetch(uDepth,p,0).r; v[i]=texelFetch(uVel,p,0).rg; }      // all reads first, so that none waits for another
  for(int i=0;i<16;i++){ vec2 w=velOf(v[i],min(t+ivec2(i&3,i>>2)*5+2,sz-1),d[i]); float k=zOf(d[i])<uHand?0.:dot(w,w); if(k>l){ l=k; m=w; } } o=vec4(m,0.,1.); }
)GLSL";
static const char *FS_REACH = R"GLSL(
out vec4 o; uniform sampler2D uTex; void main(){ ivec2 c=ivec2(gl_FragCoord.xy),sz=textureSize(uTex,0); vec2 m=vec2(0.); float l=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec2 v=texelFetch(uTex,clamp(c+ivec2(x,y),ivec2(0),sz-1),0).rg; float k=dot(v,v); if(k>l){ l=k; m=v; } } o=vec4(m,0.,1.); }
)GLSL";
static const char *FS_BLURM = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFrame; void main(){ vec4 s=textureLod(uTex,q,0.); vec3 c=s.rgb; smeared(uTex,q,abs(s.a),ign(gl_FragCoord.xy,uFrame),c); o=vec4(c,1.); }
)GLSL";
// Scene-linear highlights. The soft knee is evaluated on individual first-rung
// samples so narrow signs can still glow. Leave a small veil for dim practicals.
#include "render/Finish.inc"
static const char *VS_UI = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; uniform vec2 uScr; out vec2 vU; out vec4 vC; void main(){ vU=aUV; vC=aC; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_UI = R"GLSL(
in vec2 vU; in vec4 vC; out vec4 o; uniform sampler2D uFont; void main(){ float a=vU.x<0.?1.:texture(uFont,vU).r; o=vec4(vC.rgb,vC.a*a); }
)GLSL";

// A program and its uniforms. Their names are literals and keep their address, so after the first time the address alone finds them. What was sent last is remembered, and the same
// value is not sent again: nobody may set these uniforms any other way.
