static const char *FS_DOWN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFirst;
void main(){
  vec2 e=(uFirst>.5?2.:1.75)/vec2(textureSize(uTex,0));
  vec3 s=vec3(0.); float sum=0.;
  for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){
    vec3 c=min(textureLod(uTex,q+e*vec2(x,y),0.).rgb,vec3(48.));
    float w=(x==0?2.:1.)*(y==0?2.:1.);
    if(uFirst>.5){
      // Use the physical scene exposure before adaptation. Saturated red and
      // violet signs have low luminance for their peak, so include both.
      float Y=lum(c)*uExp;
      float P=mix(Y,max(c.r,max(c.g,c.b))*uExp,.42);
      const float threshold=.80, knee=.49;
      float soft=clamp(P-threshold+knee,0.,2.*knee);
      float hot=max(P-threshold,soft*soft/(4.*knee))/max(P,.0001);
      w/=1.+Y*.29;
      c*=.14+.86*hot;
    }
    s+=c*w; sum+=w;
  }
  o=vec4(s/sum,1.);
}
)GLSL";
// All that is smaller goes up in one pass, each through a smooth cubic, and is added to the largest.
static const char *FS_UP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uNrm,uHist;
vec3 up(sampler2D t){ vec2 z=vec2(textureSize(t,0)),p=q*z-.5,f=fract(p),g=f*f,h=g*f,w0=(1.-3.*(f-g)-h)/6.,w1=(4.-6.*g+3.*h)/6.,w3=h/6.,w2=1.-w0-w1-w3,a=w0+w1,b=w2+w3,u=(p-f-.5+w1/a)/z,v=(p-f+1.5+w3/b)/z;
  return (texture(t,u).rgb*a.x+texture(t,vec2(v.x,u.y)).rgb*b.x)*a.y+(texture(t,vec2(u.x,v.y)).rgb*a.x+texture(t,v).rgb*b.x)*b.y; }
