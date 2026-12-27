static const char *FS_AIR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform vec3 uRight,uUp,uFwd; uniform vec4 uL[45]; uniform int uN; uniform float uDens,uDust,uShaft,uFrame; uniform sampler2DArrayShadow uShadow;
uniform sampler2D uDim;
uniform vec3 uBakeAt;
uniform sampler2D uTex,uNrm;
uniform float uBounce;
vec3 cameraPoint(vec2 uv,float z) {
  return (uFwd+uRight*(uv.x*2.-1.)+uUp*(uv.y*2.-1.))*z;
}
vec3 indirectDiffuse(float z) {
  if(z>.01 && z<48. && uBounce>0.) {
    ivec2 i=ivec2(gl_FragCoord.xy);
    vec2 g=texelFetch(uNrm,i*2,0).xy;
    if(g.x+g.y<=.0)return vec3(0.);
    vec3 n=octD(g),p=cameraPoint((vec2(i)+.25)/uRes,z);
    vec3 c=vec3(0.);
    float a=ign(gl_FragCoord.xy,max(0.,uFrame))*6.283185;
    vec2 axis=vec2(cos(a),sin(a));
    float size=clamp(uRes.y*1.8/(max(length(uUp),.12)*max(z,.01)),3.,uRes.y*.225);
    float taps=uBounce<.9?7.:12.;
    for(int j=0;j<int(taps);j++){
      axis=mat2(-.73737,.67549,-.67549,-.73737)*axis;
      float h=(float(j)+.63)/taps;
      ivec2 r=i+ivec2(round(axis*(1.5+h*h*size)));
      if(any(lessThan(r,ivec2(0)))||any(greaterThanEqual(r,ivec2(uRes))))continue;
      float s=texelFetch(uZ,r,0).r;
      if(abs(s-z)>5.)continue;
      vec2 uv=(vec2(r)+.25)/uRes;
      vec3 diff=cameraPoint(uv,s)-p;
      float d2=dot(diff,diff);
      if(d2>25.||d2<.0004)continue;
      vec3 dir=diff*inversesqrt(d2);
      float incoming=dot(n,dir)-.045;
      if(incoming<=0.)continue;
      vec2 enc=texelFetch(uNrm,r*2,0).xy;
      if(enc.x+enc.y<=.0)continue;
      float outgoing=max(0.,-dot(octD(enc),dir));
      float blocker=texelFetch(uZ,(i+r)/2,0).r;
      float visible=smoothstep(-.22,-.045,blocker-2.*z*s/max(.01,z+s));
      vec3 L=texelFetch(uTex,2*r,0).rgb;
      c+=L/(1.+lum(L)*uExp*.56)*(visible*incoming*outgoing/(1.+d2*.37));
    }
    vec3 local=texelFetch(uTex,i*2,0).rgb;
    return c*(1.07/taps)*(.25+.75*sqrt(clamp(local*uExp,0.,1.)))*(1.-smoothstep(22.,48.,z));
  }
  return vec3(0.);
}
float wide(float y,float x){ float r=(abs(x)-y)/(abs(x)+y),a=(.1963*r*r-.9817)*r+.7854; return x<0.?PI-a:a; }      // atan(y,x) for y>0, right to a hundredth
float dust(vec3 p){ return nsl(p.xz*.045+vec2(uTime*.004,p.y*.05),1.)*.6+nsl(p.xy*.11+vec2(-uTime*.006,p.z*.07),1.)*.4; }
void main(){ float z=min(texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r,900.); vec3 d=uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.); float k=length(d),D=z*k; d/=k; vec3 s=vec3(0.);
  // Integrate the visible ray only. The finite source and range window
  // keep an oncoming beam continuous when its axis crosses the view ray.
  for(int i=0;i<uN;i++){
    vec4 A=uL[i*3], power=uL[i*3+1];
    vec3 l=A.xyz-uCam;
    float b=dot(l,d), at=clamp(b,0.,D), h2=max(dot(l,l)-b*b,0.)+.19;
    float rr=power.w, miss=h2+(at-b)*(at-b);
    float reach=max(1.-miss*rr*rr*.81,0.);
    if(reach<=0.)continue;
    float h=sqrt(h2), g=max(wide(D*h,h2-(D-b)*b)/h-.022,0.);
    if(A.w>0.){
      // Three weighted slices around the source plane. Do not solve a
      // closest-line intersection: it is ill-conditioned for parallel rays.
      vec3 axis=uL[i*3+2].xyz;
      float cs=dot(axis,d), origin=dot(axis,l);
      vec3 t=clamp(vec3(b)+vec3(-1.35,0.,1.35)*h,0.,D);
      vec3 offs=t-b;
      vec3 angle=(t*cs-origin)*inversesqrt(h2+offs*offs);
      vec3 lit=smoothstep(vec3(A.w-.085),vec3(.997),angle);
      float beam=dot(lit,vec3(.29,.42,.29));
      g*=(.032+beam*1.14)*smoothstep(.42,2.4,length(l));
    }
    g*=reach*reach*smoothstep(.0,.75,D);
    if(g>.005&&uDust>0.)g*=mix(1.,.51+1.06*smoothstep(.19,.8,dust(uCam+d*at)),uDust);
    vec3 flux=power.rgb*g;
    s+=flux/(1.+.117*lum(flux));
  }
  s*=uDens;
  if(uShaft>0.){ float far_=min(D,170.),j=ign(gl_FragCoord.xy,max(uFrame,0.)),lit=0.; for(int i=0;i<20;i++){ float f=(float(i)+j)/20.,t=far_*f*f; vec3 p=uCam+d*t; float v=1.; for(int c=1;c<4;c++){ vec3 w=(uSh[c]*vec4(p,1.)).xyz*.5+.5; vec2 e=abs(w.xy-.5); if(max(e.x,e.y)<.48&&w.z<1.){ v=texture(uShadow,vec4(w.xy,float(c),w.z-.0008)); break; } } lit+=v*f*exp(-max(p.y,0.)*.02); }
    float mu=max(dot(d,uSun),0.); s+=uSunCol*(lit*far_/10.*uShaft*(.03+.50*pow(mu,3.)+2.2*pow(mu,24.))); }
  if(uBakeAt.z>0. && uNight>.01 && D<54.){
    vec3 here=uCam+d*D;
    vec2 uv=(here.xz-uBakeAt.xy)*uBakeAt.z;
    vec2 edge=smoothstep(vec2(0.),vec2(.145),min(uv,1.-uv));
    vec3 rho=sqrt(clamp(texelFetch(uTex,ivec2(gl_FragCoord.xy)*2,0).rgb*uExp,0.,1.));
    s+=min(textureLod(uDim,uv,0.).rgb,vec3(.145))*edge.x*edge.y*uNight*(1.-smoothstep(.85,6.8,abs(here.y)))*(.21+.83*rho);
  }
  s+=indirectDiffuse(z);
  o=vec4(min(s,vec3(6.)),1.); }
)GLSL";
