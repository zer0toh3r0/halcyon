// ---- marks and particles below the streets ------------------------------------
// Sprites and marks have shaders of their own. Both are drawn into the resolved picture, when its depth can be read: sprites fade out softly where they touch
// something, and a mark is thrown onto whatever surface lies within a thin box, so that it wraps round edges, falls into missing tiles and never flickers.
namespace under {
namespace fxi {
enum Kind : uint8_t { SMOKE, STREAK, DROP, CHIP, GLASS, FLASH, TONGUE, GLOW, RING, WISP, ARC, BRASS };  // matches FS_SPRITE
enum : uint8_t { HITS = 1, STAINS = 2, SOUR = 4, TRAILS = 8, WATER = 16, SWIRLS = 32, RESTS = 64, AT_GUN = 128 };
enum { MK_WET = DC_ACID + 1, MK_DOTS, MK_DENT };  // marks nobody outside asks for: a damp patch, loose drops of blood, a dent in metal

static const char *VS_SPRITE = R"GLSL(
layout(location=0) in vec4 aP; layout(location=1) in vec4 aD; layout(location=2) in vec4 aC; layout(location=3) in vec4 aK;      // middle, half width | half length along an axis (0: faces the eye), turn | tint, cover | kind, seed, age, heat
uniform mat4 uVP; uniform vec3 uSide; out vec2 vQ; out vec3 vP; flat out vec4 vC,vK; flat out vec2 vS; out vec3 vX,vY,vZ,vL; out float vAir;
vec3 lit(vec3 p,vec3 n,float w){ vec3 d=vec3(0.),s=d; lamps(p,n,n,1.,w,d,s); return d/(1.+.24*max(d.r,max(d.g,d.b))); }      // what hangs in the beam of a strong lamp keeps its colour
void main(){ vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 to=aP.xyz-uCam; float d=length(to),s=aP.w,l=length(aD.xyz),k=aK.x,px=d*1.15/uRes.y; vec3 e=to/max(d,1e-4),r,u,p; vC=aC; vK=aK;
  if(k>7.5&&k<8.5){ vec3 n=normalize(aD.xyz); r=normalize(cross(n,abs(n.x)>.9?vec3(0.,0.,1.):vec3(1.,0.,0.))); u=cross(r,n); p=aP.xyz+(r*c.x+u*c.y)*s; l=s; }
  else if(l>1e-5){ if(k<10.5&&s<px*.6){ vC.a*=max(s/(px*.6),.12); s=px*.6; } u=aD.xyz/l; r=cross(u,e); float q=length(r); r=q>1e-3?r/q:uSide; p=aP.xyz+u*c.y*(l+s*(k>9.5?1.:0.))+r*c.x*s; }
  else { if(k>.5&&k<4.5&&s<px*.7){ vC.a*=max(s/(px*.7),.15); s=px*.7; } r=normalize(uSide-e*dot(uSide,e)); u=cross(r,e); float a=aD.w,co=cos(a),si=sin(a); vec3 t=r*co+u*si; u=u*co-r*si; r=t; p=aP.xyz+(r*c.x+u*c.y)*s; l=s; }
  vQ=c; vS=vec2(s,l); vP=p; vX=vY=vZ=vL=vec3(0.);
  if(k<.5){ vec3 q=mix(aP.xyz,p,.6); vL=lit(q,vec3(0.,1.,0.),900.); vX=lit(q,r,1.); vY=lit(q,u,1.); vZ=lit(q,-e,1.); }
  else if(k<4.5||(k>7.5&&k<9.5)||k>10.5) vL=lit(aP.xyz,vec3(0.,1.,0.),900.);
  vAir=1.-min(hazeAmt(p),.97); gl_Position=uVP*vec4(p,1.); }
)GLSL";
static const char *FS_SPRITE = R"GLSL(
in vec2 vQ; in vec3 vP; flat in vec4 vC,vK; flat in vec2 vS; in vec3 vX,vY,vZ,vL; in float vAir; layout(location=0) out vec4 o; layout(location=1) out vec4 oR; uniform sampler2D uDepth; uniform mat4 uP;      // oR.a: how little the past says about this pixel
float behind(){ return uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy),0).r*2.-1.+uP[2][2]); }
vec3 hot(float t){ return vec3(1.,.20,.025)*smoothstep(0.,.35,t)*1.5+vec3(1.4,.85,.16)*smoothstep(.22,.75,t)*4.+vec3(1.,1.,.85)*smoothstep(.68,1.05,t)*12.; }      // soot that glows: dull red, orange, yellow, white
float lines(float x,float w){ return exp(-x*x/(w*w)); }
void sprite(){ vec2 q=vQ; float k=vK.x,r=length(q); if(k<.5&&r>1.) discard; float sd=vK.y,age=vK.z,heat=vK.w,z=1./gl_FragCoord.w,gap=behind()-z; if(gap<0.) discard; float a; vec3 c=vC.rgb,amb=uPal[8].rgb*.7,air=vec3(vAir);
  if(k<.5){ float f=clamp(.11+vS.x*.07,.11,.30); vec2 s=vec2(sd*.317,sd*.713); float n1=nsl(q*f+s,0.),n2=nsl(q*f*2.7+s.yx+(n1-.5)*.16+vec2(0.,-age*.10),0.); if(heat<.01&&.78-.22*age-r*r*1.05+(n1*.50+n2*.34-.34)*mix(2.7,3.6,age)<=0.) discard; float n3=nsl(q*f*7.3+s+(n2-.5)*.10,0.),n=n1*.50+n2*.34+n3*.16;
    float body=1.02-r*r*1.05+(n-.5)*mix(2.7,3.6,age)-.24-.22*age; float d=clamp(body*1.25,0.,1.); d*=d*(3.-2.*d); a=d*vC.a*clamp(gap/(vS.x*.55+.02),0.,1.)*smoothstep(.12,.12+min(vS.x,.7),z); if(a<.003&&heat<.01) discard;
    vec3 N=normalize(vec3(q*1.15+(vec2(n2,n1)-.5)*2.4+(vec2(n3,n2)-.5)*1.3,sqrt(max(1.-r*r,0.))+.22)),w=N*N; vec3 L=w.x*(N.x>0.?vX:vL-vX)+w.y*(N.y>0.?vY:vL-vY)+w.z*(N.z>0.?vZ:vL-vZ);
    c*=(L*mix(.62,1.25,n)+vL*.18+amb); vec3 g=vec3(0.); if(heat>.004){ float t=heat*(.34+.62*d+.30*(1.-r))+(n-.5)*1.5-.42*(1.-heat)-.10; g=hot(clamp(t,0.,1.2)); c*=1.-.6*heat; }
    o=vec4((c*a+g*d*clamp(gap/(vS.x*.4+.02),0.,1.)*vC.a)*air,a); return; }
  float soft=clamp(gap/.03,0.,1.);
  if(k<1.5){ float t=1.-abs(q.y),e=q.y*.5+.5; a=lines(q.x,.30+.25*e)*smoothstep(0.,.35,t)*mix(.35,1.,e)*soft*vC.a; vec3 h=mix(c,vec3(max(c.r,max(c.g,c.b))),lines(q.x,.22)*.55*e); o=vec4(h*heat*a*air,0.); return; }      // spark, tracer: the head is at q.y = 1
  if(k<2.5){ float w=mix(.55,1.,smoothstep(-1.,.5,q.y)); vec2 e=vec2(q.x/w,q.y); r=length(e); a=smoothstep(1.,.72,r)*vC.a*soft; if(a<.01) discard; vec3 N=normalize(vec3(e*vec2(1.,.8),sqrt(max(1.-r*r,0.))+.15)); float s=smoothstep(.93,.99,dot(N,normalize(vec3(-.35,.55,.75))));
    c=c*(vL*(.55+.45*N.y)+amb)*(.75+.5*(1.-r))+vL*(s*.55+.05*pow(1.-N.z,3.)); c+=vC.rgb*heat; o=vec4(c*a*air,a); return; }      // drop. heat: it glows
  if(k<4.5){ float sp=heat,cs=cos(sp),sn=sin(sp); vec2 e=q/vec2(max(abs(cs),.16),1.); float m=-9.; for(int i=0;i<5;i++){ float an=(float(i)+.75*h11(sd*3.1+float(i)))*1.2566; m=max(m,dot(e,vec2(cos(an),sin(an)))-(.42+.4*h11(sd*7.7+float(i)*3.))); } a=smoothstep(.06,-.06,m)*vC.a*soft; if(a<.01) discard;
    if(k<3.5){ c*=(vL*(.35+.75*abs(cs))+amb)*(.8+.4*nsl(e*.3+sd,0.)); c+=vL*smoothstep(-.14,-.02,m)*.10; o=vec4(c*a*air,a); }
    else { float gl=pow(abs(cs),40.); vec3 g=vL*(.12+.45*smoothstep(-.22,-.02,m))*c+vL*gl*3.5; a*=.35; o=vec4(g*smoothstep(.06,-.06,m)*soft*vC.a*air,a*.6); } return; }      // 3 chip of tile or stone, 4 glass. heat: how far it has turned
  if(k<5.5){ float big=smoothstep(.45,.9,vS.x); vec2 w=q+(vec2(nsl(q*.21+sd,0.),nsl(q*.21+sd+.5,0.))-.5)*.20; float an=atan(w.y,w.x),n=nsl(vec2(cos(an),sin(an))*.55+sd,0.),n2=nsl(q*.42+sd*.3,0.),m=4.+floor(h11(sd)*3.),p=pow(abs(cos(an*m*.5+sd*9.)),14.),R=.26+mix(.80,.22,big)*p*smoothstep(.15,.7,n)+.24*(n2-.4)+.34*big;
    a=clamp(1.-r/max(R,.05),0.,1.); float t=a*a*(.30+1.5*n2)+exp(-r*r*mix(30.,9.,big))*1.5; o=vec4((mix(c*vec3(1.,.78,.62),vec3(1.,.97,.9),smoothstep(.25,1.,t))*t*heat)*clamp(gap/.10,0.,1.)*air,min(t*.35,.5)*vC.a); return; }      // the star of a muzzle flash, and the round first light of a big blast
  if(k<6.5&&heat<6.){ float y=q.y*.5+.5; vec2 u=vec2(q.x*vS.x,q.y*vS.y); float n1=nsl(u*vec2(.42,.26)+vec2(sd,sd*.7-uTime*.42),0.),n2=nsl(u*vec2(.95,.60)+vec2(sd*.3+(n1-.5)*.2,-uTime*.80),0.),n=n1*.6+n2*.4,w=mix(.62,.80,smoothstep(0.,.25,y))*(1.-.80*pow(y,1.6)); q.x+=(n1-.5)*1.5*y; float e=(1.-abs(q.x)/w)*1.15+(n-.5)*2.6-y*y*.55; a=clamp(e,0.,1.)*smoothstep(0.,.10,y)*smoothstep(1.,.80,y)*(1.-age*age); o=vec4(hot(clamp(a*.86-.06*y,0.,1.))*heat*.20*clamp(gap/.12,0.,1.)*air,a*.5*vC.a); return; }      // a flame that licks up
  if(k<6.5){ float y=q.y*.5+.5,n=nsl(vec2(q.x*.12+sd,y*.32-uTime*3.1+sd*.7),0.)*.6+nsl(vec2(q.x*.33,y*.8-uTime*4.7+sd),0.)*.4,w=mix(.34,.85,sqrt(y))*(1.-pow(y,4.)*.5),e=1.-abs(q.x)/w-(1.-n)*1.05*y-smoothstep(.72,1.,y+(n-.5)*.5); a=clamp(e*1.9,0.,1.); o=vec4(mix(c,vec3(1.),smoothstep(.45,1.,a)*.7)*a*heat*soft*air,a*.25*vC.a); return; }      // a jet of flame out of a barrel, a pipe or a rocket
  if(k<7.5){ a=exp(-r*r*5.)-.0067; a=max(a,0.)+exp(-r*r*60.)*.6; o=vec4(c*heat*a*vC.a*clamp(gap/(vS.x*.5+.02),0.,1.)*air,0.); return; }
  if(k<8.5){ float n=nsl(q*.21+sd,0.),x=(r-.84+(n-.5)*.10)/.10; a=exp(-x*x)*(1.-smoothstep(.93,1.,r))*vC.a; vec3 g=c*heat*a; c*=vL+amb; o=vec4((c*a*step(heat,.001)+g)*air,heat>.001?0.:a*.8); return; }      // 8 a ring on a surface: ripples, or a shock wave
  if(k<9.5){ float n=nsl(vec2(q.y*vS.y*.020+sd,age*.25+sd),0.)-.5,m=nsl(vec2(q.y*vS.y*.09+sd*2.,age*.6),0.),x=q.x+n*2.6*age; a=lines(x,.26+.25*age)*smoothstep(1.,.92,abs(q.y))*(.35+1.1*m)*vC.a*soft; o=vec4(c*(vL+amb)*a*air,a); return; }      // 9 a thread of smoke
  if(k<10.5){ float e=max(abs(q.y)*(vS.y+vS.x)-vS.y,0.)/vS.x,x=sqrt(q.x*q.x+e*e),core=lines(x,.085),glow=max(lines(x,.40)-.002,0.)*.10; a=soft*vC.a; o=vec4((mix(c,vec3(1.),core*.8)*core*heat+c*glow*heat)*air*a,0.); return; }      // 10 a piece of lightning
  { float x=q.x; a=smoothstep(1.,.85,abs(x))*vC.a*soft; float s=sqrt(max(1.-x*x,0.)); c=c*(vL*(.25+.6*s)+amb)+vL*vec3(1.,.8,.45)*(lines(x-.35,.14)+.4*lines(x+.6,.1))*.8; o=vec4(c*a*air,a); }      // 11 a brass case
}
void main(){ sprite(); oR=vec4(0.,0.,0.,clamp(max(o.a,lum(o.rgb)*.6)*1.5,0.,vK.x<.5&&vK.w<.05?.34:1.)); }
)GLSL";

