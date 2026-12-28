namespace IFone {
// ============================================================================
//  The one shader. aK.x says what a triangle shows (whole part) and carries a
//  small extra number (fraction). Lengths are in screen units; uPx is the size
//  of a real pixel. aP.z from 1 up means perspective.
// ============================================================================
const Str VS = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec2 aU; layout(location=2) in vec4 aK; layout(location=3) in vec4 aC; layout(location=4) in vec4 aD;
uniform vec2 uScr; out vec2 vU; flat out vec4 vK; out vec4 vC; flat out vec4 vD;
void main(){
  vU=aU; vK=aK; vC=aC; vD=aD; float z=aP.z,w=1.;
  if(z>=1.){ z-=1.; w=1./max(1e-5,1.-z); }
  gl_Position=vec4((aP.x/uScr.x*2.-1.)*w,(1.-aP.y/uScr.y*2.)*w,(z*2.-1.)*w,w);
}
)GLSL";
const Str FS = R"GLSL(
in vec2 vU; flat in vec4 vK; in vec4 vC; flat in vec4 vD; layout(location=0) out vec4 o;
uniform sampler2D uTex; uniform float uPx; uniform float uT;
float cov(float d){ return clamp(d/uPx+.5,0.,1.); }
float box(vec2 p,vec2 h,float r){ vec2 q=abs(p)-h+r; return r-length(max(q,0.))-min(max(q.x,q.y),0.); }
// smoothstep is undefined unless its first edge is the smaller one: this is the falling kind, 1 below lo and 0 above hi, also when lo==hi
float fall(float hi,float lo,float x){ float t=clamp((hi-x)/max(hi-lo,1e-6),0.,1.); return t*t*(3.-2.*t); }
float sq(float x){ return x*x; }                          // pow is undefined below 0
// chance, from a pair of whole numbers. In integers, because it decides which windows are lit and every driver has to agree on that
float h1(vec2 p){ ivec2 q=ivec2(floor(p+.5)); uint n=uint(q.x)*0x9E3779B1u+uint(q.y)*0x85EBCA77u; n^=n>>15; n*=0x2C1B3C6Du; n^=n>>12; n*=0x297A2D39u; n^=n>>15; return float(n>>8)/16777216.; }
float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h1(i),h1(i+vec2(1,0)),f.x),mix(h1(i+vec2(0,1)),h1(i+vec2(1,1)),f.x),f.y); }
float fbm(vec2 p){ float a=.5,s=0.; for(int i=0;i<4;i++){ s+=a*vn(p); p=mat2(1.6,1.2,-1.2,1.6)*p; a*=.5; } return s; }
vec2 rot(vec2 p,float a){ float c=cos(a),s=sin(a); return vec2(p.x*c-p.y*s,p.x*s+p.y*c); }
// ---- wallpapers: p in screen units, t seconds, e how loud the music is, A and B the two colours of the palette ----
vec3 silk(vec2 p,float t,float e,vec3 A,vec3 B){           // one endless ribbon folding over itself
  vec2 q=(p-vec2(360,420))/420.; q=rot(q,-.5); vec3 c=mix(vec3(.022,.02,.045),B*.16,fall(1.3,-.6,length(q-vec2(-.5,-.6))));
  for(int i=0;i<7;i++){
    float f=float(i),x=q.x*(1.1+.09*f)+f*.21,y=q.y-.34*sin(x*1.5+t*.21+f*.33)-.13*sin(x*3.1-t*.17+f*.8)*(1.+e*.8)-(f-3.)*.105;
    float tw=sin(x*1.2+t*.16+f*.42),w=.055+.15*abs(tw),d=y/w,m=fall(1.,1.-uPx/(420.*w)*1.6,abs(d));
    float n=sqrt(max(0.,1.-d*d*.92)),l=.16+.84*pow(clamp(n*.62+d*.42*sign(tw)+.1,0.,1.),1.6),s=pow(clamp(1.-abs(d-.42*sign(tw))*1.7,0.,1.),7.);
    vec3 k=mix(B,A,smoothstep(-1.1,1.1,sin(f*.62+x*.9+t*.1)))*l*(tw>0.?1.:.62)+vec3(1.,.95,.85)*s*(.34+.5*e);
    c=mix(c*(1.-.5*fall(1.7,.9,abs(d+.22))),k,m*.97);
  }
  return c;
}
vec3 rush(vec2 p,float t,float e,vec3 A,vec3 B){           // tail lights and head lights, shutter left open
  vec2 q=vec2((p.x-430.)/420.,(p.y-300.)/420.); vec3 c=mix(vec3(.05,.035,.09),vec3(.012,.012,.026),smoothstep(-.7,.5,q.y))+B*.22*exp(-5.*abs(q.y))*exp(-1.1*q.x*q.x);
  if(q.y<0.){ float x=q.x*7.+20.,b=floor(x),h=.10+.42*h1(vec2(b,3.))*exp(-.05*(b-20.)*(b-20.)); if(-q.y<h){ vec2 g=vec2(fract(x)*5.,-q.y*44.),i=floor(g); c=vec3(.018,.018,.032)+.0*c; c+=step(.62,h1(i+b*7.))*step(.2,fract(g.x))*step(.35,fract(g.y))*mix(A,vec3(1.,.86,.6),.5)*(.18+.3*h1(i+b)); } }
  else { float z=1./(q.y+.035),x=(q.x+.018*z*sin(z*.16+t*.05))*z; c+=mix(A,B,.6)*.10*exp(-q.y*5.)+vec3(.03,.028,.04)*smoothstep(.02,.5,q.y);
    for(int i=0;i<12;i++){ float f=float(i),s=f<6.?-1.:1.,l=s*(.42+.36*floor(mod(f,6.)/2.))+.07*(mod(f,2.)*2.-1.)+.02*sin(z*.3+f);
      float v=t*(1.6+.5*h1(vec2(f,1.)))*s,u=z*.12*(1.+.0*f)+v*.5,on=smoothstep(.25,.6,vn(vec2(u*1.7,f*9.))),d=abs(x-l),w=.012+.010*z*uPx*.12;
      c+=(s<0.?mix(vec3(1.,.09,.05),A,.25):vec3(1.,.93,.78))*on*(.13*w/(d*d*14.+w)+.62*w*w/(d*d+w*w))*(1.+e)*fall(26.,2.,z); } }
  return c;
}
vec3 relief(vec2 p,float t,float e,vec3 A,vec3 B){         // a surveyor's map of somewhere that will not hold still
  vec2 q=p/300.; float h=fbm(q*.9+vec2(t*.021,-t*.013)+.35*fbm(q*1.3-t*.017))*1.35+e*.05,g=max(fwidth(h),1e-5),l=h*22.,k=abs(fract(l-.5)-.5)/(g*22.),m=abs(fract(l*.2-.5)-.5)/(g*4.4);
  vec2 n=vec2(dFdx(h),-dFdy(h))/(uPx*.012); vec3 c=mix(B*.12+vec3(.012,.018,.026),B*.55,smoothstep(.35,1.,h)); c*=.75+.5*clamp(.5+dot(n,vec2(-.6,.6))*2.2,0.,1.);
  c=mix(c,mix(B,A,h)*.85,clamp(1.1-k,0.,1.)*.42); c=mix(c,A,clamp(1.5-m,0.,1.)*.85);
  vec2 r=abs(fract(p/90.)-.5)*90.; return c+A*.05*step(44.4,max(r.x,r.y));
}
vec3 glass(vec2 p,float t,float e,vec3 A,vec3 B){          // the city through a wet window
  vec2 q=p/110.; vec2 off=vec2(0); float wet=0.,glint=0.;
  for(int i=0;i<3;i++){ float s=1.+float(i)*.8; vec2 g=q*s*vec2(1.,.62)+vec2(float(i)*3.7,0.); float col=h1(vec2(floor(g.x),float(i)));
    g.y-=t*(.05+.09*col)*(i==2?0.:1.); vec2 d=floor(g),f=fract(g)-.5; float r=h1(d+float(i)*17.); vec2 a=vec2((r-.5)*.55+.06*sin(g.y*5.+r*9.),(fract(r*7.)-.5)*.5); float z=(.07+.13*fract(r*31.))*step(.35,fract(r*91.));
    vec2 k=(f-a)*vec2(1.,1.55); float m=fall(z,z*.6,length(k)); off+=m*k/max(z,.01)*.85; wet=max(wet,m); glint=max(glint,m*fall(.5,.1,length(k/max(z,.01)-vec2(-.34,-.42)))); float tr=fall(.035,.0,abs(f.x-a.x))*step(f.y,a.y)*step(.35,fract(r*91.))*smoothstep(-.5,a.y,f.y)*(i==2?0.:1.); wet=max(wet,tr*.45); off.x+=tr*.2; }
  vec2 v=p+off*170.; vec3 c=mix(vec3(.020,.024,.055)+A*.03,B*.42+A*.07,clamp(v.y/900.,0.,1.)); float bl=wet>.3?.6:1.;
  for(int i=0;i<22;i++){ float f=float(i); vec2 a=vec2(h1(vec2(f,2.))*840.-60.+14.*sin(t*.1+f),190.+600.*pow(h1(vec2(f,5.)),.8)); float r=(26.+46.*h1(vec2(f,7.)))*bl,d=length(v-a); vec3 k=h1(vec2(f,9.))<.45?A:h1(vec2(f,9.))<.7?B:h1(vec2(f,9.))<.86?vec3(1.,.2,.12):vec3(1.,.9,.7);
    c+=k*(fall(r,r*.82,d)*.30+fall(r,r-3.,d)*smoothstep(r-9.,r-2.,d)*.16)*(.75+.35*sin(t*.35+f*2.))*(1.+e)*(wet>.3?1.8:1.); }
  return c+wet*vec3(.05,.055,.07)+glint*vec3(.62,.66,.74);
}
vec3 hide(vec2 p,float t,float e,vec3 A,vec3 B){           // the skin of a very large pineapple
  vec2 q=(p-vec2(360,420))/420.; float b=sqrt(max(0.,1.-q.x*q.x*.55)); vec2 u=vec2(asin(clamp(q.x*.74,-1.,1.))*1.35+t*.018,q.y+t*.012)*3.4; vec2 g=rot(u,.785398)*1.06,i=floor(g),f=fract(g)-.5;
  float w=.5+.5*sin(i.x*.7-i.y*.9+t*.8),d=max(abs(f.x),abs(f.y)),s=fall(.5,.40,d),h=(1.-d*2.)*(.8+.5*w*(1.+e)); vec2 n=-sign(f)*vec2(step(abs(f.y),abs(f.x)),step(abs(f.x),abs(f.y))); vec2 m=mix(n,-f*2.,.55);
  float l=clamp(.42+.62*dot(rot(m,-.785398),normalize(vec2(-.55,-.8)))*(-1.)+.18*w,0.,1.3); vec3 k=mix(mix(B*.35,A,.22+.78*l),vec3(1.,.93,.66),pow(max(0.,l-.72),1.4)*1.2);
  float eye=fall(.13,.10,length(f)),ring=fall(.025,.0,abs(length(f)-.15)); k=mix(k,B*.4,eye*.8); k+=vec3(1.,.9,.6)*ring*.16; k*=.35+.65*s; k=mix(B*.10,k,s*.92+.08);
  return k*(.25+.75*b*b)*(1.-.35*smoothstep(.4,1.2,abs(q.y)));
}
vec3 skyline(vec2 p,float t,float hr,vec3 A,vec3 B){       // follows the clock: hr is the hour of the day
  float day=smoothstep(5.5,8.,hr)*fall(20.,17.5,hr),dusk=exp(-sq((hr-6.7)/1.1))+exp(-sq((hr-18.8)/1.3)); float y=p.y/840.;
  vec3 c=mix(mix(vec3(.012,.016,.05),vec3(.05,.05,.13),y),mix(vec3(.16,.40,.72),vec3(.72,.84,.92),y),day); c=mix(c,mix(B*.55,A*1.05,smoothstep(.12,.72,y)),clamp(dusk,0.,1.)*.88);
  float a=(hr-6.)/12.*3.14159; vec2 s=vec2(360.-300.*cos(a),470.-330.*sin(a)); if(sin(a)<0.){ s=vec2(360.+300.*cos(a),470.+330.*sin(a)); } float d=length(p-s); bool moon=sin(a)<0.; c+=moon?vec3(.92,.94,1.)*fall(27.,25.5,d)*smoothstep(20.,23.,length(p-s-vec2(11,-8)))+vec3(.2,.24,.4)*exp(-d*.013)*.4:vec3(1.,.93,.75)*(fall(34.,32.,d)+.5*exp(-d*.012));
  c+=step(.9975,h1(floor(p/2.6)))*(1.-day)*(.4+.6*sin(t+p.x))*fall(.7,.2,y)*(1.-dusk); c=mix(c,mix(vec3(1),A,.3*dusk),smoothstep(.52,.95,fbm(p/vec2(230,64)+vec2(t*.02,3.)))*(.10+.45*day)*fall(.75,.3,y));
  for(int i=0;i<4;i++){ float f=float(i),x=(p.x+t*(1.5+f*2.2)+f*331.)/(46.+f*17.),b=floor(x),r=h1(vec2(b,f+2.)),h=(120.+230.*r*r+(4.-f)*62.)*(r>.93?1.35:1.),top=840.-h; float u=fract(x); if(r>.6&&(u<.16||u>.84)) top+=26.+40.*fract(r*9.); if(r>.86) top-=60.*max(0.,1.-abs(u-.5)*9.);
    if(p.y>top){ vec3 k=mix(mix(vec3(.05,.055,.12),vec3(.012,.013,.03),f/3.),mix(vec3(.60,.68,.76),vec3(.20,.24,.30),f/3.),day); k=mix(k,mix(B*.42,vec3(.05,.03,.07),f/3.),clamp(dusk,0.,1.)*.7); vec2 g=vec2(u*(6.+f),(p.y-top)/(9.+f*2.)),j=floor(g),z=fract(g); float on=step(.55+.35*day,h1(j+vec2(b*13.,f*7.)+floor(t*.05+h1(j)*3.))); k+=on*step(.25,z.x)*step(.3,z.y)*step(1.,g.y)*mix(vec3(1.,.80,.45),A,.35*h1(j.yx+b))*(.5-.38*day)*(.45+.18*f); c=k; } }
  return c;
}
void main(){
  int k=int(floor(vK.x)); float x=fract(vK.x); vec4 c=vC; float a=1.;
  if(k==0) a=clamp(vU.x,0.,1.);
  else if(k==1){ float d=vK.z-texture(uTex,vU).r*vK.y; a=vK.w>0.?smoothstep(-vK.w,vK.w*.5,d):cov(d); }
  else if(k==2) a=cov(box(vU,vK.yz,vK.w));
  else if(k==3){ float d=box(vU,vK.yz,vK.w); a=cov(d)*(1.-cov(d-x*64.)); }
  else if(k==4){ float s=max(x*256.,1e-4); a=smoothstep(-s,s,box(vU,vK.yz,vK.w)); }
  else if(k==5){ float r=length(vU),d=vK.z-abs(r-vK.y),s=x*8.; if(s<6.28){ float q=mod(atan(vU.y,vU.x)-vK.w,6.2831853); vec2 e0=vec2(cos(vK.w),sin(vK.w))*vK.y,e1=vec2(cos(vK.w+s),sin(vK.w+s))*vK.y; if(q>s) d=vK.z-min(length(vU-e0),length(vU-e1)); } a=cov(d); }
  else if(k==6){ a=cov(box((vU*2.-1.)*vK.yz,vK.yz,vK.w)); vec2 q=mix(vD.xy,vD.zw,vU); vec3 t=texture(uTex,vec2(q.x,1.-q.y)).rgb; int f=int(x*16.+.5); float l=dot(t,vec3(.3,.59,.11)); vec2 v=vU-.5;
    if(f==1) t=vec3(smoothstep(.04,.92,l))*vec3(1.02,1.,.97); else if(f==2){ t=mix(vec3(l),t,1.25); t=mix(t*vec3(.75,.85,1.15),t*vec3(1.22,1.03,.72),smoothstep(.1,.8,l)); t*=1.12-1.1*dot(v,v); } else if(f==3){ t=mix(vec3(l),t,.55)*vec3(1.05,1.12,.92)+vec3(.05,.035,.02); t*=1.-1.0*dot(v,v); } else if(f==4){ t=mix(vec3(.08,.02,.22),mix(vec3(.95,.18,.35),vec3(1.,.86,.36),smoothstep(.45,.95,l)),smoothstep(.05,.6,l)); }
    c.rgb*=t; }
  else if(k==7){ float r=clamp(1.-length(vU),0.,1.); a=pow(r,vK.y); }
  else if(k==8){ int w=int(vK.y+.5); float t=vK.z,e=vK.w; vec3 A=vC.rgb,B=vD.rgb,q=w==0?silk(vU,t,e,A,B):w==1?rush(vU,t,e,A,B):w==2?relief(vU,t,e,A,B):w==3?glass(vU,t,e,A,B):w==4?hide(vU,t,e,A,B):skyline(vU,t,e,A,B); c=vec4(q+(h1(gl_FragCoord.xy)-.5)/255.,vC.a); }
  else if(k==9){ vec2 g=vU/vK.yz,i=floor(g),f=fract(g),e=max(fwidth(g),1e-5); vec2 m=smoothstep(vec2(.18,.24)-e*.5,vec2(.18,.24)+e*.5,f)*(1.-smoothstep(vec2(.82,.80)-e*.5,vec2(.82,.80)+e*.5,f)); float s=m.x*m.y,q=fall(.75,.35,max(e.x,e.y)); s=mix(.34,s,q); float on=step(h1(i+floor(x*1024.)),vK.w); vec3 dark=mix(c.rgb*.42,vec3(.20,.27,.36),.55); c.rgb=mix(c.rgb,mix(dark,vD.rgb*(.75+.4*h1(i.yx)),on*vD.a),s*step(0.,g.y)); c.rgb*=1.-.10*step(f.y,.07)*q; }
  else if(k==10){ vec2 q=vU*.16; float w=vn(q*1.7+vec2(vK.y*.5,vK.y*.2))+vn(q*3.9-vec2(vK.y*.3,vK.y*.4))*.5; c.rgb*=.80+.28*w; c.rgb+=vD.rgb*smoothstep(1.12,1.32,w)*.55; }
  else if(k==11){ vec2 g=vU*vec2(2.,4.); int cx=int(g.x),cy=int(g.y),n=cy*2+cx; vec2 f=(fract(g)-.5); int b=int(vK.y+.5); float r=vK.z; a=float((b>>n)&1)*clamp((r-length(f*vec2(1.,1.)))*vK.w/uPx+.5,0.,1.); }
  else if(k==12){ c.rgb*=.90+.12*h1(floor(vU*3.))+.10*(vn(vU*.35)-.5); }
  o=vec4(c.rgb,c.a*a);
}
)GLSL";
// ============================================================================
//  Drawing: everything becomes triangles with a kind and four numbers. Colours
//  are 0xRRGGBB with alpha apart. A shift and a scale (tX, tY, tS) and an
//  opacity (gA) apply to whatever is drawn, so an app can grow out of its icon.
// ============================================================================
const num PI = 3.141592653589793, TAU = 6.283185307179586;
const int INK = 0x070b1f, PAPER = 0xeef9ff, PINE = 0x15eeff, LEAF = 0x42ff9c, SIGN = 0x126b83, STOP = 0xff235c, COP = 0x558cff, WHITE = 0xffffff, BLACK = 0x000000, MUTE = 0x9b97a8, ROSE = 0xff5f8f, SEA = 0x35c9c2;