uniform float uGlare;
void main(){
  // Favour a tight core. A dim horizontal flare uses adjacent mips of the
  // same highlights on the quarter-size combine, never the main picture.
  vec3 a=up(uTex), b=up(uBloom);
  vec3 flare=.46*a+.36*b+.275*up(uNrm)+.20*up(uHist);
  if(uGlare>0.){
    vec2 dx=vec2(1.6/float(textureSize(uTex,0).x),0.);
    vec3 streak=textureLod(uTex,q+dx,0.).rgb+textureLod(uTex,q-dx,0.).rgb;
    streak+=.52*(textureLod(uBloom,q+2.25*dx,0.).rgb+textureLod(uBloom,q-2.25*dx,0.).rgb);
    streak+=.24*(textureLod(uNrm,q+5.*dx,0.).rgb+textureLod(uNrm,q-5.*dx,0.).rgb);
    flare+=streak*vec3(.070,.073,.082)*smoothstep(.48,2.6,lum(streak)*uExp)*uGlare;
  }
  o=vec4(flare,1.);
}
)GLSL";
static const char *FS_POST = R"GLSL(
in vec2 q; flat in float vEye; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar,uHeadroom,uSharp,uTone,uFilm,uFrame,uClearLens;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth,0); float z=texelFetch(uDepth,clamp(ivec2((u+uJit.xy)*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ return textureLod(uTex,u,0.).rgb; }
vec3 right_,left_,over_,under_;      // the neighbours that keen() has read
float keen(vec2 u,vec3 c){      // contrast adaptive sharpening that cannot overshoot its neighbours: what to multiply c with
  if(uSharp<=0.) return 1.; vec2 e=1./vec2(textureSize(uTex,0)); right_=scene(u+vec2(e.x,0.)),left_=scene(u-vec2(e.x,0.)),over_=scene(u+vec2(0.,e.y)),under_=scene(u-vec2(0.,e.y)); vec4 l=vec4(lum(right_),lum(left_),lum(over_),lum(under_))*uExp; l=l/(1.+l); float m=lum(c)*uExp; m=m/(1.+m); float lo=min(m,min(min(l.x,l.y),min(l.z,l.w))),hi=max(m,max(max(l.x,l.y),max(l.z,l.w)));
  float k=clamp(min(lo,1.-hi)/max(hi,1e-3),0.,1.),w=-uSharp*sqrt(k)*.2,t=(m+(l.x+l.y+l.z+l.w)*w)/(1.+4.*w); t=clamp(t,lo,hi); return clamp((t/max(1.-t,.02))/max(m/max(1.-m,.02),1e-4),.6,1.6); }
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
// Soft filmic shoulder. Near diffuse white the independent colour curves keep
// skin and enamel distinct. Transition to a shared peak-channel gain for hot
// practicals before admitting a small amount of white in extreme highlights.
vec3 film(vec3 x){
  vec3 y=(x*(2.5*x+.033))/(x*(2.5*x+.57)+.14);
  float h=max(x.r,max(x.g,x.b)), top=max(y.r,max(y.g,y.b));
  vec3 chroma=x*(top/max(h,.00001));
  y=mix(y,chroma,.46*smoothstep(.35,3.2,h));
  return mix(y,vec3(top),.21*smoothstep(1.3,13.,h));
}
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec4 mid_=textureLod(uTex,u,0.); vec3 c=mid_.rgb; float way=0.;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=mix(mid_.rgb*keen(u,mid_.rgb),s/w,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else { if(uShut>0.) way=smeared(uTex,u,abs(mid_.a),ign(gl_FragCoord.xy,uFrame),c); if(way<5.) c*=mix(keen(u,mid_.rgb),1.,smoothstep(1.2,5.,way)); }      // what is drawn out has nothing left to sharpen
  if(uClearLens<.5&&way<5.&&uVhs<.01&&uSharp*uFilm>0.){ vec2 ce=(q-.5)*dot(q-.5,q-.5)*.00225*uSharp,p=ce*vec2(textureSize(uTex,0)),n=abs(p); float r,b; if(max(n.x,n.y)<1.){ vec3 m=mid_.rgb,x0=p.x>0.?left_:right_,x1=p.x>0.?right_:left_,y0=p.y>0.?under_:over_,y1=p.y>0.?over_:under_; r=m.r+(x0.r-m.r)*n.x+(y0.r-m.r)*n.y; b=m.b+(x1.b-m.b)*n.x+(y1.b-m.b)*n.y; } else { r=scene(u-ce).r; b=scene(u+ce).b; }
    float dull=1./max(way,1.); c.r*=mix(1.,clamp(r/max(mid_.r,1e-4),.5,2.),dull); c.b*=mix(1.,clamp(b/max(mid_.b,1e-4),.5,2.),dull); }      // a trace of colour at the rim, as any lens has: less than a pixel lies between neighbours that are known. An edge that is drawn out has less of it
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  if(uFilm>0.){
    vec3 bl=textureLod(uBloom,u,0.).rgb*.4055;
    float Y=lum(bl)*uExp;
    c+=bl*(.062+.038*uNight)*(1.+.55*uVhs)*uFilm;
    // A trace of lens contamination appears only over strong moving lights.
    if(uClearLens<.5&&Y>1.1) c+=bl*smoothstep(.48,.82,nsl(q*vec2(uRes.x/uRes.y,1.)*.9,2.)*.6+nsl(q*3.1+.3,1.)*.4)*smoothstep(1.1,7.,Y)*.032*uFilm;
  }
  if(uSunS.z>0.) c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.29*uSunS.z;
  vec3 exposed=c*uExp*vEye*(1.+.16*uVhs);
  exposed=clamp(mix(exposed,vec3(0.),isnan(exposed)),0.,65504.);
  c=pow(uTone>.5?film(exposed):aces(exposed),vec3(1./2.2));
  // Shadow separation, neutral faces and a warm shoulder. Reduce the tint
  // near peak so saturated signage survives the display conversion.
  float l=dot(c,vec3(.299,.587,.114));
  c=mix(vec3(l),c,min(1.,uSat*mix(.98,.70+.266*smoothstep(.02,.43,l),uNight)));
  c=mix(c,c*c*(3.-2.*c),uIndoor>.5?.32:.245);
  vec3 lift=mix(vec3(1.),vec3(.888,1.018,1.088),uNight);
  vec3 balance=mix(lift,vec3(1.),smoothstep(.10,.51,l));
  balance+=vec3(.025,.002,-.046)*smoothstep(.38,.73,l);
  c*=mix(balance,vec3(1.),smoothstep(.73,1.,c));
  vec2 vq=q-.5;
  float edge=dot(vq,vq);
  c*=1.-edge*(.26+.54*edge+.20*uVhs);
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*mix(.003,.009,uFilm*(1.-uClearLens));
  c=clamp(c,0.,1.);
  if(uHeadroom>1.){
    // One bounded multiplier for the graded RGB triplet. Keep the SDR hue
    // and paper white, extending only the shoulder into available headroom.
    float hi=max(max(exposed.r,exposed.g),exposed.b);
    float h=max(hi-.85,0.), extra=uHeadroom-1.;
    h*=h/(h+.55);
    c*=pow(1.+extra*h/(extra+h),1./2.2);
  }
  o=vec4(c*uFade,1.); }
)GLSL";