static const char *VS_MARK = R"GLSL(
layout(location=0) in vec4 aP; layout(location=1) in vec4 aN; layout(location=2) in vec4 aU; layout(location=3) in vec4 aC; layout(location=4) in vec4 aT;      // middle, radius | normal, half depth | its own right, kind | colour, seed | age, strength, stretch
uniform mat4 uVP; flat out vec4 vP,vN,vU,vC,vT; flat out vec3 vW;
void main(){ int b=0x287a>>gl_VertexID&1,g=0x02af>>gl_VertexID&1,h=0x31e3>>gl_VertexID&1; vec3 c=vec3(b,g,h)*2.-1.; vP=aP; vN=aN; vU=aU; vC=aC; vT=aT; vW=cross(aN.xyz,aU.xyz); gl_Position=uVP*vec4(aP.xyz+aU.xyz*c.x*aP.w+vW*c.y*aP.w+aN.xyz*c.z*aN.w,1.); }
)GLSL";
// Two colours leave the shader: light to add, and how much of what is there shows through. So blood stains a tile and still shows its joints.
static const char *FS_MARK = R"GLSL(
flat in vec4 vP,vN,vU,vC,vT; flat in vec3 vW; layout(location=0,index=0) out vec4 o; layout(location=0,index=1) out vec4 through; uniform sampler2D uDepth; uniform mat4 uP; uniform vec3 uFwd,uRight,uUp;
float gFoot=0.;      // metres a pixel covers here
float ns(vec2 p){ return texture(uNoise,p).r; }
vec4 dots(vec2 m,float cell,float s,float most){ vec2 g=m/cell,i=floor(g),h=h22(i+s*17.); vec2 d=(fract(g)-.5-(h-.5)*.42)*cell; float r=cell*.27*h.x*h.y*1.6*smoothstep(1.6,4.,cell/max(gFoot,1e-5)); return vec4(d,max(r*step(h21(i+s*5.3),most),1e-5),h.y); }      // loose drops, at most one to a cell: xy from its middle, its radius
float splash(vec2 q,float S,float s,float wall,float age){ vec2 w=vec2(ns(q*.23+s*vec2(.37,.71)),ns(q*.23+s*vec2(.71,.13)+.5))-.5; vec2 k=q+w*.34; float r=length(k); vec2 dir=k/max(r,1e-3); float n=ns(q*.62+s*vec2(.71,.13)),sp=ns(dir*.27+s*vec2(.23,.57)),sq=ns(dir*.62+r*.10+s);
  float R=.34+.62*(sp-.42)+.52*pow(smoothstep(.55,.88,sq),1.4)*(.4+.6*n)+.22*(n-.5); float f=smoothstep(R+.015,R-.11,r)*(.50+.95*n);
  for(int j=0;j<3;j++){ float a=6.283*h11(s*2.7+float(j)*3.1),l=.30+.34*h11(s*5.1+float(j)),z=(.07+.11*h11(s*1.9+float(j)*7.))*(1.+1.1*(n-.5)); vec2 o=vec2(cos(a),sin(a)),e=q-o*l; e=vec2(dot(e,o)*.62,dot(e,vec2(-o.y,o.x))); f=max(f,smoothstep(z,z*.6,length(e))*(.6+.6*n)); }
  vec2 m=q*S; for(int j=0;j<3;j++){ float cs=j==0?.085:j==1?.041:.018; vec4 d=dots(m,cs,s+float(j)*3.7,mix(.90,.0,smoothstep(.25,1.02,length(q)+.5*(sp-.5)))); vec2 e=vec2(dot(d.xy,dir),dot(d.xy,vec2(-dir.y,dir.x))); e.x*=mix(1.,.40,smoothstep(.25,.8,r)); f=max(f,smoothstep(d.z,d.z*.45,length(e))*(.5+.5*d.w)); }
  if(wall>.5){ float cw=.052,x=m.x+.012*(ns(vec2(m.y*.7,s))-.5)*3.,i=floor(x/cw),h=h11(i*1.7+s*9.),g=h11(i*3.1+s*5.); if(h>.36&&abs((i+.5)*cw)<S*.46){ float y0=(.05-.25*g)*S,L=(.16+.95*g*g)*S*1.12*(1.-exp(-age*(.25+.9*h))),cx=(i+.5+.5*(g-.5))*cw,w=.0024+.0052*h*h,dy=y0-m.y,t=clamp(dy/max(L,.001),0.,1.); w*=mix(1.25,.8,t); vec2 e=vec2(m.x-cx+.006*(ns(vec2(m.y*.9+i,s))-.5),m.y-(y0-L)); float run=smoothstep(w,w*.4,abs(e.x))*step(0.,dy)*step(dy,L)*.75; run=max(run,smoothstep(w*2.1,w*.6,length(e*vec2(1.,.62)))); f=max(f,run*smoothstep(0.,.03,L)); } }      // runs down a wall, each with a bead at its end
  return f; }
void main(){ float z=uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy),0).r*2.-1.+uP[2][2]); vec2 sc=gl_FragCoord.xy/uRes*2.-1.; vec3 p=uCam+(uFwd+uRight*sc.x+uUp*sc.y)*z,l=p-vP.xyz; float h=dot(l,vN.xyz)/vN.w; vec2 q=vec2(dot(l,vU.xyz),dot(l,vW))/vP.w; vec3 dx=dFdx(p),dy=dFdy(p); if(abs(h)>1.||max(abs(q.x),abs(q.y))>1.) discard; gFoot=.5*(length(dx)+length(dy));
  float k=vU.w,s=vC.w,age=vT.x,S=vP.w,r=length(q),show=vT.y*(1.-smoothstep(.55,1.,abs(h))),f=0.,rough=.7,gloss=0.,cover=0.,lift=.0015; vec3 N=vN.xyz,V=normalize(uCam-p),alb=vC.rgb,T=vec3(1.),emi=vec3(0.); bool wall=abs(N.y)<.6;
  if(k<.5){ vec2 d=q/max(r,1e-3); float n=ns(d*.45+s),n2=ns(q*.5+s),R=.34+.42*(n-.35)+.16*(n2-.5),hole=smoothstep(.17,.12,r+(n2-.5)*.10); float rim=smoothstep(R+.03,R-.03,r)*(1.-hole);
    float cr=0.; for(int i=0;i<3;i++){ float a=6.283*h11(s*3.3+float(i)*1.7); vec2 u=vec2(cos(a),sin(a)); float x=dot(q,vec2(-u.y,u.x))+(ns(q*.6+s+float(i))-.5)*.16*r,y=dot(q,u); cr=max(cr,smoothstep(.022,.004,abs(x))*step(.1,y)*smoothstep(.55+.4*h11(s+float(i)*7.),.3,y)); }
    cover=rim*.92; alb*=.62*(.72+.5*n2); f=-smoothstep(.10,R+.05,r)*rim; lift=S*.5; T=vec3((1.-cover)*(1.-hole*.97)*(1.-.75*cr*(1.-rim)));  cover*=1.-hole; rough=.9; T*=1.-.35*smoothstep(R+.5,R,r)*(1.-rim); }      // 0 a hole with a chipped rim and hair cracks
  else if(k<1.5){ float a=atan(q.y,q.x)/6.2832+.5,cr=0.; for(int j=0;j<2;j++){ float m=j==0?7.:13.,x=a*m+s*3.+(ns(vec2(r*.38+s,float(j)*.3+s*.7))-.5)*.75,i=floor(x); i=mod(i,m); float L=.35+.65*h11(i*2.3+s*7.+float(j)*11.),w=mix(.030,.007,r/L),e=abs(fract(x)-.5)*r*6.2832/m; cr=max(cr,smoothstep(w,w*.35,e)*smoothstep(L,L*.8,r)*(j==0?1.:.7)); }
    for(int j=0;j<2;j++){ float R=(j==0?.30:.58)+.12*(ns(q*.35+s)-.5),e=abs(r-R); cr=max(cr,smoothstep(.014,.004,e)*step(.45,h11(floor(a*9.+s*5.)+float(j)*5.+s))*.8); } float dust=smoothstep(.22,.05,r+(ns(q+s)-.5)*.2); T=vec3((1.-.85*cr)*(1.-.45*dust)); cover=dust*.4; alb=vec3(.62,.60,.55); }      // 1 cracks that run out from a blow
  else if(k<2.5||(k>6.5&&k<7.5)){ if(k>6.5){ vec2 m=q*S; for(int j=0;j<2;j++){ vec4 d=dots(m,j==0?.060:.026,s+float(j)*3.,mix(.85,.05,r)); f=max(f,smoothstep(d.z,d.z*.45,length(d.xy))); } float c=.30+.12*(ns(q*.5+s)-.5); f=max(f,smoothstep(c,c-.16,length(q*vec2(1.,.75)))); } else { vec2 e=q*1.18; if(wall) e.y-=.34; f=splash(e,S*1.0,s,wall?1.:0.,age); }
    float dry=smoothstep(8.,55.,age); gloss=smoothstep(.15,.7,f)*mix(1.,.12,dry); T=exp(-f*vec3(1.1,6.5,7.)*mix(1.,1.3,dry)); cover=smoothstep(.10,.95,f)*.80; T*=1.-cover*.85; alb=mix(vec3(.27,.004,.003),vec3(.085,.010,.007),dry)*(1.25-.72*min(f,1.2)); rough=mix(.15,.6,dry); lift=.0045; }      // 2 thrown blood, 7 a few drops of it
  else if(k<3.5){ vec2 d=q/max(r,1e-3); float g=1.-exp(-age*.33),n=ns(q*S*.55+s*vec2(.3,.7)),e=ns(d*.33+s),R=.22+.66*g*(.60+.62*e)+.12*(n-.5); f=smoothstep(R,R-.07,r)*(1.+.6*smoothstep(R,0.,r)); vec4 b=dots(q*S,.06,s,mix(.7,0.,r)); f=max(f,smoothstep(b.z,b.z*.45,length(b.xy))*.7);
    float dry=smoothstep(25.,90.,age); gloss=smoothstep(.2,.9,f)*mix(1.4,.4,dry); T=exp(-f*vec3(1.7,8.,9.)); cover=smoothstep(.15,.9,f)*.88; T*=1.-cover*.9; alb=mix(vec3(.115,.002,.0015),vec3(.032,.004,.003),max(dry,.6*smoothstep(.6,1.4,f))); rough=.085; lift=.0050; f=min(f,1.)+.05*ns(q*S*1.3+s); }      // 3 a pool that spreads
  else if(k<4.5){ vec2 d=q/max(r,1e-3); float n=ns(q*.42+s),n2=ns(q*1.4+s*.7),ry=ns(d*.8+s); f=smoothstep(1.,.12,r*1.05+(n-.5)*.62+(n2-.5)*.22+(ry-.5)*.50); T=vec3(1.-.93*f); cover=f*.25; alb=vec3(.045,.040,.036)*(.6+n2); rough=.95; float em=smoothstep(.60,.86,ns(q*S*1.1+s)+.25*(n2-.5))*smoothstep(.3,.9,f)*exp(-age*.50)*(.6+.4*sin(uTime*7.+n*40.)); emi=vec3(2.4,.42,.03)*em; }      // 4 soot, with a glow in it at first
  else if(k<5.5){ float n=ns(q*.40+s),n2=ns(q*S*1.6+s+uTime*.03),R=.70*(1.-exp(-age*1.6))+.5*(n-.5)+.45*(n2-.5); f=smoothstep(R,R-.16,r); float live=exp(-age*.16)*vT.y; vec4 b=dots(q*S+vec2(0.),.034,floor(uTime*5.)*.37+s,.6); float bub=smoothstep(.0035,.0,abs(length(b.xy)-b.z))*f; T=mix(vec3(1.),vec3(.16,.17,.05),f*.9); cover=f*.55; alb=mix(vec3(.07,.075,.03),vec3(.09,.20,.012),live)*(.5+n2); gloss=f*live; rough=.12; lift=.003; emi=vec3(.03,.30,.006)*f*live*(.10+4.*n2*n2*n2)+vec3(.30,.9,.08)*bub*live*.5+vec3(.07,.52,.01)*live*.5*f*smoothstep(.14,.0,abs(r-R+.09)); }      // 5 acid that eats its way in
  else if(k<6.5){ float n=ns(q*.4+s); f=smoothstep(.95,.45,r+(n-.5)*.7)*exp(-age*.05); T=vec3(1.-.42*f); gloss=f*.7; rough=.12; lift=.002; }      // 6 a damp patch
  else { float n=ns(q*.7+s); f=smoothstep(.55,.0,r); cover=smoothstep(.62,.50,r+(n-.5)*.15)*.8; alb=vec3(.30,.29,.28); T=vec3(1.-cover)*(1.-.5*smoothstep(.95,.5,r)); rough=.35; gloss=cover; lift=-S*.5; }      // 8 a dent in metal
  if(max(max(1.-T.g,cover),gloss)<.004&&dot(emi,vec3(1.))<.004) discard;
  lift*=smoothstep(.012,.003,gFoot); rough=mix(rough,.55,smoothstep(.003,.014,gFoot));
  vec3 A=cross(dy,N),B=cross(N,dx); float dt=dot(dx,A); if(abs(dt)>1e-12){ vec3 g=(dFdx(f)*A+dFdy(f)*B)*sign(dt); g*=min(1.,abs(dt)*1.4/max(length(g)*abs(lift),1e-12)); N=normalize(abs(dt)*N-lift*g); }
  vec3 dl=mix(uPal[9].rgb,uPal[8].rgb,N.y*.5+.5)*.8,sl=vec3(0.); if(cover+gloss>.02) lamps(p,N,V,rough,0.,dl,sl); sl/=1.+.35*max(sl.r,max(sl.g,sl.b)); float air=1.-min(hazeAmt(p),.97);
  vec3 c=alb*dl*cover+sl*gloss*1.4+dl*gloss*.05*pow(1.-clamp(dot(vN.xyz,V),0.,1.),4.)+emi; o=vec4(min(c,vec3(24.))*show*air,1.); through=vec4(mix(vec3(1.),T,show*air),1.); }
)GLSL";
// Dust in the air, placed from its number alone in a box that travels with the eye. Seen where a lamp catches it.
static const char *VS_MOTES = R"GLSL(
uniform mat4 uVP; uniform vec3 uSide,uDrift; out vec2 vQ; flat out vec3 vC;
void main(){ float s=float(gl_InstanceID); vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(11.,5.,11.); float w=.5+h.y; vec3 v=vec3(sin(uTime*.31*w+s),sin(uTime*.23+s*1.7),cos(uTime*.27*w+s*2.3))*.22+vec3(0.,-.05*w*uTime,0.)+uDrift*(.6+.4*h.x);
  vec3 p=uCam+mod(h*B+v-uCam,B)-B*.5,e=p-uCam; float d=length(e); e/=max(d,.01); vec3 r=normalize(uSide-e*dot(uSide,e)),u=cross(r,e); vec3 l=vec3(0.),x=l; lamps(p,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,900.,l,x); float g=l.r+l.g+l.b,ash=step(.93,h.z),sz=mix(.0016,.0050,h.x*h.x*h.x)*(1.+1.6*ash),px=d*1.15/uRes.y,k=1.; if(sz<px*.7){ k=sz/(px*.7); k*=k; sz=px*.7; }
  vC=l*mix(vec3(.30,.29,.27),vec3(.11),ash)*k*smoothstep(5.2,3.5,d)*smoothstep(.25,.7,d)*(.55+.45*sin(uTime*(1.+2.*h.y)+s)); vQ=q; p+=(r*q.x+u*q.y)*sz; gl_Position=g<.02?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }
)GLSL";
static const char *FS_MOTES = R"GLSL(
in vec2 vQ; flat in vec3 vC; out vec4 o; uniform sampler2D uDepth; uniform mat4 uP;
void main(){ if(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy),0).r*2.-1.+uP[2][2])<1./gl_FragCoord.w) discard; float a=smoothstep(1.,.1,length(vQ)); o=vec4(vC*a,0.); }
)GLSL";