static inline num clamp(num v, num a, num b) { return v < a ? a : v > b ? b : v; }
static inline num sat(num v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline num lerpM(num a, num b, num t) { return a + (b - a) * t; }
static inline num ease(num t) {
  t = sat(t);
  return t * t * (3 - 2 * t);
}
static inline num easeOut(num t) {
  t = 1 - sat(t);
  return 1 - t * t * t;
}
static inline num spring(num t) { return t <= 0 ? 0 : t >= 1 ? 1 : 1 - exp(-7 * t) * cos(9 * t) * (1 - t * .2); }
static inline num damp(num v, num to, num k, num dt) { return to + (v - to) * exp(-k * dt); }
static inline num wrapA(num a) {
  a = fmod(a, 6.283185307179586);
  return a > 3.141592653589793 ? a - 6.283185307179586 : a < -3.141592653589793 ? a + 6.283185307179586 : a;
}
static inline int mix(int a, int b, num t) {
  t = sat(t);
  const int r = int(((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t + .5), g = int(((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t + .5), l = int((a & 255) * (1 - t) + (b & 255) * t + .5);
  return (r << 16) | (g << 8) | l;
}
static inline int lit(int c, num k) {
  const int r = imin(255, int(((c >> 16) & 255) * k + .5)), g = imin(255, int(((c >> 8) & 255) * k + .5)), l = imin(255, int((c & 255) * k + .5));
  return (r << 16) | (g << 8) | l;
}
int hsv(num h, num s, num v) {
  h = (h - floor(h)) * 6;
  const int i = imin(5, int(h));
  const num f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
  const num r = i == 0 || i == 5 ? v : i == 1 ? q : i == 4 ? t : p, g = i == 1 || i == 2 ? v : i == 0 ? t : i == 3 ? q : p, b = i == 3 || i == 4 ? v : i == 2 ? t : i == 5 ? q : p;
  return (int(r * 255 + .5) << 16) | (int(g * 255 + .5) << 8) | int(b * 255 + .5);
}

num tX = 0, tY = 0, tS = 1, gA = 1;  // what is applied to everything
int cX = 0, cY = 0, cW = 720, cH = 840;
num K0 = 0, K1 = 0, K2 = 0, K3 = 0, CA = 1, DA = 1;
int CC = 0, DC = 0;
//#native
static Frame F;
static bool bDepth = false, bClear = false;
static int bTex = 0;
static inline void vput(num x, num y, num z, num u, num v) {
  Vtx q;
  q.x = float(x);
  q.y = float(y);
  q.z = float(z);
  q.u = float(u);
  q.v = float(v);
  q.k[0] = float(K0);
  q.k[1] = float(K1);
  q.k[2] = float(K2);
  q.k[3] = float(K3);
  q.c[0] = (uint8_t)(CC >> 16);
  q.c[1] = (uint8_t)(CC >> 8);
  q.c[2] = (uint8_t)CC;
  q.c[3] = (uint8_t)(sat(CA * gA) * 255 + .5);
  q.d[0] = (uint8_t)(DC >> 16);
  q.d[1] = (uint8_t)(DC >> 8);
  q.d[2] = (uint8_t)DC;
  q.d[3] = (uint8_t)(sat(DA) * 255 + .5);
  F.v.push_back(q);
}
static Vec<float> floats(int n) { return Vec<float>(size_t(n)); }  // zeroes in single precision, which rounds alike in both editions
static void vcell(num x0, num y0, num x1, num y1) {  // two triangles, u and v from 0 to 1; the same as six vput, but packed once
  vput(x0, y0, 0, 0, 0);
  Vtx a = F.v.back(), b = a, c = a, d = a;
  b.x = c.x = float(x1);
  c.y = d.y = float(y1);
  b.u = c.u = c.v = d.v = 1;
  F.v.push_back(b);
  F.v.push_back(c);
  F.v.push_back(a);
  F.v.push_back(c);
  F.v.push_back(d);
}
static void batch(int tex) {  // starts a new run of triangles when something about it differs
  if (!F.b.empty()) {
    Batch &l = F.b.back();
    l.count = int(F.v.size()) - l.first;
    if (l.tex == tex && l.depth == bDepth && !bClear && l.sx == cX && l.sy == cY && l.sw == cW && l.sh == cH) return;
    if (!l.count) F.b.pop_back();
  }
  Batch b;
  b.first = int(F.v.size());
  b.tex = tex;
  b.depth = bDepth;
  b.clearDepth = bClear;
  b.sx = cX;
  b.sy = cY;
  b.sw = cW;
  b.sh = cH;
  F.b.push_back(b);
  bClear = false;
  bTex = tex;
}
static void frameBegin() {
  if (F.v.capacity() < 48000) F.v.reserve(48000);  // the fullest frame has about half of that
  F.v.clear();
  F.b.clear();
  bDepth = bClear = false;
  bTex = 0;
}
static void frameEnd() {
  if (!F.b.empty()) F.b.back().count = int(F.v.size()) - F.b.back().first;
}
static void depthMode(bool on, bool clear) {
  bDepth = on;
  bClear = clear;
  batch(bTex);
}
//#end
void clip(num x, num y, num w, num h) {  // in the units of whatever is being drawn; stays inside the glass
  const num a = clamp(x * tS + tX, 0, 720), b = clamp(y * tS + tY, 0, 840), c = clamp((x + w) * tS + tX, 0, 720), d = clamp((y + h) * tS + tY, 0, 840);
  cX = int(a);
  cY = int(b);
  cW = imax(0, int(ceil(c)) - cX);
  cH = imax(0, int(ceil(d)) - cY);
  batch(0);
}
void unclip() {
  cX = cY = 0;
  cW = 720;
  cH = 840;
  batch(0);
}
void tint(int c, num a) {
  CC = c;
  CA = a;
}
void kind(num k0, num k1, num k2, num k3) {
  K0 = k0;
  K1 = k1;
  K2 = k2;
  K3 = k3;
}
// A box in its own coordinates, for the kinds that measure distances. c0 at the top, c1 at the bottom.
void local(num x, num y, num hx, num hy, num grow, int c0, int c1, num a) {
  if (a * gA < .003) return;
  const num Xx = hx + grow, Y = hy + grow, s = tS, x0 = (x - Xx) * s + tX, x1 = (x + Xx) * s + tX, y0 = (y - Y) * s + tY, y1 = (y + Y) * s + tY, u = Xx * s, v = Y * s;
  tint(c0, a);
  vput(x0, y0, 0, -u, -v);
  vput(x1, y0, 0, u, -v);
  CC = c1;
  vput(x1, y1, 0, u, v);
  CC = c0;
  vput(x0, y0, 0, -u, -v);
  CC = c1;
  vput(x1, y1, 0, u, v);
  vput(x0, y1, 0, -u, v);
}
void grad(num x, num y, num w, num h, num r, int c0, int c1, num a = 1) {
  r = fmin(r, fmin(w, h) * .5);
  kind(2, w * .5 * tS, h * .5 * tS, r * tS);
  local(x + w * .5, y + h * .5, w * .5, h * .5, 1, c0, c1, a);
}
void rr(num x, num y, num w, num h, num r, int c, num a = 1) { grad(x, y, w, h, r, c, c, a); }
void edge(num x, num y, num w, num h, num r, num t, int c, num a = 1) {
  r = fmin(r, fmin(w, h) * .5);
  kind(3 + fmin(.99, t * tS / 64), w * .5 * tS, h * .5 * tS, r * tS);
  local(x + w * .5, y + h * .5, w * .5, h * .5, 1, c, c, a);
}
void shade(num x, num y, num w, num h, num r, num soft, int c, num a = 1) {
  kind(4 + fmin(.99, soft * tS / 256), w * .5 * tS, h * .5 * tS, fmin(r, fmin(w, h) * .5) * tS);
  local(x + w * .5, y + h * .5, w * .5, h * .5, soft, c, c, a);
}
void disc(num x, num y, num r, int c, num a = 1) { rr(x - r, y - r, r * 2, r * 2, r, c, a); }
void arc(num x, num y, num r, num t, num a0, num a1, int c, num a = 1) {  // clockwise from +x, round ends
  if (a1 - a0 < .002) return;
  kind(5 + fmin(.99, fmin(a1 - a0, 6.4) / 8), r * tS, t * .5 * tS, fmod(fmod(a0, TAU) + TAU, TAU));
  local(x, y, r + t, r + t, 1, c, c, a);
}
void ring(num x, num y, num r, num t, int c, num a = 1) { arc(x, y, r, t, 0, 6.4, c, a); }
void glow(num x, num y, num r, int c, num a = 1, num p = 2) {
  if (a * gA < .003) return;
  kind(7, p, 0, 0);
  tint(c, a);
  const num x0 = (x - r) * tS + tX, x1 = (x + r) * tS + tX, y0 = (y - r) * tS + tY, y1 = (y + r) * tS + tY;
  vput(x0, y0, 0, -1, -1);
  vput(x1, y0, 0, 1, -1);
  vput(x1, y1, 0, 1, 1);
  vput(x0, y0, 0, -1, -1);
  vput(x1, y1, 0, 1, 1);
  vput(x0, y1, 0, -1, 1);
}
void ln(num x0, num y0, num x1, num y1, num t, int c, num a = 1) {  // round ends
  if (a * gA < .003) return;
  const num dx = x1 - x0, dy = y1 - y0, L = hypot(dx, dy), h = t * .5, g = h + 1, ux = L > 1e-6 ? dx / L : 1, uy = L > 1e-6 ? dy / L : 0, mx = (x0 + x1) * .5, my = (y0 + y1) * .5, Xx = L * .5 + g, s = tS;
  kind(2, (L * .5 + h) * s, h * s, h * s);
  tint(c, a);
  const num ax = ux * Xx, ay = uy * Xx, bx = -uy * g, by = ux * g, u = Xx * s, v = g * s;
  const num px0 = (mx - ax - bx) * s + tX, py0 = (my - ay - by) * s + tY, px1 = (mx + ax - bx) * s + tX, py1 = (my + ay - by) * s + tY, px2 = (mx + ax + bx) * s + tX, py2 = (my + ay + by) * s + tY, px3 = (mx - ax + bx) * s + tX, py3 = (my - ay + by) * s + tY;
  vput(px0, py0, 0, -u, -v);
  vput(px1, py1, 0, u, -v);
  vput(px2, py2, 0, u, v);
  vput(px0, py0, 0, -u, -v);
  vput(px2, py2, 0, u, v);
  vput(px3, py3, 0, -u, v);
}
void tri(num x0, num y0, num x1, num y1, num x2, num y2, int c, num a = 1) {  // no soft edge; lay a line over it where that shows
  kind(0, 0, 0, 0);
  tint(c, a);
  vput(x0 * tS + tX, y0 * tS + tY, 0, 1, 0);
  vput(x1 * tS + tX, y1 * tS + tY, 0, 1, 0);
  vput(x2 * tS + tX, y2 * tS + tY, 0, 1, 0);
}
void quad(num x0, num y0, num x1, num y1, num x2, num y2, num x3, num y3, int c, num a = 1) {
  tri(x0, y0, x1, y1, x2, y2, c, a);
  tri(x0, y0, x2, y2, x3, y3, c, a);
}
void poly(const Vec<num> &p, int c, num a = 1, num soft = 1) {  // convex, x y x y ...; the outline is feathered
  const int n = idiv(len(p), 2);
  num mx = 0, my = 0;
  for (int i = 0; i < n; i++) {
    mx += p[i * 2] / n;
    my += p[i * 2 + 1] / n;
  }
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    tri(mx, my, p[i * 2], p[i * 2 + 1], p[j * 2], p[j * 2 + 1], c, a);
    if (soft > 0) ln(p[i * 2], p[i * 2 + 1], p[j * 2], p[j * 2 + 1], soft, c, a);
  }
}
// tex with corners rounded. The crop is in 0..1 from the top left; how: colour treatment 0..4.
void image(int tex, num x, num y, num w, num h, num r, num u0, num v0, num u1, num v1, int how = 0, num a = 1, int c = 0xffffff) {
  if (a * gA < .003) return;
  batch(tex);
  kind(6 + how / 16.0, w * .5 * tS, h * .5 * tS, r * tS);
  tint(c, a);
  DC = (int(sat(u0) * 255 + .5) << 16) | (int(sat(v0) * 255 + .5) << 8) | int(sat(u1) * 255 + .5);
  DA = sat(v1);
  const num X0 = x * tS + tX, Y0 = y * tS + tY, X1 = (x + w) * tS + tX, Y1 = (y + h) * tS + tY;
  vput(X0, Y0, 0, 0, 0);
  vput(X1, Y0, 0, 1, 0);
  vput(X1, Y1, 0, 1, 1);
  vput(X0, Y0, 0, 0, 0);
  vput(X1, Y1, 0, 1, 1);
  vput(X0, Y1, 0, 0, 1);
  batch(0);
}
void cover(int tex, num x, num y, num w, num h, num r, num aspect, num zoom = 1, int how = 0, num a = 1) {  // fills the box, cropping what sticks out
  const num box = w / h, k = 1 / zoom, uw = (aspect > box ? box / aspect : 1) * k, vh = (aspect > box ? 1 : aspect / box) * k;
  image(tex, x, y, w, h, r, .5 - uw * .5, .5 - vh * .5, .5 + uw * .5, .5 + vh * .5, how, a);
}
void wall(int id, num t, num e, int A, int B, num x, num y, num w, num h, num a = 1) {  // the part of a wallpaper that lies under a box
  kind(8, id, t, e);
  tint(A, a);
  DC = B;
  DA = 1;
  const num X0 = x * tS + tX, Y0 = y * tS + tY, X1 = (x + w) * tS + tX, Y1 = (y + h) * tS + tY;
  vput(X0, Y0, 0, x, y);
  vput(X1, Y0, 0, x + w, y);
  vput(X1, Y1, 0, x + w, y + h);
  vput(X0, Y0, 0, x, y);
  vput(X1, Y1, 0, x + w, y + h);
  vput(X0, Y1, 0, x, y + h);
}

// ---- lettering -------------------------------------------------------------
// Ominous Round: every letter is a few pen strokes. l: a line through points, a: an arc (cx cy rx ry from to, degrees, y up).
// Hundredths of an em, baseline 0, capitals 70, small letters 50. Weight is chosen when drawing. From 128 on: symbols.
const Str GLYPHS[] = {
    "28", "22l11 70 11 23a11 3 1 1 0 360", "32l10 72 10 54l22 72 22 54", "64l24 66 16 4l46 66 38 4l8 46 56 46l6 24 54 24", "60a30 51 19 16 35 270a30 19 21 16 90 -145l30 78 30 -8", "82a20 54 13 15 0 360a62 16 13 15 0 360l62 70 20 0",
    "70l62 0 22 48a32 57 13 13 220 -45l41 48 22 38a27 19 19 19 105 330l44 9 60 34", "20l10 72 10 54", "34a42 32 32 46 120 240", "34a-8 32 32 46 60 -60", "44l22 70 22 42l10 63 34 49l34 63 10 49", "60l10 32 50 32l30 52 30 12",
    "22l12 4 7 -10", "42l8 28 34 28", "22a11 3 1 1 0 360", "38l5 -6 33 76",
    "60a30 35 21 35 0 360", "60l15 56 33 70 33 0", "60a29 50 20 20 160 -32l46 39 9 0 52 0", "60a28 52.5 18 17.5 150 -90a28 17.5 21 17.5 90 -150", "60l42 0 42 70 7 20 54 20", "60l48 70 16 70 13 39a29 22.5 21 22.5 132 -145",
    "60a30 22 21 22 0 360a41 24 32 46 180 100", "60l8 70 52 70 24 0", "60a30 53 17.5 17 0 360a30 18 21 18 0 360", "60a30 48 21 22 0 360a19 46 32 46 0 -80", "22a11 4 1 1 0 360a11 42 1 1 0 360", "22a12 42 1 1 0 360l12 4 7 -10",
    "60l50 54 10 32 50 10", "60l10 42 50 42l10 22 50 22", "60l10 54 50 32 10 10", "50a25 53 16 17 165 -48l35 40 25 30 25 21a25 3 1 1 0 360", "92a46 27 38 42 -50 240a45 28 16 17 0 360l61 45 61 22a69 22 8 11 180 330a48 27 36 42 -30 60",
    "62l6 0 31 70 56 0l15 23 47 23", "61l10 0 10 70 32 70a32 53.5 17 16.5 90 -90l32 37 10 37l32 37 34 37a34 18.5 18 18.5 90 -90l34 0 10 0", "66a36 35 28 35 48 312", "68l10 0 10 70 28 70a28 35 31 35 90 -90l28 0 10 0", "55l48 70 10 70 10 0 48 0l10 36 43 36",
    "52l47 70 10 70 10 0l10 35 42 35", "70a36 35 28 35 48 360l64 35 42 35", "68l10 0 10 70l58 0 58 70l10 36 58 36", "22l11 0 11 70", "50l40 70 40 18a23 18 17 18 0 -165", "60l10 0 10 70l52 70 10 28l24 42 54 0", "51l10 70 10 0 46 0",
    "82l10 0 10 70 41 20 72 70 72 0", "70l10 0 10 70 60 0 60 70", "74a37 35 30 35 0 360", "59l10 0 10 70 33 70a33 51 19 19 90 -90l33 32 10 32", "74a37 35 30 35 0 360l45 16 66 -5", "61l10 0 10 70 33 70a33 51.5 19 18.5 90 -90l33 33 10 33l32 33 54 0",
    "58a29 52.5 19 17.5 35 270a29 17.5 21 17.5 90 -145", "56l4 70 52 70l28 70 28 0", "68l10 70 10 24a34 24 24 24 180 360l58 24 58 70", "60l5 70 30 0 55 70", "88l5 70 24 0 44 60 64 0 83 70", "60l7 70 53 0l53 70 7 0", "58l5 70 29 34 53 70l29 34 29 0",
    "58l8 70 50 70 8 0 52 0", "34l26 78 10 78 10 -12 26 -12", "38l5 76 33 -6", "34l8 78 24 78 24 -12 8 -12", "50l8 44 25 68 42 44", "52l4 -10 48 -10", "30l8 74 20 62",
    "55a27 25 19 25 0 360l46 50 46 0", "56l10 74 10 0a29 25 19 25 0 360", "49a28 25 20 25 52 308", "56l46 74 46 0a27 25 19 25 0 360", "54l8 27 47 27a27.5 25 19.5 25 6 315", "33a29 60 13 14 80 180l16 60 16 0l5 48 29 48", "56a27 25 19 25 0 360l46 50 46 -4a28 -4 18 16 0 -145",
    "55l10 74 10 0a27.5 32 17.5 18 180 0l45 32 45 0", "22l11 50 11 0a11 68 1 1 0 360", "24l13 50 13 -8a3 -8 10 12 0 -85a13 68 1 1 0 360", "50l10 74 10 0l42 50 10 20l21 30 44 0", "22l11 74 11 0", "82l10 50 10 0a25.5 33 15.5 17 180 0l41 33 41 0a56.5 33 15.5 17 180 0l72 33 72 0",
    "55l10 50 10 0a27.5 32 17.5 18 180 0l45 32 45 0", "56a28 25 20 25 0 360", "56l10 50 10 -20a29 25 19 25 0 360", "56l46 50 46 -20a27 25 19 25 0 360", "36l10 50 10 0a27 31 17 19 180 80", "46a23 37.5 14.5 12.5 35 270a23 12.5 16 12.5 90 -145",
    "36l16 66 16 12a28 12 12 12 180 280l5 50 30 50", "55l10 50 10 18a27.5 18 17.5 18 180 360l45 50 45 0", "50l5 50 25 0 45 50", "74l5 50 21 0 37 43 53 0 69 50", "50l6 50 44 0l44 50 6 0", "50l5 50 25 2l45 50 21 -12 15 -18 7 -19", "48l7 50 41 50 7 0 42 0",
    "36a26 60 10 18 100 180l16 60 16 40 8 33 16 26 16 6a26 6 10 18 180 260", "22l11 80 11 -14", "36a10 60 10 18 80 0l20 60 20 40 28 33 20 26 20 6a10 6 10 18 0 -80", "60a20 32 10 9 180 0a40 32 10 9 180 360", "28",
    // 128 TM, copyright, degree, middle dot, times, divide, minus, right, left, up, down, root, pi, apostrophe, dash, ellipsis, bullet, tick, erase
    "80l4 70 30 70l17 70 17 36l40 36 40 70 55 46 70 70 70 36", "84a42 35 34 35 0 360a43 35 15 17 50 310", "36a18 58 10 11 0 360", "22a11 28 1.4 1.4 0 360", "60l14 48 46 16l46 48 14 16", "60l10 32 50 32a30 52 1.5 1.5 0 360a30 12 1.5 1.5 0 360", "60l10 32 50 32",
    "70l8 32 62 32l42 52 62 32 42 12", "70l62 32 8 32l28 52 8 32 28 12", "60l30 4 30 64l11 45 30 64 49 45", "60l30 64 30 4l11 23 30 4 49 23", "62l5 30 14 34 26 4 38 70 58 70", "62l6 50 56 50l18 50 15 0l43 50 43 10a50 10 7 10 180 290", "20l12 72 8 56", "62l8 28 54 28",
    "72a12 3 1 1 0 360a36 3 1 1 0 360a60 3 1 1 0 360", "36a18 30 4 4 0 360a18 30 1.5 1.5 0 360", "66l10 34 26 14 57 58", "84l28 62 74 62 74 6 28 6 8 34 28 62l40 46 60 22l60 46 40 22"};
const int GN = 95 + 1 + 19, AW = 1024, CELL = 78, EM = 64, GX = 9, GY = 58;  // texels per em; where the pen starts inside a cell
const num SPREAD = .16;                                                    // of an em: how far distances are kept
struct GlyphAt {
  num adv = 0, w = 0;
  int x = 0, y = 0;
};
Vec<GlyphAt> glyphs;
Atlas ATLAS;
const int CELLH = 80;
Vec<num> strokes(const Str &g, int from) {  // line pieces x0 y0 x1 y1 in ems, y down
  Vec<num> out, v;
  int i = from, n = len(g);
  while (i < n) {
    const int op = ord(g, i);
    i++;
    v.clear();
    while (i < n && ord(g, i) != 108 && ord(g, i) != 97) {
      int j = i;
      while (j < n && ord(g, j) != 32 && ord(g, j) != 108 && ord(g, j) != 97) j++;
      v.push_back(numOf(sub(g, i, j - i)));
      i = j < n && ord(g, j) == 32 ? j + 1 : j;
    }
    if (op == 108) {
      for (int k = 0; k + 3 < len(v); k += 2) {
        out.push_back(v[k] / 100);
        out.push_back(-v[k + 1] / 100);
        out.push_back(v[k + 2] / 100);
        out.push_back(-v[k + 3] / 100);
      }
    } else {
      const int m = v[2] < 5 ? 6 : 22;
      for (int k = 0; k < m; k++) {
        const num a = (v[4] + (v[5] - v[4]) * k / m) * PI / 180, b = (v[4] + (v[5] - v[4]) * (k + 1) / m) * PI / 180;
        out.push_back((v[0] + v[2] * cos(a)) / 100);
        out.push_back(-(v[1] + v[3] * sin(a)) / 100);
        out.push_back((v[0] + v[2] * cos(b)) / 100);
        out.push_back(-(v[1] + v[3] * sin(b)) / 100);
      }
    }
  }
  return out;
}
void bakeFont() {
  if (len(glyphs)) return;
  const int cols = idiv(AW, CELL), rows = idiv(GN + cols - 1, cols);
  ATLAS.w = AW;
  ATLAS.h = rows * CELLH;
  ATLAS.px.resize(ATLAS.w * ATLAS.h);
  for (int g = 0; g < GN; g++) {
    const Str s = GLYPHS[g];
    int d = 0;
    while (d < len(s) && ord(s, d) < 58) d++;
    GlyphAt q;
    q.adv = numOf(sub(s, 0, d)) / 100;
    q.x = (g % cols) * CELL;
    q.y = idiv(g, cols) * CELLH;
    q.w = d < len(s) ? 1 : 0;
    const Vec<num> k = strokes(s, d);
    glyphs.push_back(q);
    for (int y = 0; y < CELLH; y++)
      for (int x = 0; x < CELL; x++) {
        const num px = (x + .5 - GX) / EM, py = (y + .5 - GY) / EM;
        num best = 9;
        for (int i = 0; i < len(k); i += 4) {
          const num ex = k[i + 2] - k[i], ey = k[i + 3] - k[i + 1], qx = px - k[i], qy = py - k[i + 1], L = ex * ex + ey * ey, t = L > 0 ? clamp((qx * ex + qy * ey) / L, 0, 1) : 0, dx = qx - ex * t, dy = qy - ey * t, dd = dx * dx + dy * dy;
          if (dd < best) best = dd;
        }
        ATLAS.px[(q.y + y) * AW + q.x + x] = int(sat(sqrt(best) / SPREAD) * 255 + .5);
      }
  }
}
int glyphOf(int c) { return c >= 128 && c < 147 ? c - 128 + 96 : c < 32 || c > 126 ? 31 : c - 32; }
num tw(const Str &s, num size, num track = 0) {  // width of a line
  num w = 0;
  for (int i = 0; i < len(s); i++) w += (glyphs[glyphOf(ord(s, i))].adv + track) * size;
  return w - (len(s) ? track * size : 0);
}
// y is the middle of the capitals. align -1 left, 0 centred, 1 right. weight: stroke in hundredths of an em (7 thin, 10 text, 14 bold). Returns the width.
num txt(const Str &s, num x, num y, num size, num weight, int c, int align = -1, num a = 1, num track = 0, num soft = 0) {
  const num w = tw(s, size, track);
  if (a * gA < .003 || !len(s)) return w;
  if (align == 0) x -= w * .5;
  if (align == 1) x -= w;
  const num z = size * tS;
  kind(1, SPREAD * z, weight * .005 * z, soft * tS);
  tint(c, a);
  const num base = (y + size * .35) * tS + tY, h = weight * .005 + .03 + soft / size, l = fmin(GX * 1.0 / EM - .01, h), up = .80 + fmin(.08, h), dn = .20 + fmin(.10, h);
  num Xx = x * tS + tX;
  for (int i = 0; i < len(s); i++) {
    const GlyphAt &g = glyphs[glyphOf(ord(s, i))];
    if (g.w > 0) {
      const num r = fmin((CELL - GX - 1) * 1.0 / EM, g.adv + l), x0 = Xx - l * z, x1 = Xx + r * z, y0 = base - up * z, y1 = base + dn * z;
      if (x1 > 0 && x0 < 720 && y1 > 0 && y0 < 840) {
        const num u0 = (g.x + GX - l * EM) / AW, u1 = (g.x + GX + r * EM) / AW, v0 = (g.y + GY - up * EM) / ATLAS.h, v1 = (g.y + GY + dn * EM) / ATLAS.h;
        vput(x0, y0, 0, u0, v0);
        vput(x1, y0, 0, u1, v0);
        vput(x1, y1, 0, u1, v1);
        vput(x0, y0, 0, u0, v0);
        vput(x1, y1, 0, u1, v1);
        vput(x0, y1, 0, u0, v1);
      }
    }
    Xx += (g.adv + track) * z;
  }
  return w;
}
void txtTurned(const Str &s, num x, num y, num size, num weight, int c, num turn, num a = 1, num soft = 0) {  // centred, turned clockwise
  if (a * gA < .003) return;
  const num z = size * tS, cs = cos(turn), sn = sin(turn), cx = x * tS + tX, cy = y * tS + tY;
  kind(1, SPREAD * z, weight * .005 * z, soft * tS);
  tint(c, a);
  num Xx = -tw(s, z) * .5;
  for (int i = 0; i < len(s); i++) {
    const GlyphAt &g = glyphs[glyphOf(ord(s, i))];
    if (g.w > 0) {
      const num l = .11, r = g.adv + .11, x0 = Xx - l * z, x1 = Xx + r * z, y0 = -.52 * z, y1 = .61 * z, u0 = (g.x + GX - l * EM) / AW, u1 = (g.x + GX + r * EM) / AW, v0 = (g.y + GY - .87 * EM) / ATLAS.h, v1 = (g.y + GY + .26 * EM) / ATLAS.h;
      vput(cx + x0 * cs - y0 * sn, cy + x0 * sn + y0 * cs, 0, u0, v0);
      vput(cx + x1 * cs - y0 * sn, cy + x1 * sn + y0 * cs, 0, u1, v0);
      vput(cx + x1 * cs - y1 * sn, cy + x1 * sn + y1 * cs, 0, u1, v1);
      vput(cx + x0 * cs - y0 * sn, cy + x0 * sn + y0 * cs, 0, u0, v0);
      vput(cx + x1 * cs - y1 * sn, cy + x1 * sn + y1 * cs, 0, u1, v1);
      vput(cx + x0 * cs - y1 * sn, cy + x0 * sn + y1 * cs, 0, u0, v1);
    }
    Xx += g.adv * z;
  }
}
Str fitTxt(const Str &s, num size, num room) {  // cut short with an ellipsis
  if (tw(s, size) <= room) return s;
  int n = len(s);
  while (n > 0 && tw(sub(s, 0, n), size) + .72 * size > room) n--;
  while (n > 0 && ord(s, n - 1) == 32) n--;
  return sub(s, 0, n) + "\217";
}
Vec<Str> wrapTxt(const Str &s, num size, num room) {  // newline is \n
  Vec<Str> out;
  Str line, word;
  for (int i = 0; i <= len(s); i++) {
    const int c = i < len(s) ? ord(s, i) : 10;
    if (c == 32 || c == 10) {
      if (len(line) && tw(line + " " + word, size) > room) {
        out.push_back(line);
        line = word;
      } else
        line = len(line) ? line + " " + word : word;
      word = "";
      if (c == 10) {
        out.push_back(line);
        line = "";
      }
    } else
      word += sub(s, i, 1);
  }
  return out;
}
num para(const Str &s, num x, num y, num size, num weight, int c, num room, num lead, num a = 1) {  // returns the height
  const Vec<Str> l = wrapTxt(s, size, room);
  for (int i = 0; i < len(l); i++) txt(l[i], x, y + lead * i + lead * .5, size, weight, c, -1, a);
  return lead * len(l);
}
Str ascii(const Str &s) {  // UTF-8 folded to what the typeface has
  const Str from = "AAAAAAACEEEEIIIIDNOOOOO\204OUUUUYPsaaaaaaaceeeeiiiidnooooo\205ouuuuypy"  // U+00C0 to U+017F
                   "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
  Str o;
  for (int i = 0; i < len(s); i++) {
    const int c = ord(s, i);
    if (c < 127) o += c < 32 ? Str(" ") : sub(s, i, 1);
    else if (c >= 0xC3 && c < 0xC6 && i + 1 < len(s)) {
      const int d = ord(s, i + 1) - 128;
      o += d >= 0 && d < 64 ? sub(from, (c - 0xC3) * 64 + d, 1) : Str("?");
      i++;
    } else if (c >= 0xC0) {
      while (i + 1 < len(s) && ord(s, i + 1) >= 128 && ord(s, i + 1) < 0xC0) i++;
    }
  }
  return o;
}

// ---- solids: a camera, and triangles with a depth --------------------------
struct V3 {
  num x = 0, y = 0, z = 0;
};
static inline V3 v3(num x, num y, num z) {
  V3 r;
  r.x = x;
  r.y = y;
  r.z = z;
  return r;
}
static inline V3 add(const V3 &a, const V3 &b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 less(const V3 &a, const V3 &b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 mul(const V3 &a, num k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline V3 mad(const V3 &a, const V3 &b, num k) { return v3(a.x + b.x * k, a.y + b.y * k, a.z + b.z * k); }
static inline V3 mix3(const V3 &a, const V3 &b, num k) { return v3(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k); }
static inline num dot(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(const V3 &a, const V3 &b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline V3 unit(const V3 &a) {
  const num l = sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
  return l > 1e-9 ? v3(a.x / l, a.y / l, a.z / l) : v3(0, 1, 0);
}
// The camera. Flat (iso): f is screen units per metre, depth runs over 2 * far. Perspective: f is the focal length in screen units.
bool camFlat = true;
num camF = 8, camCX = 360, camCY = 420, camFar = 400;
V3 camE, camR, camU, camD;  // eye, right, up, forward
void look(const V3 &eye, const V3 &at, const V3 &up) {
  camE = cp(eye);
  camD = unit(less(at, eye));
  camR = unit(cross(camD, up));
  camU = cross(camR, camD);
}
num sX = 0, sY = 0, sZ = 0;  // where the last point landed
bool toScreen(num x, num y, num z) {
  const num dx = x - camE.x, dy = y - camE.y, dz = z - camE.z, a = dx * camR.x + dy * camR.y + dz * camR.z, b = dx * camU.x + dy * camU.y + dz * camU.z, c = dx * camD.x + dy * camD.y + dz * camD.z;
  if (camFlat) {
    sX = (camCX + a * camF) * tS + tX;
    sY = (camCY - b * camF) * tS + tY;
    sZ = clamp(.5 + c / (2 * camFar), 0, .9999);
    return true;
  }
  if (c < .25) return false;
  sX = (camCX + a * camF / c) * tS + tX;
  sY = (camCY - b * camF / c) * tS + tY;
  sZ = 2 - .25 / c;
  return true;
}
num light(num nx, num ny, num nz) {  // sun from the upper left, sky from above
  const num d = nx * -.48 + ny * .78 + nz * .40;
  return .52 + .50 * fmax(0, d) + .10 * ny;
}
void tri3(num ax, num ay, num az, num bx, num by, num bz, num cx, num cy, num cz, num ua, num va, num ub, num vb, num uc, num vc) {
  if (!toScreen(ax, ay, az)) return;
  const num x0 = sX, y0 = sY, z0 = sZ;
  if (!toScreen(bx, by, bz)) return;
  const num x1 = sX, y1 = sY, z1 = sZ;
  if (!toScreen(cx, cy, cz)) return;
  vput(x0, y0, z0, ua, va);
  vput(x1, y1, z1, ub, vb);
  vput(sX, sY, sZ, uc, vc);
}
// Four corners in order. The kind and colours are whatever is set; u v run from 0 to U, V.
void face(num ax, num ay, num az, num bx, num by, num bz, num cx, num cy, num cz, num dx, num dy, num dz, num U = 1, num V = 0) {
  if (K0 < 1) {
    tri3(ax, ay, az, bx, by, bz, cx, cy, cz, 1, 0, 1, 0, 1, 0);
    tri3(ax, ay, az, cx, cy, cz, dx, dy, dz, 1, 0, 1, 0, 1, 0);
  } else {
    tri3(ax, ay, az, bx, by, bz, cx, cy, cz, 0, 0, U, 0, U, V);
    tri3(ax, ay, az, cx, cy, cz, dx, dy, dz, 0, 0, U, V, 0, V);
  }
}
void plain(int c, num a = 1) {
  kind(0, 0, 0, 0);
  tint(c, a);
}
// An upright box turned by yaw about its middle. l along the heading, w across, from y0 to y1. taper shrinks the top.
void block3(num x, num z, num yaw, num l, num w, num y0, num y1, int c, num taperL = 1, num taperW = 1, num shift = 0, int top = -1, num a = 1) {
  const num cs = cos(yaw), sn = sin(yaw), hl = l * .5, hw = w * .5, tl = hl * taperL, tw_ = hw * taperW;
  num bx[4], bz[4], tx[4], tz[4];
  for (int i = 0; i < 4; i++) {
    const num p = i == 0 || i == 3 ? 1 : -1, q = i < 2 ? 1 : -1;
    bx[i] = x + cs * p * hl - sn * q * hw;
    bz[i] = z + sn * p * hl + cs * q * hw;
    tx[i] = x + cs * (p * tl + shift) - sn * q * tw_;
    tz[i] = z + sn * (p * tl + shift) + cs * q * tw_;
  }
  kind(0, 0, 0, 0);
  for (int i = 0; i < 4; i++) {
    const int j = (i + 1) % 4;
    const num ex = bx[j] - bx[i], ez = bz[j] - bz[i], L = hypot(ex, ez), nx = L > 0 ? ez / L : 0, nz = L > 0 ? -ex / L : 0;
    if (camFlat && nx * camD.x + nz * camD.z > .02 && taperL > .95 && taperW > .95) continue;  // faces away
    tint(lit(c, light(nx, .15, nz)), a);
    face(bx[i], y0, bz[i], bx[j], y0, bz[j], tx[j], y1, tz[j], tx[i], y1, tz[i]);
  }
  tint(lit(top < 0 ? c : top, light(0, 1, 0)), a);
  face(tx[0], y1, tz[0], tx[1], y1, tz[1], tx[2], y1, tz[2], tx[3], y1, tz[3]);
}
void flat3(num x0, num z0, num x1, num z1, num y) { face(x0, y, z0, x1, y, z0, x1, y, z1, x0, y, z1, x1 - x0, z1 - z0); }
void ground3(num x0, num z0, num x1, num z1, num y) {  // like flat3, but its texture stays put when the piece moves with the camera
  if (x1 <= x0 || z1 <= z0) return;
  tri3(x0, y, z0, x1, y, z0, x1, y, z1, x0, z0, x1, z0, x1, z1);
  tri3(x0, y, z0, x1, y, z1, x0, y, z1, x0, z0, x1, z1, x0, z1);
}
void disc3(num x, num y, num z, num r, int n, num ratio = 1, num yaw = 0) {  // on the ground
  const num cs = cos(yaw), sn = sin(yaw);
  for (int i = 0; i < n; i++) {
    const num a = TAU * i / n, b = TAU * (i + 1) / n, ax = cos(a) * r, az = sin(a) * r * ratio, bx = cos(b) * r, bz = sin(b) * r * ratio;
    tri3(x, y, z, x + ax * cs - az * sn, y, z + ax * sn + az * cs, x + bx * cs - bz * sn, y, z + bx * sn + bz * cs, 1, 0, K1, 0, K1, 0);
  }
}
void ball3(const V3 &p, num r, int c, int n = 8, num squash = 1, num a = 1) {  // shaded per corner
  kind(0, 0, 0, 0);
  const int m = idiv(n, 2);
  for (int i = 0; i < m; i++)
    for (int j = 0; j < n; j++) {
      const num a0 = PI * i / m, a1 = PI * (i + 1) / m, b0 = TAU * j / n, b1 = TAU * (j + 1) / n;
      const num s0 = sin(a0), s1 = sin(a1), c0 = cos(a0), c1 = cos(a1), x0 = cos(b0), z0 = sin(b0), x1 = cos(b1), z1 = sin(b1);
      for (int t = 0; t < 6; t++) {
        const int q = t == 0 || t == 3 ? 0 : t == 1 ? 1 : t == 2 || t == 4 ? 2 : 3;
        const num s = q == 0 || q == 1 ? s0 : s1, y = q == 0 || q == 1 ? c0 : c1, x = q == 0 || q == 3 ? x0 : x1, z = q == 0 || q == 3 ? z0 : z1;
        if (!toScreen(p.x + s * x * r, p.y + y * r * squash, p.z + s * z * r)) return;
        const num h = pow(fmax(0, s * x * -.40 + y * .80 + s * z * .45), 18) * .45;
        tint(mix(lit(c, light(s * x, y, s * z)), WHITE, h), a);
        vput(sX, sY, sZ, 1, 0);
      }
    }
}
// ============================================================================
//  The system: pointer and keys, widgets, the boot sequence, the home screen,
//  icons, and The Strip, which carries things from any app into any other.
// ============================================================================
enum { A_MINI = 0, A_SNAKE, A_CAM, A_MAPS, A_MAIL, A_CALC, A_SUB, A_WALLS, A_STRIP, A_GUIDE,
//#native
       A_HEAD,A_GARAGE,
//#end
       A_N };
const Str APP_ID[] = {"mini", "snake", "camera", "maps", "mail", "calc", "sublevel", "walls", "strip", "guide",
//#native
                      "headhunt","garage"
//#end
};
const Str APP_NAME[] = {"Gridlock Mini", "Snake Cubed", "Camera", "OOrwell Maps", "Mail", "Calculator", "Sublevel", "Walls", "The Strip", "Read Me",
//#native
                        "HEADHUNT","Garage"
//#end
};