struct Bit {  // one particle
  vec3 p, v, c;
  float t, life, s0, s1, a, grav, drag, heat, cool, seed, turn, spin, hitT, look;  // cool: seconds until heat is gone. hitT: seconds until it meets the wall found ahead. look: until the next search
  vec3 hp, hn;
  uint32_t hid;
  uint8_t kind, flags, bounced;
};
struct SpriteV {
  float p[4], d[4];
  uint8_t c[4];
  float k[4];
};
struct MarkV {
  float p[4], n[4], u[4], c[4], t[4];
};
struct Mark {
  vec3 p, n, u, c;
  float size, depth, seed, end;  // end: when it began to fade, 1e9 while it stays
  double born;
  int kind;
  uint32_t on;  // the body it rides on, 0 for the building
  vec3 lp, ln, lu;
  bool used;
};
struct Lamp {
  vec3 p, c;
  float r, t, life;
};
struct Tracer {
  vec3 a, d;
  float len, at, speed, width;
  vec3 c;
};
struct Bolt {
  vec3 pt[12];
  int n;
  float t, life;
  uint32_t seed;
};
struct Later {  // something that happens in a moment: the wall behind him gets its share, a drop lets go of the ceiling
  int what;
  float t;
  vec3 p, n, d;
  float k;
};
struct Source {  // keeps going as long as somebody asks for it
  int what;
  vec3 p, d;
  float k, ttl, age, acc, acc2;
};
struct Spurt {
  int z, joint;
  uint32_t id;
  float t, k, acc;
};
struct Wound {  // what has been seen of each of them
  uint32_t id;
  uint8_t gone;
  bool pool;
};
static Wound wound[ZMAX];
static const int BITS = 6000, MARKS = 700, LAMPS = 14, TRACERS = 40, BOLTS = 10, LATERS = 96, SOURCES = 40, SPURTS = 16;
static Bit bit[BITS];
static int bits = 0;
static Mark mark[MARKS];
static int marked = 0, checked = 0;
static Lamp lampOf[LAMPS];
static Tracer tracer[TRACERS];
static Bolt bolt[BOLTS];
static Later later[LATERS];
static int laters = 0;
static Source source[SOURCES];
static Spurt spurt[SPURTS];
static Rng r{4711};
static double now = 0;
static vec3 wind, drift;
static float lens = 0, blasts = 0, sourT = 9, ambientT = 0;
static vec3 sourP;
static int looks = 0;  // rays left for this tick
static SpriteV sprite[BITS + 2048];
static MarkV markV[MARKS];
static int sprites = 0, markVs = 0;
static Prog pSprite, pMark, pMotes;
static GLuint va[2] = {}, vb[2] = {};

static float many() { return bits < 3200 ? 1.f : bits < 4600 ? .6f : .3f; }  // how much of what is asked for the pool can still take
static int count(float n) {
  n *= many();
  return (int)(n + r.f());
}
static Bit &add(Kind kind, vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, float grav, float drag, int flags = 0) {
  Bit &b = bit[bits < BITS ? bits++ : r.i(BITS)];
  b = Bit();
  b.kind = kind;
  b.p = p;
  b.v = v;
  b.c = c;
  b.life = life;
  b.s0 = s0;
  b.s1 = s1;
  b.a = a;
  b.grav = grav;
  b.drag = drag;
  b.flags = (uint8_t)flags;
  b.seed = r.r(0, 97);
  b.turn = r.r(0, TAU);
  b.hitT = -1;
  b.look = 0;
  b.cool = life;
  return b;
}
static void light(vec3 p, vec3 c, float rad, float life) {
  Lamp *o = &lampOf[0];
  for (Lamp &l : lampOf) {
    if (l.t < l.life && len(l.p - p) < .7f && l.r <= rad * 1.3f) {  // the next shot out of the same barrel
      o = &l;
      break;
    }
    if (l.t >= l.life ? o->t < o->life : o->t < o->life && (l.life - l.t) * len(l.c) < (o->life - o->t) * len(o->c)) o = &l;
  }
  *o = {p, c, rad, 0, life};
}
static void after(int what, float t, vec3 p, vec3 n, vec3 d, float k) {
  if (laters < LATERS) later[laters++] = {what, t, p, n, d, k};
}
static float roofOver(vec3 p) { return trainState() == TR_OPEN && fabsf(p.z - TRACK_Z) < CAR_W * .5f && fabsf(p.x) < 40 ? 2.25f : CEIL_Y; }
static vec3 reflect_(vec3 v, vec3 n) { return v - n * (2 * dot(v, n)); }
static vec3 cone(vec3 d, float wide) { return norm(d + r.dir() * wide); }
static void puff(vec3 p, vec3 v, float s0, float s1, float life, vec3 c, float a, float grav = 0, float drag = 2, float heat = 0, float cool = 1) {
  Bit &b = add(SMOKE, p, v, life, s0, s1, c, a, grav, drag);
  b.heat = heat;
  b.cool = cool;
  b.spin = r.r(-.7f, .7f);
}
static void spark(vec3 p, vec3 v, float life, float s, float heat, vec3 c = {1, .50f, .16f}, float grav = 9, float drag = .5f, int flags = HITS) {
  Bit &b = add(STREAK, p, v, life, s, s * .5f, c, 1, grav, drag, flags);
  b.heat = heat;
}
static void ring(vec3 p, vec3 n, float s0, float s1, float life, vec3 c, float a, float heat) {
  Bit &b = add(RING, p, n, life, s0, s1, c, a, 0, 0);
  b.heat = heat;
}

static void mark_(int kind, vec3 p, vec3 n, float size, vec3 col, vec3 along, bool find = true) {
  uint32_t on = 0;
  phys::Hit h;
  if (find && space.ready()) {  // the surface that is really there
    if (!space.ray(p + n * .06f, -n, .18f, phys::ON_SOLID, h)) return;
    if (h.t > .085f) p = h.p;
    if (h.layer != phys::STATIC) on = h.id;
  }
  if (kind == MK_DOTS || kind == DC_BLOOD)  // plenty here already
    for (int i = 1; i < 24; i++) {
      Mark &o = mark[(marked - i + MARKS * 2) % MARKS];
      if (o.used && o.kind == kind && now - o.born < 1.5 && o.size > size * .8f && len2(o.p - p) < size * size * .06f) return;
    }
  if (kind == MK_DOTS || kind == DC_BLOOD || kind == DC_ACID || kind == DC_SCORCH) {  // no more than a few layers on one spot: the oldest dries away
    Mark *old = nullptr;
    int layers = 0;
    for (Mark &o : mark)
      if (o.used && o.end > now && o.kind == kind && len2(o.p - p) < (o.size + size) * (o.size + size) * .16f && dot(o.n, n) > .7f) {
        layers++;
        if (!old || o.born < old->born) old = &o;
      }
    if (layers >= 5) old->end = (float)now;
  }
  Mark &m = mark[marked];
  marked = (marked + 1) % MARKS;
  m = Mark();
  const bool wall = fabsf(n.y) < .6f;
  if (wall && kind == DC_BLOOD) size *= 1.25f, along = {0, 0, 0};
  vec3 u = len(along) > .01f && !wall ? projPlane(along, n) : vec3{0, 0, 0};
  if (wall)
    u = norm(cross(vec3{0, 1, 0}, n));  // its up is up
  else if (len(u) > .05f)
    u = norm(cross(norm(u), n));
  else {
    const float a = r.r(0, TAU);
    u = norm(projPlane(vec3{cosf(a), 0, sinf(a)}, n));
  }
  if (wall && kind == DC_BLOOD) p = p - cross(n, u) * (size * .28f);
  m.p = p;
  m.n = n;
  m.u = u;
  m.c = col;
  m.size = size;
  m.depth = kind == DC_POOL ? .05f : std::min(.07f, .022f + size * .06f);
  m.seed = r.r(0, 31);
  m.end = 1e9f;
  m.born = now;
  m.kind = kind;
  m.on = on;
  m.used = true;
  if (on) {
    const phys::Body b = space.get(on);
    const quat q = qconj(b.q);
    m.lp = qrot(q, p - b.p);
    m.ln = qrot(q, n);
    m.lu = qrot(q, u);
  }
}

// What a drop, a spark or a shard does when it gets to the wall that was found ahead of it. False: it is used up.
static bool land(Bit &b) {
  const float sp = len(b.v);
  const vec3 n = b.hn;
  if (b.kind == DROP) {
    if (b.flags & SOUR) {
      mark_(DC_ACID, b.hp, n, .05f + b.s0 * 5, {1, 1, 1}, b.v, true);
      if (r.chance(.5f)) puff(b.hp + n * .04f, n * .3f + vec3{0, .4f, 0}, .04f, .28f, r.r(.5f, 1.1f), {.62f, .80f, .50f}, .16f, -.3f);
    } else if (b.flags & WATER) {
      if (n.y > .7f) ring(b.hp + n * .004f, n, .01f, .11f, .45f, {.75f, .8f, .82f}, .35f, 0);
      for (int i = 0; i < 3; i++) add(DROP, b.hp + n * .01f, reflect_(b.v, n) * r.r(.08f, .22f) + r.dir() * .5f, .3f, .0018f, .0015f, {.6f, .66f, .68f}, .7f, 9.8f, .2f);
      if (r.chance(.1f)) mark_(MK_WET, b.hp, n, r.r(.12f, .3f), {1, 1, 1}, {});
    } else if (b.flags & STAINS) {
      const float s = clampf(b.s0 * r.r(3.4f, 6.5f) + sp * .0035f, .018f, .17f);
      mark_(b.s0 > .017f && s > .09f ? (int)DC_BLOOD : (int)MK_DOTS, b.hp, n, s * (b.s0 > .017f ? 1.6f : 1.f), {1, 1, 1}, b.v);
      if (n.y < -.6f && r.chance(.45f)) after(1, r.r(.5f, 1.6f), b.hp + n * .02f, n, {}, r.r(3, 9));
      if (b.s0 > .013f)
        for (int i = 0; i < 3; i++) add(DROP, b.hp + n * .01f, reflect_(b.v, n) * r.r(.05f, .2f) + r.dir() * .6f, .4f, .003f, .002f, b.c, 1, 9.8f, .2f);
    }
    return false;
  }
  if (++b.bounced > 5 || (b.kind == STREAK && sp < .9f)) return false;
  const bool glass = b.kind == GLASS;
  b.p = b.hp + n * (b.kind == STREAK ? .004f : b.s0 * .4f);
  b.v = (reflect_(b.v, n) + r.dir() * (sp * .18f)) * (b.kind == STREAK ? r.r(.35f, .6f) : r.r(.22f, .42f));
  b.spin *= -.6f;
  b.look = 0;
  if (b.kind == STREAK) {
    b.life = std::max(b.life - .12f, b.t + .05f);
    return true;
  }
  if (n.y > .7f && len(b.v) < .75f) {  // it lies there until it is swept up
    b.v = {};
    b.grav = 0;
    b.spin = 0;
    b.flags = RESTS;
    b.turn = r.r(0, TAU);
    b.heat = glass ? r.r(.2f, 1.3f) : r.r(0, .7f);
    b.life = std::min(b.life, b.t + r.r(2, 6));
  }
  return true;
}

static void wash(float k) { lens = std::min(1.f, lens + k); }

static void drops(vec3 p, vec3 d, int n, float v0, float v1, float wide, float s) {
  for (int i = 0; i < n; i++) {
    const float q = r.f();
    Bit &b = add(DROP, p + r.dir() * .03f, cone(d, wide) * lerpM(v0, v1, q * q) + vec3{0, r.r(-.3f, 1.5f), 0}, r.r(.7f, 1.6f), s * r.r(.35f, 1.25f), 0, vec3{.17f, .0055f, .0045f} * r.r(.6f, 1.25f), 1,
                 9.8f, .35f, HITS | STAINS);
    b.s1 = b.s0 * .7f;
    b.look = r.r(0, .02f);
  }
}
static void grit(vec3 p, vec3 n, vec3 col, int m, float s, float v, int kind = CHIP) {
  for (int i = 0; i < m; i++) {
    const float z = s * r.r(.35f, 1) * (r.chance(.15f) ? 1.7f : 1.f);
    Bit &b = add((Kind)kind, p + r.dir() * .03f, cone(n, .75f) * r.r(.25f, 1) * v + vec3{0, r.r(0, 1.4f), 0}, r.r(1.4f, 3.2f), z, z, col * r.r(.7f, 1.15f), 1, 9.8f, .25f, HITS);
    b.spin = r.r(-26, 26);
    b.heat = r.r(0, TAU);
  }
}
static bool toward(vec3 p, vec3 d, float far_, phys::Hit &h) { return space.ready() && space.ray(p, d, far_, phys::ON_SOLID, h); }

static void open() {
  bits = laters = 0;
  for (Mark &m : mark) m = Mark();
  for (Lamp &l : lampOf) l = Lamp();
  for (Tracer &t : tracer) t = Tracer();
  for (Bolt &b : bolt) b = Bolt();
  for (Source &s : source) s = Source();
  for (Spurt &s : spurt) s = Spurt();
  for (Wound &w : wound) w = Wound();
  marked = checked = 0;
  wind = drift = vec3();
  lens = blasts = 0;
  now = 0;
}

static void source_(int what, vec3 p, vec3 d, float k, float ttl) {
  Source *o = nullptr;
  for (Source &s : source) {
    if (s.ttl > 0 && s.what == what && len(s.p - p) < .45f) {
      o = &s;
      break;
    }
    if (s.ttl <= 0 && !o) o = &s;
  }
  if (!o) return;
  if (o->ttl <= 0) *o = Source();
  o->what = what;
  o->p = p;
  o->d = d;
  o->k = k;
  o->ttl = std::max(o->ttl, ttl);
}
static int due(float &acc, float rate, float dt) {
  acc += rate * dt * many();
  const int n = (int)acc;
  acc -= n;
  return n;
}
static void run_(Source &s, float dt) {
  s.ttl -= dt;
  s.age += dt;
  const vec3 up{0, 1, 0};
  if (s.what == 0) {  // steam: a tight, fast root that opens and slows
    const float k = s.k * sat(s.ttl * 5);
    for (int i = due(s.acc, 26 + 20 * s.k, dt); i > 0; i--)
      puff(s.p + s.d * r.r(0, .1f), cone(s.d, .16f) * r.r(4, 9) * (.6f + .4f * k), .035f, r.r(.35f, .85f) * (.6f + .4f * k), r.r(.5f, 1.3f), {.86f, .88f, .88f}, .22f, -.9f, 3.4f);
    for (int i = due(s.acc2, 5, dt); i > 0; i--) puff(s.p + s.d * .7f, cone(s.d, .5f) * 1.1f + up * .5f, .3f, r.r(1, 1.8f), r.r(1.6f, 3.2f), {.80f, .82f, .82f}, .08f, -.25f, 1.2f);
  } else if (s.what == 1) {  // flames
    const float z = s.k;
    for (int i = due(s.acc, 24 + 10 * z, dt); i > 0; i--) {
      const float o = z * .24f;
      if (i % 2) {  // a tongue that licks up and is gone
        const float tall = z * r.r(.34f, .72f);
        Bit &b = add(TONGUE, s.p + vec3{r.r(-o, o), tall * .8f, r.r(-o, o)}, vec3{r.r(-.22f, .22f), 1, r.r(-.22f, .22f)} * tall, r.r(.16f, .34f), z * r.r(.20f, .36f), 0, {1, 1, 1}, 1, 0, 0);
        b.heat = 5;
        continue;
      }
      puff(s.p + vec3{r.r(-o, o), r.r(-.05f, .15f) * z, r.r(-o, o)}, vec3{r.r(-.2f, .2f), r.r(1.1f, 2.3f), r.r(-.2f, .2f)} * sqrtf(z), .10f * z, r.r(.26f, .42f) * z, r.r(.35f, .7f), {.09f, .08f, .07f}, .55f, -1.2f, 1.2f,
           r.r(.8f, 1.05f), .75f);
    }
    for (int i = due(s.acc2, 5 + 4 * z, dt); i > 0; i--) {
      if (r.chance(.5f))
        spark(s.p + vec3{r.r(-.2f, .2f) * z, z * .5f, r.r(-.2f, .2f) * z}, {r.r(-.5f, .5f), r.r(1, 2.6f), r.r(-.5f, .5f)}, r.r(.6f, 1.8f), .0035f, 7, {1, .36f, .07f}, -.6f, .7f, SWIRLS);
      else
        puff(s.p + up * (z * 1.0f), {r.r(-.2f, .2f), r.r(.9f, 1.6f), r.r(-.2f, .2f)}, .2f * z, r.r(.6f, 1.1f) * z, r.r(1.5f, 3), {.05f, .048f, .045f}, .30f, -.4f, .8f);
    }
  } else if (s.what == 2) {  // water
    for (int i = due(s.acc, s.k <= 0 ? 1.6f : 90 * s.k, dt); i > 0; i--) {
      const float z = s.k <= 0 ? .0055f : r.r(.0025f, .007f);
      Bit &b = add(DROP, s.p + r.dir() * .01f, s.k <= 0 ? vec3{} : cone(s.d, .12f) * r.r(2.5f, 4.5f), 1.6f, z, z, {.55f, .62f, .65f}, .75f, 9.8f, .1f, i % 3 == 0 || s.k <= 0 ? HITS | WATER : 0);
      b.look = r.r(0, .03f);
    }
    if (s.k > 0)
      for (int i = due(s.acc2, 8 * s.k, dt); i > 0; i--) puff(s.p + s.d * .3f, cone(s.d, .4f) * 1.5f, .05f, .4f, .8f, {.75f, .78f, .8f}, .07f, 1.5f, 1.5f);
  }
}

static vec3 shotP, shotNow;  // where the muzzle was at the last shot, and where it is drawn now
static const float TAIL = 9;  // how long the streak of a bullet is
static void step(float dt) {
  now += dt;
  looks = 70;
  blasts = std::max(0.f, blasts - dt);
  lens *= 1 - dt * .28f;
  sourT += dt;
  // the train pushes the air of the tunnel ahead of itself
  const TrainState tr = trainState();
  const float blow = run.phase == RIDE ? 0.f : tr == TR_COMING ? 3.2f : tr == TR_GOING ? 2.4f : .16f;
  wind.x += (blow - wind.x) * sat(dt * .8f);
  drift += wind * dt;
  for (Lamp &l : lampOf) l.t += dt;
  for (int i = 0; i < laters;) {
    Later &q = later[i];
    if ((q.t -= dt) > 0) {
      i++;
      continue;
    }
    const Later e = q;
    q = later[--laters];
    if (e.what == 0) {
      mark_(DC_BLOOD, e.p, e.n, e.k, {1, 1, 1}, e.d);
      drops(e.p + e.n * .02f, e.n, count(3 + e.k * 6), .3f, 1.6f, .8f, .005f);
      if (e.n.y < -.6f) after(1, r.r(.4f, 1), e.p + e.n * .02f, e.n, {}, 8);
    } else if (e.what == 1) {  // a drop gathers on the ceiling and falls
      Bit &b = add(DROP, e.p + vec3{r.r(-.05f, .05f), 0, r.r(-.05f, .05f)}, {}, 1.6f, r.r(.006f, .010f), .006f, {.22f, .005f, .004f}, 1, 9.8f, .05f, HITS | STAINS);
      b.look = .1f;
      if (e.k > 1) after(1, r.r(.4f, 1.7f), e.p, e.n, {}, e.k - 1);
    } else if (e.what == 2) {
      mark_(DC_SCORCH, e.p, e.n, e.k, {1, 1, 1}, {});
    } else if (e.what == 3) {  // the ceiling lets go of its dust
      for (int j = 0; j < 2; j++) puff(e.p + r.dir() * .2f, {r.r(-.2f, .2f), r.r(-1.8f, -.6f), r.r(-.2f, .2f)}, .10f, r.r(.5f, 1.1f), r.r(1.4f, 3.4f), {.34f, .325f, .30f}, .24f, .5f, .9f);
      grit(e.p, {0, -1, 0}, {.42f, .40f, .37f}, count(3), .007f, 1);
    }
  }
  for (Tracer &t : tracer)
    if (t.width > 0 && (t.at += t.speed * dt) > t.len + TAIL) t.width = 0;
  for (Bolt &b : bolt) b.t += dt;
  for (Source &s : source)
    if (s.ttl > 0) run_(s, dt);
  for (Spurt &s : spurt) {
    if (s.t <= 0) continue;
    const Zed &z = zed[s.z];
    if (!z.on || z.id != s.id) {
      s.t = 0;
      continue;
    }
    s.t -= dt;
    const vec3 p = z.sk.j[s.joint], c = lerpM(z.sk.j[J_CHEST], z.sk.j[J_PELVIS], s.joint >= J_HIPL ? .8f : .2f);
    const float beat = powf(.5f + .5f * sinf(s.t * 15), 4), k = s.k * sat(s.t * .6f);
    for (int i = due(s.acc, (12 + 150 * beat) * k, dt); i > 0; i--) drops(p, norm(p - c + vec3{0, .15f, 0}), 1, 1 + 2 * beat, 1.5f + 3.2f * beat * k, .22f, .0085f);
    if (beat > .8f && r.chance(dt * 30 * k)) puff(p, norm(p - c) * 1.5f, .04f, .22f, .35f, {.095f, .0045f, .004f}, .42f, 1);
  }
  for (int i = 0; i < ZMAX; i++) {  // whoever loses a part spurts from the stump, whoever lies still for a moment gets his pool
    const Zed &z = zed[i];
    Wound &w = wound[i];
    if (!z.on || w.id != z.id) w = {z.on ? z.id : 0, z.gone, false};
    if (!z.on) continue;
    static const int8_t stump[ZP_N] = {J_NECK, J_CHEST, J_PELVIS, J_SHL, J_SHR, J_HIPL, J_HIPR};
    for (int k = 0; k < ZP_N; k++)
      if (z.gone & ~w.gone & 1 << k) fxSpurt(i, stump[k], k == ZP_HEAD ? 1.6f : 1);
    w.gone = z.gone;
    if (z.dead && !w.pool && z.deadT > .9f) {
      w.pool = true;
      phys::Hit h;
      const vec3 c = lerpM(z.sk.j[J_CHEST], z.sk.j[J_PELVIS], .3f) + vec3{0, .15f, 0};
      if (toward(c, {0, -1, 0}, 1.2f, h) && h.n.y > .8f) mark_(z.kind == Z_SPITTER || z.kind == Z_BURSTER ? DC_ACID : DC_POOL, h.p, h.n, r.r(.40f, .72f) * z.scale * (z.gone ? 1.3f : 1.f), {1, 1, 1}, {});
    }
  }
  if (blow > 1 && r.chance(dt * 9)) {  // the train shakes dust out of the vault
    phys::Hit h;
    if (toward(me.p + vec3{r.r(-13, 13), 1.5f, r.r(-4, 4)}, {0, 1, 0}, 5, h) && h.n.y < -.5f) after(3, .01f, h.p, h.n, {}, 1);
  }
  // fog crawls out of the tunnels, water comes through the vault
  if (run.phase != RIDE && (ambientT -= dt) <= 0) {
    ambientT = .30f;
    const float s = r.chance(.5f) ? 1.f : -1.f, x = s * r.r(PLAT_X - 4, PLAT_X + 9);
    if (fabsf(me.p.x - x) < 45 && bits < 4000) {
      Bit &b = add(SMOKE, {x, BED_Y + r.r(.2f, .9f), r.r(EDGE_Z + .5f, FAR_Z - .5f)}, {-s * r.r(.35f, .9f), .02f, 0}, r.r(7, 12), 1.1f, r.r(1.8f, 2.9f), {.40f, .44f, .44f}, .10f, 0, .05f);
      b.spin = r.r(-.05f, .05f);
    }
    if (r.chance(.5f)) {
      const float d = floorf(me.p.x / 9) * 9 + (r.i(5) - 2) * 9.f + 3.1f;  // always the same few places
      Bit &b = add(DROP, {d, CEIL_Y - .05f, 1.7f + 2.1f * sinf(d * 1.7f)}, {}, 1.6f, .005f, .005f, {.55f, .62f, .65f}, .8f, 9.8f, .05f, HITS | WATER);
      b.look = .15f;
    }
  }
  int n = 0;
  for (int i = 0; i < bits; i++) {
    Bit &b = bit[i];
    if ((b.t += dt) >= b.life) continue;
    if (b.kind == RING) {
      if (n != i) bit[n] = b;
      n++;
      continue;
    }
    const float k = 1 / (1 + b.drag * dt);
    if (b.kind == SMOKE) {
      b.v.x = wind.x + (b.v.x - wind.x) * k;
      b.v.y = b.v.y * k - b.grav * dt;
      b.v.z *= k;
      const float top = CEIL_Y - .12f - b.s1 * .16f;
      if (b.p.y > top && b.v.y > 0 && b.p.y < CEIL_Y) b.v.y *= 1 - sat(dt * 14), b.v.x += cosf(b.seed) * dt * .5f, b.v.z += sinf(b.seed) * dt * .5f;  // it spreads out under the ceiling
    } else {
      b.v = b.v * k;
      b.v.y -= b.grav * dt;
      if (b.kind == CHIP || b.kind == GLASS) b.heat += b.spin * dt;
      if (b.flags & SWIRLS) b.v.x += sinf(b.t * 5 + b.seed) * dt * 3 + wind.x * dt, b.v.z += cosf(b.t * 4.3f + b.seed * 2) * dt * 3;
    }
    b.turn += b.spin * dt * (b.kind == SMOKE ? 1.f : 0.f);
    if (b.flags & HITS) {
      if (b.hitT >= 0) {
        if ((b.hitT -= dt) <= 0) {
          b.hitT = -1;
          if (!land(b)) continue;
        }
      } else if ((b.look -= dt) <= 0 && looks > 0) {
        looks--;
        const float sp = len(b.v), T = .085f;
        phys::Hit h;
        b.look = T;
        if (sp > .02f && space.ready() && space.ray(b.p, b.v / sp, sp * T + .02f, phys::ON_SOLID, h)) b.hitT = h.t / sp, b.hp = h.p, b.hn = h.n;
      }
    }
    if (b.flags & TRAILS) {
      b.look -= dt;
      if ((b.hid += 1) % 3 == 0) puff(b.p, b.v * .08f, .05f, r.r(.16f, .30f), r.r(.5f, 1.2f), {.10f, .095f, .09f}, .42f * (1 - b.t / b.life), -.3f, 1.5f, .75f * sat(1 - b.t * 2.2f), .28f);
    }
    b.p += b.v * dt;
    if (n != i) bit[n] = b;
    n++;
  }
  bits = n;
  for (int i = 0; i < 2; i++) {  // is the wall behind each mark still there
    Mark &m = mark[checked];
    checked = (checked + 1) % MARKS;
    if (!m.used) continue;
    phys::Hit h;
    if (m.on ? !space.has(m.on) : space.ready() && !space.ray(m.p + m.n * .06f, -m.n, .2f, phys::ON_SOLID, h)) m.used = false;
  }
}

static void put(vec3 p, float s, vec3 d, float turn, vec3 c, float a, int kind, float seed, float age, float heat) {
  if (sprites >= (int)(sizeof sprite / sizeof *sprite)) return;
  const float m = std::max(1.f, std::max(c.x, std::max(c.y, c.z)));
  c = c / m;
  SpriteV &v = sprite[sprites++];
  v = {{p.x, p.y, p.z, s}, {d.x, d.y, d.z, turn}, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)}, {(float)kind, seed, age, heat * m}};
}
static void gather(const View &v, float mix) {
  const vec3 fwd = norm(v.at - v.eye);
  const float back = (1 - mix) / 120.f;
  sprites = 0;
  for (int i = 0; i < bits; i++) {
    const Bit &b = bit[i];
    const vec3 p = b.flags & AT_GUN ? b.p + (shotNow - shotP) : b.kind == RING ? b.p : b.p - b.v * back;
    const vec3 e = p - v.eye;
    const float z = dot(e, fwd), age = b.t / b.life;
    float s = b.kind == SMOKE ? lerpM(b.s0, b.s1, 1 - (1 - age) * (1 - age)) : lerpM(b.s0, b.s1, age), a = b.a;
    if (z < -s || (b.kind == SMOKE && z < .17f)) continue;
    vec3 d;
    float turn = b.turn, heat = b.heat;
    switch (b.kind) {
      case SMOKE:
        a *= std::min(1.f, b.t * 18 + .25f) * (1 - age) * (1 + age);
        heat = b.heat * std::max(0.f, 1 - b.t / b.cool);
        if (a < .004f && heat < .02f) continue;
        break;
      case STREAK: {
        const float sp = len(b.v);
        d = b.v * std::min(.5f * .022f, .11f / std::max(sp, .1f)) + vec3{0, .0005f, 0};
        heat *= (1 - age * age);
        break;
      }
      case DROP: {
        const float sp = len(b.v);
        if (sp > 1.2f) d = b.v * std::min(.0060f, .05f / sp) + b.v / sp * s;
        break;
      }
      case CHIP:
      case GLASS:
        if (b.life - b.t < .5f) s *= (b.life - b.t) * 2;
        break;
      case BRASS: d = vec3{cosf(b.heat), sinf(b.heat * .7f) * (b.flags & RESTS ? 0.f : 1.f), sinf(b.heat)} * (s * 2.4f); break;
      case RING: d = b.v; a *= 1 - age; heat *= 1 - age; s = lerpM(b.s0, b.s1, 1 - (1 - age) * (1 - age)); break;
      case FLASH: heat *= b.t < .017f ? 1.f : .38f; break;
      case TONGUE: d = b.v; heat *= 1 - .7f * age; break;
      case GLOW: a *= (1 - age) * (1 - age); break;
      default: break;
    }
    if (b.kind == TONGUE) s = b.s0;
    if (b.kind == WISP) d = b.v, a *= (1 - age) * (1 - age);
    put(p, s, d, turn, b.c, a, b.kind, b.seed, age, heat);
  }
  for (const Tracer &t : tracer)
    if (t.width > 0) {
      const float head = std::min(t.at - t.speed * back, t.len), tail = std::max(0.f, t.at - TAIL);
      if (head - tail < .05f) continue;
      const float wide = std::max(t.width, len(t.a + t.d * lerpM(tail, head, .35f) - v.eye) * .0015f);  // at least a pixel and a half at any distance
      const vec3 m = t.a + t.d * ((head + tail) * .5f), h = t.d * ((head - tail) * .5f);
      put(m, wide, h, 0, t.c, 1, STREAK, 0, 0, 19);
      put(m, wide * 5, h, 0, t.c, 1, STREAK, 0, 0, 1.1f);
    }
  for (const Bolt &b : bolt) {
    if (b.t >= b.life || b.n < 2) continue;
    Rng q(b.seed + (uint32_t)(now * 45) * 131u);
    const float fade = 1 - b.t / b.life, k = fade * q.r(.55f, 1.15f);
    const vec3 blue{.42f, .62f, 1};
    for (int i = 0; i + 1 < b.n; i++) {
      const vec3 A = b.pt[i], B = b.pt[i + 1], ax = B - A;
      const float L = len(ax);
      if (L < .02f) continue;
      const int m = std::max(3, std::min(22, (int)(L * 5)));
      const vec3 dir = ax / L, u = norm(cross(dir, fabsf(dir.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0})), w = cross(dir, u);
      const float swing = std::min(.34f, L * .10f);
      vec3 last = A;
      float ox = 0, oy = 0;
      for (int j = 1; j <= m; j++) {
        const float f = (float)j / m, hold = sqrtf(std::max(0.f, 4 * f * (1 - f)));
        ox = ox * .55f + q.r(-1, 1);
        oy = oy * .55f + q.r(-1, 1);
        const vec3 at = A + ax * f + (u * ox + w * oy) * (swing * .55f * hold);
        put((last + at) * .5f, std::max(.055f, len(at - v.eye) * .013f), (at - last) * .5f, 0, blue, 1, ARC, 0, 0, 15 * k);  // a pixel of it at least, however far
        if (q.chance(.20f)) {  // a side branch that finds nothing
          vec3 c = at, e = norm(at - last + (u * q.r(-1, 1) + w * q.r(-1, 1)) * (L / m * 1.3f));
          for (int n = 0, N = 2 + q.i(4); n < N; n++) {
            const vec3 to = c + (e + q.dir() * .55f) * (L / m * .55f);
            put((c + to) * .5f, std::max(.030f, len(c - v.eye) * .009f), (to - c) * .5f, 0, blue, 1, ARC, 0, 0, 7 * k * (1 - (float)n / N));
            c = to;
          }
        }
        last = at;
      }
      put(B, .42f, {}, 0, blue, 1, GLOW, 0, 0, 2.6f * k);
    }
    put(b.pt[0], .22f, {}, 0, blue, 1, GLOW, 0, 0, 2.f * k);
  }
  // back to front, by counting
  static uint16_t bin[sizeof sprite / sizeof *sprite];
  static SpriteV sorted[sizeof sprite / sizeof *sprite];
  static int at[1025];
  memset(at, 0, sizeof at);
  for (int i = 0; i < sprites; i++) {
    const SpriteV &q = sprite[i];
    const float z = dot(vec3{q.p[0], q.p[1], q.p[2]} - v.eye, fwd);
    bin[i] = (uint16_t)(1023 - std::max(0, std::min(1023, (int)(sqrtf(std::max(z, 0.f)) * 100))));
    at[bin[i] + 1]++;
  }
  for (int i = 0; i < 1024; i++) at[i + 1] += at[i];
  for (int i = 0; i < sprites; i++) sorted[at[bin[i]]++] = sprite[i];
  memcpy(sprite, sorted, sizeof(SpriteV) * sprites);
  markVs = 0;
  for (int i = 0; i < MARKS; i++) {
    Mark &m = mark[(marked + i) % MARKS];
    if (!m.used) continue;
    vec3 p = m.p, n = m.n, u = m.u;
    if (m.on) {
      if (!space.has(m.on)) {
        m.used = false;
        continue;
      }
      const phys::Body b = space.get(m.on, mix);
      p = b.p + qrot(b.q, m.lp);
      n = qrot(b.q, m.ln);
      u = qrot(b.q, m.lu);
      m.p = p, m.n = n;
    }
    const vec3 e = p - v.eye;
    const float d = len(e), left = 1 - sat((float)(now - m.end) / .4f);
    if (left <= 0) m.used = false;
    if (!m.used || dot(e, fwd) < -m.size * 1.5f || dot(e, n) > .1f || m.size < d * .0009f || d > 75) continue;
    markV[markVs++] = {{p.x, p.y, p.z, m.size}, {n.x, n.y, n.z, m.depth}, {u.x, u.y, u.z, (float)m.kind}, {m.c.x, m.c.y, m.c.z, m.seed}, {(float)(now - m.born), left, 0, 0}};
  }
}

static void program() {
  if (pSprite.id || !R.part.id) return;
  pMark = makeProg("marks", VS_MARK, FS_MARK, "#define LAMPSHADE\n");
  pSprite = makeProg("sprites", VS_SPRITE, FS_SPRITE, "", true);
  pMotes = makeProg("motes", VS_MOTES, FS_MOTES, "", true);
  glGenVertexArrays(2, va);
  glGenBuffers(2, vb);
  auto layout = [](int i, GLsizei stride, std::initializer_list<std::pair<int, size_t>> at) {  // four floats each, or four bytes where the size says so
    glBindVertexArray(va[i]);
    glBindBuffer(GL_ARRAY_BUFFER, vb[i]);
    int k = 0;
    for (auto &q : at) {
      glEnableVertexAttribArray(k);
      glVertexAttribPointer(k, 4, q.first ? GL_UNSIGNED_BYTE : GL_FLOAT, q.first ? 1 : 0, stride, (void *)q.second);
      glVertexAttribDivisor(k++, 1);
    }
  };
  layout(0, sizeof(SpriteV), {{0, offsetof(SpriteV, p)}, {0, offsetof(SpriteV, d)}, {1, offsetof(SpriteV, c)}, {0, offsetof(SpriteV, k)}});
  layout(1, sizeof(MarkV), {{0, offsetof(MarkV, p)}, {0, offsetof(MarkV, n)}, {0, offsetof(MarkV, u)}, {0, offsetof(MarkV, c)}, {0, offsetof(MarkV, t)}});
}
static bool warming = false;
static void paint(const mat4 &VP, const View &v) {
  if ((!run.on() && !warming) || !pSprite.id) return;
  const float w = (float)R.W, h = (float)R.H, th = tanf(v.fov * .5f);
  const Renderer::Camera cam = R.camera(v);
  const vec3 side = norm(cross(cam.fwd, cam.upv)), top = cross(side, cam.fwd) * th;
  glEnable(GL_BLEND);
  if (markVs) {
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);  // the far side of the box, so that it also works with the eye inside
    R.common(pMark, v.eye, w, h);
    pMark.m("uVP", VP);
    pMark.m("uP", cam.P);
    pMark.v3("uFwd", cam.fwd);
    pMark.v3("uRight", side * (th * w / h));
    pMark.v3("uUp", top);
    glBlendFuncSeparate(GL_ONE, 0x88F9 /* SRC1_COLOR */, GL_ZERO, GL_ONE);
    glBindVertexArray(va[1]);
    glBindBuffer(GL_ARRAY_BUFFER, vb[1]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(MarkV) * markVs, markV, GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 14, markVs);
    glCullFace(GL_BACK);
    glDisable(GL_CULL_FACE);
  }
  R.beside(true);
  glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
  R.common(pMotes, v.eye, w, h);
  pMotes.m("uVP", VP);
  pMotes.m("uP", cam.P);
  pMotes.v3("uSide", side);
  pMotes.v3("uDrift", drift);
  glBindVertexArray(R.emptyVao);
  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, R.lite ? 500 : 1500);
  if (sprites) {
    R.common(pSprite, v.eye, w, h);
    pSprite.m("uVP", VP);
    pSprite.m("uP", cam.P);
    pSprite.v3("uSide", side);
    glBindVertexArray(va[0]);
    glBindBuffer(GL_ARRAY_BUFFER, vb[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(SpriteV) * sprites, sprite, GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, sprites);
  }
  R.beside(false);
  glDisable(GL_BLEND);
  glBindVertexArray(R.emptyVao);
}
}  // namespace fxi

void fxOpen() {
  fxi::open();
  fxi::program();
  R.extra = fxi::paint;
}
void fxWarm(const View *v) {
  using namespace fxi;
  warming = v != nullptr;
  markVs = sprites = 0;
  R.extra = nullptr;
  if (!v) return;
  program();
  R.extra = paint;
  const vec3 p = v->at;
  markV[markVs++] = {{p.x, p.y, p.z, 1}, {1, 0, 0, .5f}, {0, 1, 0, 0}, {.5f, .5f, .5f, 0}, {0, 1, 0, 0}};
  sprite[0] = SpriteV();
  sprite[0].p[0] = p.x, sprite[0].p[1] = p.y, sprite[0].p[2] = p.z, sprite[0].p[3] = .2f;
  sprites = 1;
}
void fxTick(float dt) { fxi::step(dt); }
void fxDraw(MB &, const View &v, float mix) {
  using namespace fxi;
  program();
  for (const Lamp &l : lampOf)
    if (l.t < l.life) {
      const float k = 1 - l.t / l.life;
      R.light(l.p, l.c * (l.life > .2f ? k * k : k), l.r).air = l.life > .2f ? .6f : .12f;
    }
  for (const Bolt &b : bolt)
    if (b.t < b.life && b.n > 1) {
      Rng q(b.seed + (uint32_t)(now * 45) * 7u);
      const float k = (1 - b.t / b.life) * q.r(.5f, 1.2f);
      R.light(b.pt[b.n - 1], vec3{1.3f, 2.1f, 4.4f} * k, 8).air = .3f;
      R.light(lerpM(b.pt[0], b.pt[1], .5f), vec3{.5f, .8f, 1.7f} * k, 6).air = .1f;
    }
  int fires = 0;
  for (const Source &s : source)
    if (s.ttl > 0 && s.what == 1 && fires++ < 6) R.light(s.p + vec3{0, s.k * .6f, 0}, vec3{2.6f, 1.15f, .32f} * (sat(s.ttl * 6) * std::min(1.6f, .5f + s.k * .6f) * (.8f + .2f * sinf((float)now * 23 + s.p.x) * sinf((float)now * 37))), 4 + 3 * s.k);
  gather(v, mix);
}

void fxBlood(vec3 p, vec3 d, float k) {
  if (!run.on()) {  // in the city the station effects are never stepped or drawn; the street has its own particles
    ::HAL::fx.blood(p, d, k);
    return;
  }
  using namespace fxi;
  d = len(d) > .01f ? norm(d) : r.dir();
  k = clampf(k, .1f, 12);
  const float q = sqrtf(k) * 2.2f;  // carmageddon scale: fat cloud, long life, big stains
  const vec3 red{.24f, .016f, .012f};
  for (int i = count(18 + 10 * k); i > 0; i--) {  // the mist cloud that hangs in the air
    const float f = r.f();
    puff(p + d * r.r(0, .5f), cone(d, .9f - .5f * f) * lerpM(.6f, 4.f, f) * q * .35f, r.r(.2f, .45f) * q, lerpM(2.f, .9f, f) * r.r(.8f, 1.4f) * q * .7f, r.r(1.6f, 3.4f) * r.r(.9f, 1.25f), red * r.r(.7f, 1.5f), .82f, 1.2f, 3.f);
  }
  puff(p - d * .1f, -d * 2.2f, .2f, .9f * q, .9f, red * 1.2f, .7f, .8f, 3);
  drops(p, d, count(30 + 24 * k), 3.f, 14.f, .7f, .12f);
  drops(p, -d, count(10 + 7 * k), 2.f, 7.f, 1.3f, .08f);
  drops(p, norm(d + vec3{0, .5f, 0}), count(5 + 4 * k), 2.5f, 9.f, 1.f, .22f);  // lumps
  phys::Hit h;
  for (int i = 0, n = k > 5 ? 5 : k > 2.5f ? 3 : 2; i < n; i++) {  // and the wall behind him
    const vec3 e = i ? cone(d + vec3{0, .1f, 0}, .9f) : cone(d, .3f);
    if (toward(p, e, 2.6f + 1.6f * q, h)) after(0, h.t / 9, h.p, h.n, e, clampf((.5f + .35f * q) * r.r(.7f, 1.35f) * (1.15f - h.t * .13f), .3f, 1.8f));
  }
  if (k > .8f && toward(p, {0, -1, 0}, 3.2f, h)) after(0, .25f, h.p, h.n, d, clampf(.5f * q * r.r(.8f, 1.3f), .4f, 2.2f));
  const float near_ = len(p - me.eye());
  if (near_ < 3.5f) wash((3.5f - near_) * .1f * q);
}
void fxTile(vec3 p, vec3 n, vec3 col, float k) {
  using namespace fxi;
  const vec3 dust = col * .45f + vec3{.36f, .35f, .32f};
  for (int i = count(3 + 2 * k); i > 0; i--)
    puff(p + n * .03f, cone(n, .5f) * r.r(.5f, 4.6f), .04f, r.r(.16f, .42f) * (.7f + .3f * k), r.r(.5f, 1.3f), dust, .42f, .25f, 3.6f);
  puff(p + n * .10f, n * .5f + vec3{0, -.1f, 0}, .10f, r.r(.5f, .85f) * (.7f + .3f * k), r.r(2.2f, 4), dust, .13f, .05f, 1.6f);  // what hangs in the light of the lamps
  grit(p, n, col, count(7 + 6 * k), .013f, 5.5f);
  grit(p, norm(n + vec3{0, .3f, 0}), col, count(1.5f * k), .026f, 3.6f);
  grit(p, n, col * .3f + vec3{.30f, .24f, .18f}, count(5 + 5 * k), .008f, 4);
  if (r.chance(.35f))
    for (int i = count(3); i > 0; i--) spark(p + n * .02f, cone(n, .8f) * r.r(2, 7), r.r(.1f, .3f), .003f, 7);
}
void fxSparks(vec3 p, vec3 n, float k) {
  using namespace fxi;
  for (int i = count(12 + 12 * k); i > 0; i--) {
    const float q = r.f();
    spark(p + n * .015f, cone(n, .85f) * lerpM(1.5f, 10, q * q), r.r(.18f, .75f), r.r(.0022f, .0046f), r.r(8, 16), vec3{1, r.r(.42f, .62f), r.r(.10f, .24f)});
  }
  Bit &b = add(GLOW, p + n * .03f, {}, .07f, .20f, .14f, {1, .66f, .32f}, 1, 0, 0);
  b.heat = 5;
  puff(p + n * .04f, n * .8f, .02f, .22f, r.r(.4f, .9f), {.4f, .4f, .4f}, .14f, -.3f, 3);
  light(p + n * .12f, vec3{2.2f, 1.25f, .5f} * std::min(1.5f, .5f + .5f * k), 2.6f, .07f);
}
void fxGlass(vec3 p, vec3 n, float k) {
  using namespace fxi;
  for (int i = count(12 + 14 * k); i > 0; i--) {
    const float s = r.r(.004f, .013f) * (r.chance(.15f) ? 1.8f : 1.f);
    Bit &b = add(GLASS, p + r.dir() * r.r(0, .10f + .06f * k), cone(n, .8f) * r.r(.4f, 4.2f) + vec3{0, r.r(0, 1), 0}, r.r(1.6f, 5), s, s, {.62f, .82f, .80f}, 1, 9.8f, .2f, HITS);
    b.spin = r.r(-22, 22);
    b.heat = r.r(0, TAU);
    b.look = r.r(0, .04f);
  }
  puff(p, n * .8f, .04f, .35f, .6f, {.7f, .76f, .76f}, .16f, .4f, 3);
}
void fxMuzzle(vec3 p, vec3 d, int arm) {
  using namespace fxi;
  if (arm == AR_BAT || arm == AR_SAW) return;
  struct Look {
    float star, jet, wide, smoke;
    int sparks;
    vec3 c, light;
    float reach;
  };
  static const vec3 warm{1, .60f, .24f};
  const Look l = arm == AR_SMG       ? Look{.14f, .17f, .050f, 1, 2, warm, {1.15f, .70f, .33f}, 6}
                 : arm == AR_SHOTGUN ? Look{.30f, .42f, .13f, 4, 14, warm, {2.9f, 1.7f, .74f}, 10}
                 : arm == AR_RPG     ? Look{.36f, .40f, .20f, 3, 16, {1, .55f, .20f}, {2.7f, 1.5f, .62f}, 12}
                 : arm == AR_RAIL    ? Look{.24f, .22f, .06f, 1, 8, {.45f, .62f, 1}, {1.2f, 1.8f, 3.4f}, 12}
                                     : Look{.17f, .17f, .055f, 1.5f, 3, warm, {1.5f, .90f, .41f}, 7};
  Bit &f = add(FLASH, p + d * (l.star * .25f), {}, .042f, l.star * r.r(.75f, 1.35f), l.star, l.c, 1, 0, 0);
  f.heat = 15, f.flags = AT_GUN, shotP = shotNow = p;
  Bit &j = add(TONGUE, p + d * l.jet, d * (l.jet * r.r(.8f, 1.15f)), .036f, l.wide, l.wide, l.c, 1, 0, 0);
  j.heat = 13, j.flags = AT_GUN;
  for (int i = arm == AR_RAIL ? 0 : r.i(4); i > 0; i--) {  // now and then a tongue to the side, no two shots alike
    const vec3 e = cone(d, .85f);
    const float q = l.jet * r.r(.35f, .75f);
    Bit &t = add(TONGUE, p + e * q, e * q, .030f, l.wide * .7f, l.wide * .7f, l.c, 1, 0, 0);
    t.heat = 10, t.flags = AT_GUN;
  }
  Bit &g = add(GLOW, p + d * .06f, {}, .055f, l.star * 2.6f, l.star * 2.2f, l.c, 1, 0, 0);
  g.heat = .6f, g.flags = AT_GUN;
  for (int i = count(l.smoke); i > 0; i--)
    puff(p + d * r.r(.02f, .3f), cone(d, .16f) * r.r(.6f, 3.6f) + vec3{0, .15f, 0}, .018f, r.r(.10f, .24f) * (l.smoke > 3 ? 1.8f : 1.f), r.r(.45f, 1.3f), {.56f, .56f, .55f}, .15f, -.22f, 3.4f);
  for (int i = count((float)l.sparks); i > 0; i--) spark(p + d * .05f, cone(d, .22f) * r.r(6, 18), r.r(.05f, .2f), .0024f, 9, arm == AR_RAIL ? vec3{.5f, .7f, 1} : vec3{1, .55f, .2f});
  if (arm == AR_RPG)
    for (int i = count(12); i > 0; i--) puff(p - d * 2.1f, cone(-d, .3f) * r.r(2, 12), .10f, r.r(.5f, 1.2f), r.r(.8f, 2.2f), {.60f, .59f, .57f}, .26f, -.1f, 3.6f, i < 5 ? .5f : 0.f, .09f);  // behind his back
  light(p + d * .25f, l.light, l.reach, .055f);
}
void fxMuzzleNow(vec3 p) { fxi::shotNow = p; }
void fxTracer(vec3 a, vec3 b, int arm) {
  using namespace fxi;
  if (arm == AR_BAT || arm == AR_SAW) return;
  const float L = len(b - a);
  if (L < .4f) return;
  const vec3 d = (b - a) / L;
  Tracer *t = &tracer[r.i(TRACERS)];
  for (Tracer &q : tracer)
    if (q.width <= 0) {
      t = &q;
      break;
    }
  const bool rail = arm == AR_RAIL, fine = arm == AR_SHOTGUN;
  *t = {a, d, L, 0, rail ? 900.f : clampf(L / .055f, 80, 230), rail ? .016f : fine ? .0060f : .0095f, rail ? vec3{.42f, .62f, 1} : arm == AR_SMG ? vec3{1, .70f, .30f} : vec3{1, .62f, .26f}};  // never so fast that the eye misses it
  if (fine && r.chance(.6f)) return;
  Bit &w = add(WISP, (a + b) * .5f, (b - a) * .5f, rail ? 1.3f : .55f, rail ? .035f : .012f, rail ? .13f : .035f, {.62f, .62f, .62f}, rail ? .5f : .22f, 0, 0, 0);
  w.flags = 0;
}
void fxCasing(vec3 p, vec3 v, int arm) {
  using namespace fxi;
  const float s = arm == AR_SHOTGUN ? .009f : .0048f;
  Bit &b = add(BRASS, p, v, 5, s, s, arm == AR_SHOTGUN ? vec3{.55f, .06f, .04f} : vec3{.80f, .56f, .20f}, 1, 9.8f, .1f, HITS);
  b.spin = r.r(-30, 30);
  puff(p, v * .2f, .01f, .06f, .4f, {.6f, .6f, .6f}, .14f, -.3f, 2);
}
void fxBlast(vec3 p, float R_) {
  using namespace fxi;
  const float z = clampf(R_ / 4, .35f, 2), less = blasts > 0 ? .5f : 1.f;  // several at once share what there is
  blasts = std::min(1.2f, blasts + .35f);
  Bit &g = add(GLOW, p, {}, .10f, R_ * .95f, R_ * .8f, {1, .86f, .62f}, 1, 0, 0);
  g.heat = 22;
  Bit &f = add(FLASH, p, {}, .060f, R_ * .62f, R_ * .7f, {1, .72f, .38f}, 1, 0, 0);
  f.heat = 20;
  light(p + vec3{0, .4f, 0}, {11, 6.2f, 2.7f}, R_ * 5, .13f);
  light(p + vec3{0, 1.1f, 0}, {3.6f, 1.35f, .36f}, R_ * 3, 1.0f);
  for (int i = count(24 * less); i > 0; i--) {  // the ball: white, yellow, red, then its own soot
    const vec3 d = norm(r.dir() + vec3{0, .35f, 0});
    const float q = r.f(), big = r.r(.55f, 1);
    puff(p + d * (.25f * z), d * (lerpM(3.5f, 14, q * q) * z) + vec3{0, r.r(0, 2), 0}, .55f * z, (2.0f - .7f * q) * big * z, r.r(1.8f, 5), vec3{.040f, .036f, .033f} * r.r(.7f, 1.3f), r.r(.8f, 1), -.75f, 4.6f,
         r.r(1.05f, 1.3f), r.r(.45f, 1.05f));
  }
  for (int i = count(9 * less); i > 0; i--)  // the pall that stays under the ceiling
    puff(p + vec3{r.r(-1, 1), r.r(.4f, 1.6f), r.r(-1, 1)} * z, vec3{r.r(-1.4f, 1.4f), r.r(1.2f, 3), r.r(-1.4f, 1.4f)}, .5f * z, r.r(1.3f, 2.1f) * z, r.r(5, 9.5f), vec3{.055f, .050f, .047f} * r.r(.8f, 1.5f), .55f, -.12f, 1.1f, .6f, .4f);
  phys::Hit h;
  if (toward(p + vec3{0, .1f, 0}, {0, -1, 0}, 2.5f, h)) {
    const vec3 q = h.p + vec3{0, .02f, 0};
    ring(q, {0, 1, 0}, .3f, R_ * 1.7f, .24f, {1, .80f, .55f}, .9f, 3.4f);
    after(2, .02f, h.p, h.n, {}, R_ * .42f);
    for (int i = count(26 * less), n = i; i > 0; i--) {  // dust driven along the floor
      const float a = TAU * i / std::max(1, n) + r.r(-.2f, .2f);
      const vec3 d{cosf(a), 0, sinf(a)};
      puff(q + d * .5f + vec3{0, .12f, 0}, d * (r.r(6, 13) * z) + vec3{0, r.r(.1f, .9f), 0}, .18f, r.r(.7f, 1.35f) * z, r.r(1.4f, 3.8f), {.27f, .255f, .23f}, .30f, .05f, 4.2f);
    }
  }
  for (int i = 0; i < 9; i++) {  // the walls near it, and dust off the ceiling
    const vec3 d = i < 6 ? cone({cosf(i * 1.05f), .15f, sinf(i * 1.05f)}, .2f) : cone({0, 1, 0}, .7f);
    if (!toward(p, d, R_ * (i < 6 ? .75f : 1.4f), h)) continue;
    if (i < 7) after(2, .03f, h.p, h.n, {}, R_ * .30f * (1.2f - h.t / R_));
    if (h.n.y < -.5f) after(3, r.r(.08f, .5f), h.p, h.n, {}, 1);
  }
  for (int i = 0; i < (int)(9 * less); i++)
    if (toward(p + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * (R_ * 1.7f), {0, 1, 0}, 6, h)) after(3, r.r(.12f, .9f), h.p, h.n, {}, 1);
  for (int i = count(46 * less); i > 0; i--) {
    const float q = r.f();
    spark(p, norm(r.dir() + vec3{0, .4f, 0}) * lerpM(3, 20, q) * z, r.r(.3f, 1.1f), r.r(.004f, .008f), r.r(9, 18), {1, .5f, .16f}, 8, 1.1f);
  }
  for (int i = count(34 * less); i > 0; i--)  // embers that drift
    spark(p + r.dir() * z, norm(r.dir() + vec3{0, .6f, 0}) * r.r(1, 6), r.r(1.2f, 3.6f), r.r(.003f, .0055f), r.r(5, 9), {1, .34f, .06f}, .35f, 1.7f, SWIRLS | HITS);
  for (int i = count(7 * less); i > 0; i--) {  // lumps that smoke as they fly
    Bit &b = add(CHIP, p, norm(r.dir() + vec3{0, .75f, 0}) * r.r(6, 13) * z, r.r(.7f, 1.3f), r.r(.03f, .06f), .03f, {.10f, .09f, .08f}, 1, 9.8f, .1f, HITS | TRAILS);
    b.spin = r.r(-20, 20);
  }
  grit(p, {0, 1, 0}, {.42f, .40f, .37f}, count(26 * less), .016f, 11 * z);
}
void fxArc(const vec3 *p, int n) {
  using namespace fxi;
  if (n < 2 || !p) return;
  n = std::min(n, 12);
  Bolt *o = &bolt[0];
  bool same = false;
  for (Bolt &b : bolt) {
    if (b.n > 1 && b.t < b.life && len(b.pt[0] - p[0]) < .5f) {
      o = &b;
      same = true;
      break;
    }
    if (b.t >= b.life || b.t / b.life > o->t / std::max(o->life, .01f)) o = &b;
  }
  for (int i = 0; i < n; i++) o->pt[i] = p[i];
  o->n = n;
  o->t = 0;
  o->life = same ? .13f : .20f;
  if (!same) o->seed = r.next();
  for (int i = 1; i < n; i++) {
    if (same && !r.chance(.12f)) continue;
    for (int j = count(same ? 3.f : 8.f); j > 0; j--) spark(p[i] + r.dir() * .03f, norm(r.dir() + vec3{0, .3f, 0}) * r.r(1, 6.5f), r.r(.12f, .5f), .0032f, r.r(8, 15), {.55f, .74f, 1});
    puff(p[i], {0, .5f, 0}, .04f, .30f, r.r(.5f, 1.1f), {.34f, .36f, .40f}, .18f, -.4f, 1.5f);
  }
}
void fxAcid(vec3 p, vec3 d, float k) {
  using namespace fxi;
  const bool same = sourT < .05f && len(p - sourP) < 1.2f;  // a glob on its way calls every tick
  sourT = 0;
  sourP = p;
  d = len(d) > .01f ? norm(d) : vec3{0, 1, 0};
  for (int i = same ? (r.chance(.35f) ? 1 : 0) : count(6 + 9 * k); i > 0; i--) {
    Bit &b = add(DROP, p + r.dir() * .04f, cone(d, .5f) * r.r(.6f, same ? 1.5f : 5.f) + vec3{0, r.r(0, 1.4f), 0}, r.r(.8f, 1.8f), r.r(.006f, .018f), .006f, {.30f, .85f, .10f}, 1, 9.8f, .2f, HITS | SOUR);
    b.heat = .8f;
    b.look = r.r(0, .03f);
  }
  if (same ? r.chance(.3f) : true) puff(p, d * .6f + vec3{0, .3f, 0}, .05f, r.r(.22f, .42f), r.r(.35f, .9f), {.40f, .72f, .22f}, .26f, -.2f, 2.5f);
  if (!same) {
    Bit &b = add(GLOW, p, {}, .30f, .5f, .8f, {.35f, 1, .12f}, 1, 0, 0);
    b.heat = .8f;
    light(p, {.7f, 2.1f, .35f}, 4.5f, .4f);
  }
}
void fxSteam(vec3 p, vec3 d, float k) { fxi::source_(0, p, len(d) > .01f ? norm(d) : vec3{0, 1, 0}, clampf(k, .1f, 4), .3f); }
void fxFire(vec3 p, float size) { fxi::source_(1, p, {0, 1, 0}, clampf(size, .15f, 4), .12f); }
void fxWater(vec3 p, vec3 d, float k) { fxi::source_(2, p, len(d) > .01f ? norm(d) : vec3{0, -1, 0}, clampf(k, 0, 4), .12f); }
void fxTrail(vec3 p, vec3 v) {
  using namespace fxi;
  const vec3 d = len(v) > .01f ? norm(v) : vec3{1, 0, 0};
  const float L = std::min(1.f, len(v) / 120);  // what it flew since the last tick
  for (int i = count(1.5f); i > 0; i--)
    puff(p - d * r.r(.1f, .1f + L), r.dir() * .3f - d * r.r(.5f, 3), .05f, r.r(.28f, .60f), r.r(.9f, 2.6f), vec3{.42f, .41f, .40f} * r.r(.75f, 1.1f), .34f, -.12f, 2.2f, .9f, .06f);
  const float off = len(p - me.eye()), tongue = std::max(.24f, off * .018f), wide = std::max(.055f, off * .0055f);  // to be seen all the way
  Bit &j = add(TONGUE, p - d * (tongue + .04f), -d * tongue, .012f, wide, wide, {1, .60f, .22f}, 1, 0, 0);
  j.heat = 12;
  Bit &g = add(GLOW, p - d * .1f, {}, .012f, std::max(.30f, off * .022f), .30f, {1, .62f, .28f}, 1, 0, 0);
  g.heat = 3.2f;
  if (r.chance(.5f)) spark(p - d * .2f, cone(-d, .3f) * r.r(2, 9), r.r(.15f, .5f), .0035f, 8);
  light(p - d * .3f, {1.5f, .82f, .30f}, 8, .012f);
}
void fxDust(vec3 p, vec3 v, vec3 col, float size, float life) { fxi::puff(p, v, size * .3f, size, life, col, .34f, .05f, 1.4f); }
void fxSpurt(int z, int joint, float k) {
  using namespace fxi;
  if (z < 0 || z >= ZMAX || !zed[z].on || joint < 0 || joint >= J_N) return;
  Spurt *o = &spurt[0];
  for (Spurt &s : spurt)
    if (s.t < o->t) o = &s;
  *o = {z, joint, zed[z].id, r.r(2.2f, 3.6f), clampf(k, .2f, 3), 0};
}
void fxDecal(int what, vec3 p, vec3 n, float size, vec3 col) {
  if (!run.on()) {  // the station's decal shader, and its marks, do not exist on the street
    if (what == DC_BLOOD || what == DC_POOL) ::HAL::fx.bloodMark(p, n, size, what == DC_POOL ? .88f : .66f);
    return;
  }
  if (size > 0 && what >= 0 && what <= DC_ACID && len(n) > .5f) fxi::mark_(what, p, norm(n), size, col, {});
}
// ---- gore: severed limbs, decapitation, guts, car-mangled peds ----
static void goreSever(int i, float dmg, vec3 at, vec3 dv, int by, float speed) {
  if (i < 0 || i >= NPC_N) return;
  auto &n = life.npc[i];
  if (!n.on || n.rag < 0 || n.rag >= RAG_N) return;
  Ragdoll &g = life.rag[n.rag];
  const float pow_ = speed > 0 ? speed : len(dv);
  const float sc = n.look.scale;
  const vec3 dir = norm(dv + vec3{0, .6f, 0});
  const float r = rnd.r(0, 1);
  uint8_t bits = 0;
  if (dmg >= .95f || pow_ >= 14) {
    bits = GB_HEAD | GB_ARML | GB_ARMR | GB_LEGL | GB_LEGR;
  } else if (dmg >= .7f || pow_ >= 10) {
    if (r < .45f) bits = GB_HEAD;
    else if (r < .75f) bits = GB_LEGL | GB_LEGR;
    else if (r < .95f) bits = rnd.r(0, 1) < .5f ? GB_ARML : GB_ARMR;
  } else if (dmg >= .45f || pow_ >= 5) {
    if (r < .5f) bits = rnd.r(0, 1) < .5f ? GB_ARML : GB_ARMR;
    else if (r < .62f) bits = GB_HEAD;
  } else if (r < .3f) {
    bits = rnd.r(0, 1) < .5f ? GB_ARML : GB_ARMR;
  }
  const uint8_t ALL = GB_HEAD | GB_ARML | GB_ARMR | GB_LEGL | GB_LEGR;
  const bool all_ = bits == ALL;
  n.gone |= bits;
  g.vcut |= bits;
  n.gushT = 4 + rnd.r(0, 3);
  const float bk = clampf(3 + dmg * 6 + pow_ * .55f, 3, 12);
  const float gy0 = W.ground(at.x, at.z, at.y + .5f).y;
  if(speed>0)::HAL::fx.impactFan(at,dir,speed,npcHeavy(n.look));
  fxDecal(DC_POOL, vec3{at.x, gy0 + .012f, at.z}, vec3{0, 1, 0}, .55f * sc * sat(bk / 6), vec3{1.3f, .12f, .1f});
  for (int t = 0; t < (all_ ? 7 : 4); t++) fxDecal(DC_BLOOD, vec3{at.x + zscatter(1.0f).x, gy0 + .01f, at.z + zscatter(1.0f).z}, vec3{0, 1, 0}, rnd.r(.16f, .42f) * sc, vec3{1.25f, .1f, .09f});
  fxBlood(at, dir, bk);
  if (pow_ >= 7) {
    fxBlood(at + dir * .35f, dir, bk * .75f);  // the cloud trails the hit
    const float gy = W.ground(at.x, at.z, at.y + .5f).y;
    fxDecal(DC_POOL, vec3{at.x, gy + .012f, at.z}, vec3{0, 1, 0}, .30f * sc * sat(bk / 8));
  }
  if (all_) {  // a car hit is a whole gore cloud, not one neat fountain
    fxBlood(at + vec3{0, .35f, 0} + dir * .2f, norm(dir + vec3{0, .7f, 0}), 10);
    fxBlood(at - dir * .35f, norm(dir + vec3{.5f, .4f, -.4f}), 8);
  }
  noiseAt(bits & GB_HEAD ? SX_HEADSHOT : SX_GIB, at, .8f, rnd.r(.85f, 1.05f));
  noiseAt(SX_SPLAT, at, .5f, rnd.r(.8f, .95f));
  if (g.doll >= 0 && g.doll < Dolls::N && dolls.d[g.doll].on) { dolls.drop(dolls.d[g.doll]); g.doll = -1; }  // verlet takes over: rigid severed chains, no stretched skin
  g.goreKick(bits, at, dv, 1.4f + dmg * 1.4f + std::min(pow_, 20.f) * .22f);
  if (bits & GB_HEAD) {
    zchunk(ZM_BRAIN, g.p[J_HEAD], dir * 3 + zscatter(2) + vec3{0, 1.5f, 0}, .9f * sc);
    zchunk(ZM_JAW, g.p[J_HEAD] + vec3{0, -.05f, 0}, dir * 2 + zscatter(2), .7f * sc);
    zchunk(ZM_EYE, g.p[J_HEAD] + vec3{.03f, .02f, 0}, dir * 4 + zscatter(3), .6f * sc);
    zchunk(ZM_EYE, g.p[J_HEAD] + vec3{-.03f, .02f, 0}, dir * 4 + zscatter(3), .6f * sc);
    for (int t = 0; t < 4; t++) zchunk(t & 1 ? ZM_BONE : ZM_LUMP, g.p[J_NECK] + zscatter(.08f), dir * 2 + zscatter(3) + vec3{0, 1.5f, 0}, rnd.r(.7f, 1.1f) * sc);
    fxBlood(g.p[J_NECK], norm(g.p[J_HEAD] - g.p[J_NECK]) + vec3{0, .5f, 0}, 8);
  }
  if (bits & GB_ARML) {
    zchunk(ZM_LUMP, g.p[J_ELL], dir * 2 + zscatter(2), .8f * sc);
    zchunk(ZM_BONE, g.p[J_ELL], dir * 2 + zscatter(3), .6f * sc);
    fxBlood(g.p[J_SHL], dir, 6);
  }
  if (bits & GB_ARMR) {
    zchunk(ZM_LUMP, g.p[J_ELR], dir * 2 + zscatter(2), .8f * sc);
    zchunk(ZM_BONE, g.p[J_ELR], dir * 2 + zscatter(3), .6f * sc);
    fxBlood(g.p[J_SHR], dir, 6);
  }
  if (bits & GB_LEGL) {
    zchunk(ZM_LUMP, g.p[J_KNL], dir * 2 + zscatter(2), .9f * sc);
    fxBlood(g.p[J_HIPL], dir, 6);
  }
  if (bits & GB_LEGR) {
    zchunk(ZM_LUMP, g.p[J_KNR], dir * 2 + zscatter(2), .9f * sc);
    fxBlood(g.p[J_HIPR], dir, 6);
  }
  if (!bits || all_) {
    vec3 c = g.p[J_CHEST];
    static const int K[] = {ZM_GUT, ZM_RIBS, ZM_LUMP, ZM_GUT, ZM_LUMP, ZM_BONE, ZM_LUMP, ZM_GUT, ZM_RIBS, ZM_LUMP};
    for (int t = 0; t < (all_ ? 18 : 10); t++) zchunk(K[t % 10], c + zscatter(.12f), n.v * rnd.r(.5f, 1.5f) + zscatter(3.5f) + vec3{0, 1.5f, 0}, rnd.r(.8f, 1.3f) * sc);
    fxBlood(c, norm(dir + zscatter(.9f)), all_ ? 9 : 5);
    noiseAt(SX_GIB, c, .7f, .9f);
  }
  if (by == DR_PLAYER) {
    career.kills++;
    const long amount = (long)(20 + dmg * 180 + (bits ? 120 : 0));
    hero.cash = std::min(CASH_LIMIT, hero.cash + amount);
    pop("+ $" + std::to_string(amount), n.p + vec3{0, 1.2f, 0}, 0xff3020);
  }
}
static void goreTick(int i, float dt) {
  if (i < 0 || i >= NPC_N) return;
  auto &n = life.npc[i];
  if (!n.gored || n.hp > 0 || n.rag < 0 || n.rag >= RAG_N) return;
  Ragdoll &g = life.rag[n.rag];
  const float sc = n.look.scale;
  if (n.gushT > 0) {
    n.gushT -= dt;
    n.gushAcc += dt * (14 + len(n.v) * 2);
    int sj = J_CHEST;
    if (n.gone & GB_HEAD) sj = J_NECK;
    else if (n.gone & GB_ARML) sj = J_SHL;
    else if (n.gone & GB_ARMR) sj = J_SHR;
    else if (n.gone & GB_LEGL) sj = J_HIPL;
    else if (n.gone & GB_LEGR) sj = J_HIPR;
    const vec3 sp = g.p[sj];
    const vec3 sd = norm(g.p[sj] - g.p[J_CHEST] + vec3{0, .4f, 0});
    while (n.gushAcc >= 1) {
      n.gushAcc -= 1;
      fxBlood(sp + zscatter(.05f), sd, rnd.r(1.2f, 2.4f));
    }
    if (n.gushT <= 0) n.gushAcc = 0;
  }
  if (!n.pooled && g.settled()) {
    n.pooled = true;
    fxDecal(DC_POOL, g.p[J_PELVIS], {0, 1, 0}, .32f * sc * (n.gone ? 1.15f : 1.f));
    fxDecal(DC_BLOOD, g.p[J_PELVIS], {0, 1, 0}, .22f * sc);
  }
}
void fxWipe(vec3 p, float rad) {
  for (auto &m : fxi::mark)
    if (m.used && len(m.p - p) < rad + m.size * .3f && m.size < rad * 3) m.used = false;
}
float fxLens() { return fxi::lens; }
}  // namespace under
