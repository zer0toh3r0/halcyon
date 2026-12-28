// Rigid pieces are baked into the same Bust as the flexible parts. They
// inherit the crown transform while the eye and jaw keep their own weights.
namespace NeonPortrait {
struct HeadRig {
  MB &m;
  const Look &l;
  const Bust &b;
  Design d;
  int q,n;
  Finish black, satin, brushed, strip, edge, pigment;
  HeadRig(MB &mesh,const Look &look,const Bust &bust)
    :m(mesh),l(look),b(bust),d(l),q(b.q),n(q?24:11) {
    black=S(0x16171b,M_RUBBER,.64f);
    satin=S(0x292a30,M_METAL,.37f,0,.60f);
    brushed=S(d.alloy,M_METAL,d.industrial?.43f:.27f,0,.78f);
    strip=S(d.accent,M_GLOW,.31f,.066f);
    edge=S(lerpM(rgb(0x32353b),d.accent,.35f),M_METAL,.32f,0,.59f);
    pigment=S(d.accent*.77f,M_PLAIN,.39f);
  }
  void hub(vec3 origin,vec3 axis,float diameter,float depth,Finish finish,int count=0) {
    m.st=finish;
    m.cyl(origin,origin+axis*depth,diameter*.5f,diameter*.47f,count?count:n);
  }
  void cord(std::initializer_list<vec3> path,float radius,Finish a) {
    const vec3 *p=path.begin(); m.st=a;
    for(int i=1;i<(int)path.size();++i)
      m.cyl(p[i-1],p[i],radius,radius,q?7:4,false);
  }
  template<class Surface>
  void skin(int w,int h,Finish paint,Surface point) {
    const uint32_t first=(uint32_t)m.out->v.size();
    m.st=paint;
    for(int j=0;j<=h;j++)for(int i=0;i<=w;i++) {
      const float x=float(i)/w,y=float(j)/h;
      const vec3 p=point(x,y),u=point(x+.003f,y)-point(x-.003f,y),
        v=point(x,std::min(1.f,y+.003f))-point(x,std::max(0.f,y-.003f));
      vec3 normal=norm(cross(v,u));
      if(dot(normal,p-vec3{-.01f,.009f,0})<0)normal=-normal;
      m.vert(p,normal,{.32f*x,.18f*y});
    }
    m.grid(first,h,w);
  }
  void cover() {
    // A rain hood built from a tapering horse-shoe, with a folded edge and
    // bonded lining. The face is completely open between the drawstrings.
    const Finish cloth=S(l.hat*.85f,M_GARB,.80f,0,.35f);
    auto clothAt=[&](float x,float t) {
      float e=1.04f-1.04f*smooth(.51f,.752f,t)+.12f*smooth(.32f,.0f,t);
      float a=lerpM(e,TAU-e,x),p=sat((t-.725f)/.275f), drape=.018f*smooth(.38f,.0f,t);
      float fold=smooth(.83f,.52f,t)*(.0038f*sinf(8*a+3*t)+.0023f*sinf(13*a+9*t));
      float radius=(.105f+drape+fold)*(sqrtf(1-p*p)+.005f);
      return vec3{-.016f+1.26f*radius*cosf(a),-.154f+.319f*t+.004f*cosf(5*a)*drape*34,
                  radius*sinf(a)};
    };
    skin(q?56:18,q?30:11,cloth,clothAt);
    if(q)for(float edgeX:{.016f,.984f}) {
      skin(1,38,S(l.hat*.54f,M_GARB,.66f),[&](float x,float t){
        const vec3 p=clothAt(edgeX+.004f*x,t*.723f);
        return p+norm(vec3{p.x+.016f,0,p.z})*.0012f;
      });
    }
    for(int side:{0,1}) {
      auto edgeAt=[&](float v){return clothAt(float(side),v*.752f);};
      vec3 prev=edgeAt(0);
      const int seg=q?24:8;
      for(int i=1;i<=seg;i++){
        vec3 p=edgeAt(float(i)/seg);
        m.st=black;m.cyl(prev,p,.0064f,.0064f,q?8:4,false);
        vec3 delta{.006f,0,(side?-1:1)*.0016f};
        if(q || !(i%3)){
          m.st=(d.crew>=0&&i>seg/3 && i<=seg/2)?strip:edge;
          m.cyl(prev+delta,p+delta,.0014f,.0014f,q?5:3,false);
        }
        prev=p;
      }
    }
  }
  void crown() {
    const int t=d.hat;
    if(!t)return;
    if(t==5){cover();return;}
    const bool beanie=t==1, cap=t==2, bucket=t==3, felt=t==4, service=t==6, hard=t==7, chef=t==8, helm=t==9;
    vec3 dye=l.hat;
    if(helm)dye=lerpM(d.crew==2?rgb(0x14565d):l.top,rgb(0x12141c),.51f);
    if(d.crew==5 && hard)dye=rgb(0x996337);
    if(chef)dye=lerpM(dye,rgb(0xe4ddca),.71f);
    Finish shell=hard||helm?S(dye,M_PLAIN,.39f):S(dye,M_GARB,.78f,0,beanie?.54f:.36f);
    // Precision-turned safety shells have an undercut and a vinyl rain lip.
    // Knits use a broader doubled cuff. The visor is a separate curved bill.
    Ring ring[20];int count=0;
    const float h=hard?.058f:helm?.045f:service?.047f:bucket||felt?.058f:cap?.045f:.039f;
    const float tilt=service?.094f:beanie?.18f:helm?.21f:cap?.107f:.055f;
    auto row=[&](float y,float ax,float az,Finish fin,float x=-.014f){
      ring[count++]={{x,y,0},{ax,tilt*ax,0},{0,0,az},fin.col,fin.mat,fin.rough};
    };
    row(h-.003f,.097f,.081f,black);
    row(h-.003f,.111f,.091f,black);
    row(h,.112f,.092f,beanie||cap?shell:black);
    if(hard || helm) {
      row(h+.006f,.117f,.097f,satin);
      row(h+.010f,.116f,.096f,edge);
      row(h+.012f,.114f,.094f,shell);
      row(.079f,.112f,.093f,shell);
      row(.094f,.108f,.091f,shell);
      row(.111f,.101f,.084f,shell);
      row(.126f,.090f,.074f,shell);
      row(.136f,.079f,.064f,shell);
      row(.145f,.065f,.052f,shell);
      row(.154f,.039f,.028f,shell);
      row(.156f,.008f,.009f,shell);
    } else if(chef) {
      row(.076f,.111f,.092f,shell); row(.094f,.108f,.088f,shell);
      row(.108f,.118f,.100f,shell);row(.146f,.117f,.099f,shell);
      row(.158f,.095f,.089f,shell);row(.161f,.063f,.056f,shell);
    } else if(felt || service || bucket) {
      const float extra=service?.014f:.0f;
      row(h+.0005f,.111f,.092f,service?brushed:black);
      row(h+.006f,.111f,.092f,service?brushed:black);
      row(h+.017f,.111f,.092f,service?brushed:black);
      row(h+.0173f,.110f,.091f,shell);
      row(h+.020f,.110f,.091f,shell);
      row(.093f,.108f+extra*.38f,.089f+extra*.38f,shell,service?-.010f:-.014f);
      row(.116f,.106f+extra,.087f+extra,shell,service?-.003f:-.014f);
      row(.133f,.103f+extra,.083f+extra,shell,service?-.001f:-.014f);
      row(.142f,.098f+extra,.078f+extra,shell,service?.001f:-.014f);
      row(.151f,.087f+extra,.065f+extra,shell,service?.001f:-.014f);
      row(.154f,.066f,.047f,shell);
      row(felt?.141f:.154f,.025f,.022f,shell);
    } else {
      if(beanie) {
        row(.047f,.115f,.094f,shell);
        row(.073f,.115f,.094f,shell);
        row(.078f,.113f,.092f,shell);
        row(.079f,.108f,.088f,black);
        row(.081f,.107f,.087f,shell);
      }
      if(cap){
        row(.049f,.112f,.092f,shell);
        row(.056f,.111f,.091f,shell);
        row(.069f,.110f,.090f,shell);
      }
      row(.090f,.106f,.087f,shell);
      row(.105f,.101f,.083f,shell,beanie?-.020f:-.014f);
      row(.119f,.094f,.077f,shell,beanie?-.025f:-.014f);
      row(.131f,.082f,.067f,shell,beanie?-.026f:-.014f);
      row(.140f,.068f,.055f,shell,beanie?-.027f:-.014f);
      row(.148f,.053f,.044f,shell,beanie?-.027f:-.014f);
      row(.153f,.038f,.032f,shell,beanie?-.026f:-.014f);
      row(.156f,.008f,.007f,shell,beanie?-.029f:-.014f);
    }
    m.st=shell;
    m.loft(ring,count,q?42:16,true,service?.90f:1.f);
    if(cap) {
      // True six-panel construction. Follow the exact loft at each seam,
      // taper the topstitching at the crown, then close with a covered stud.
      auto radial=[&](int i,float a){return ring[i].c+ring[i].a*cosf(a)+ring[i].b*sinf(a);};
      const Finish thread=S(dye*.51f,M_PLAIN,.80f);
      hub({-.014f,.154f,0},{0,1,0},.020f,.005f,thread,12);
      if(q)for(int k=0;k<6;k++){
        float angle=(k+.5f)*TAU/6;
        const vec3 outward{cosf(angle),0,sinf(angle)};
        const uint32_t first=(uint32_t)m.out->v.size();
        for(int i=2;i<count;i++){
          const vec3 p=radial(i,angle);
          const vec3 normal=norm(lerpM(outward,vec3{0,1,0},smooth(.082f,.155f,p.y)));
          m.st=thread;
          vec3 side=cross(normal,radial(std::min(count-1,i+1),angle)-radial(i-1,angle));
          side=norm(side)*.00096f;
          for(int sign:{-1,1})m.vert(p+normal*.00089f+side*float(sign),normal,{0,0});
        }
        m.grid(first,count-3,1);
        float a=k*TAU/6;
        vec3 p=radial(count-6,a),norm_=norm(vec3{cosf(a),.68f,sinf(a)});
        hub(p-norm_*.002f,norm_,.0084f,.0033f,edge,10);
        hub(p+norm_*.0013f,norm_,.0048f,.00065f,black,10);
      }
    }
    if(q && (felt||service||bucket)) {
      // Separate upper piping keeps the metal ribbon's specular highlight
      // from bleeding into alternating triangles of the felt crown.
      skin(42,2,service?edge:black,[&](float u,float v) {
        float a=u*TAU,x=.1115f*cosf(a);
        return vec3{-.014f+x,h+.016f+.0024f*v+tilt*x,.0925f*sinf(a)};
      });
    }
    if(bucket || felt) {
      auto brim=[&](float u,float v) {
        const float a=TAU*u;
        return vec3{-.014f+(.104f+.048f*v)*cosf(a),h+.003f + .010f*cosf(a) - (bucket?.012f:.004f)*v +
                   (felt?.012f:.004f)*sinf(a)*sinf(a)*v,.086f*sinf(a)+.045f*v*sinf(a)};
      };
      skin(q?35:14,q?5:2,shell,brim);
      if(q)skin(35,1,black,[&](float x,float v){ return brim(x,1)+vec3{0,v*-.003f,0}; });
    }
    if(cap || service || hard) {
      const float sign=cap&&l.capBack?-1.f:1.f;
      auto bill=[&](float x,float t){
        const float a=(x-.5f)*(hard?PI:2.70f),c=cosf(a);
        const float r=lerpM(.106f,hard?.150f:cap?.164f:.175f,t);
        return vec3{-.014f+sign*r*c,h+.003f+tilt*sign*.108f*c+
                    .008f*c*c-(cap?.010f:.015f)*t-.006f*t*sinf(a)*sinf(a),(.080f+.016f*t)*sinf(a)};
      };
      skin(n,q?5:2,service?black:shell,bill);
      skin(n,1,service?brushed:edge,[&](float x,float t){return bill(x,1)-vec3{0,.0036f*t,0};});
      if(q)skin(n,2,satin,[&](float x,float t){return bill(x,t)-vec3{0,.0036f,0};});
      if(q && cap)for(float track:{.73f,.86f})
        skin(n,1,S(dye*.48f,M_PLAIN,.81f),[&](float x,float t){
          return bill(x,track+.021f*t)+vec3{0,.00061f,0};
        });
    }
    if(helm || hard) {
      // Raised guide channels run from the visor over the crown.
      for(float z:{-.032f,.032f}){
        cord({{.098f,h+.022f,z},{.083f,.114f,z},{.057f,.138f,z},
              {.016f,.153f,z},{-.049f,.151f,z},{-.086f,.132f,z},{-.115f,.091f,z}},.0048f,shell);
      }
      if(q) {
        for(float s:{-1.f,1.f}){
          vec3 a{.044f,.100f,s*.076f},b_={.007f,.109f,s*.089f};
          cord({a,b_,{-.049f,.108f,s*.086f}},.0033f,black);
          cord({a,b_},.0016f,pigment);
        }
      }
      if(d.job==33 || d.job==45 || d.job==41 || d.crew==5) {
        vec3 fwd{1,0,0},center{.074f,.105f,0};
        hub(center,fwd,.043f,.022f,satin);
        hub(center+fwd*.022f,fwd,.032f,.005f,brushed);
        hub(center+fwd*.027f,fwd,.024f,.002f,S(0xffdbac,M_GLOW,.26f,.11f));
      }
    } else if(service || cap || beanie || chef) {
      float sign=cap&&l.capBack?-1.f:1.f;
      vec3 v=norm(vec3{sign,service?-.10f:.085f,.0f});
      vec3 p={-.014f+(service?.132f:beanie?.118f:chef?.114f:.110f)*sign,
              beanie?.078f:service?.109f:chef?.078f:sign>0?.092f:.071f,.0f};
      hub(p-v*.015f,v,service?.044f:.024f,.015f,service?brushed:black,service?7:n);
      hub(p,v,service?.035f:.019f,.002f,satin,service?7:n);
      if(q) {
        for(int i=0;i<3;i++) {
          const float w=.0044f+i*.0017f;
          vec3 a=p+v*.003f+vec3{0,.0045f*(i-1),0};
          cord({a+vec3{0,0,-w},a+vec3{0,0,w}},.0012f,service?brushed:i?pigment:strip);
        }
      }
    }
  }
  void respirator() {
    if(!d.mask)return;
    const bool dive=d.job==45, weld=d.job==13 || d.crew==5;
    const Finish cover=weld?S(0x64513e,M_METAL,.48f,0,.57f):satin;
    // The gasket extends behind the mandibular corners. Contoured centre
    // and isolated filter wells leave clearance above for the optics.
    float ridge=.016f;
    for(int r=R_NOSE;r<=R_BAG;r++)
      ridge=std::max(ridge,b.grid[gid(r,0)].x-.083f);
    auto shellPoint=[&](float x,float y) {
      float a=(x-.5f)*2.65f;
      float c=cosf(a),r=.091f+.024f*sinf(PI*y)+.010f*y;
      return vec3{r*c-.004f+ridge*smooth(.53f,.93f,y)*smooth(.88f,1.f,c),
                  -.106f+.082f*y+.014f*(1-c)+.024f*smooth(.88f,1,c)*y,
                  (.064f+.015f*sinf(PI*y))*sinf(a)};
    };
    skin(n,q?10:4,cover,shellPoint);
    for(float edgeY:{0.f,1.f})skin(n,2,black,[&](float x,float t){
      return shellPoint(x,edgeY)+vec3{-.003f*t,.005f*t*(edgeY>.5f?1.f:-1.f),0};
    });
    for(float s:{-1.f,1.f}) {
      vec3 axis=norm(vec3{.74f,-.13f,s*.66f}),pt{.071f,-.064f,s*.054f};
      hub(pt,axis,.055f,.018f,black,10);
      hub(pt+axis*.018f,axis,.045f,.004f,brushed,10);
      hub(pt+axis*.022f,axis,.034f,.003f,black,10);
      hub(pt+axis*.025f,axis,.020f,.002f,edge,10);
      cord({pt,{.020f,-.016f,.080f*s},{-.015f,.002f,.083f*s}},.0055f,black);
      if(q)for(float t:{-.005f,.0f,.005f}) {
        vec3 side=cross(axis,{0,1,0})*.007f,ctr=pt+axis*.028f+vec3{0,t,0};
        cord({ctr-side,ctr+side},.0013f,t==0?strip:black);
      }
      if(dive || d.crew==3) {
        cord({pt,{.052f,-.102f,s*.077f},{.012f,-.112f,s*.083f},{-.041f,-.069f,s*.073f}},.010f,black);
      }
    }
    for(int j=-2;j<=2;j++) {
      float v=.501f+.065f*j, half=.119f-.011f*abs(j);
      skin(q?10:4,1,j==1?strip:black,[&](float u,float h){
        return shellPoint(.5f+(2*u-1)*half,v+.042f*h)+vec3{.0018f,0,0};
      });
    }
  }
  void lenses() {
    const Finish smoke=S(lerpM(rgb(0x12161f),d.accent,.095f),M_METAL,.14f,0,.68f);
    if(d.visor) {
      // Swept laminated visor, seam at the central bridge, optical heating
      // elements terminating in temple clips. Shrinks on the racing models.
      float scale=d.industrial || d.role==9?1.f:d.crew==1?.69f:.53f;
      auto lens=[&](float x,float t){
        float a=(x-.5f)*2.64f,co=cosf(a),si=sinf(a),centre=smooth(.82f,1.f,co);
        float y=.015f+.050f*(t-.5f)*scale*(1-.37f*smooth(.68f,1.f,fabsf(si)))+
                .008f*(1-co)+.009f*centre*(1-t);
        float bend=.005f*sinf(t*PI);
        return vec3{(.105f+bend)*co,y,(.090f+bend)*si};
      };
      const int span=q?36:n;
      skin(span,q?9:4,smoke,lens);
      auto project=[&](float x,float t,float raise){
        const vec3 p=lens(x,t);
        return p+norm(vec3{p.x,0,p.z})*raise;
      };
      for(float y:{0.f,1.f}) {
        const float side=y>.5f?1.f:-1.f;
        skin(span,2,satin,[&](float u,float v){
          return project(u,y,.001f-.001f*v)+vec3{0,side*v*.004f,0};
        });
        skin(span,1,edge,[&](float u,float v){
          return project(u,y,-.007f*v)+vec3{0,side*.004f,0};
        });
      }
      skin(span,1,strip,[&](float u,float v){
        return project(.05f+.90f*u,.78f+v*.033f,.0011f);
      });
      for(float s:{-1.f,1.f}){
        vec3 hinge{.034f,.022f,.086f*s},out{0,0,s};
        cord({hinge,{-.010f,.023f,.088f*s}},.008f,satin);
        hub(hinge-out*.006f,out,.024f,.014f,edge,10);
        hub(hinge+out*.008f,out,.015f,.002f,black,10);
        if(q)for(int mark=0;mark<4;mark++) {
          float x=.5f+s*(.252f+.029f*mark);
          skin(2,2,mark==0?strip:brushed,[&](float u,float v){
            return project(x+s*(u*.008f+v*.013f),.19f+v*(.21f-.028f*mark),.0014f);
          });
        }
      }
      return;
    }
    if(d.optics) {
      vec3 axis=norm(vec3{1,0,.108f}),c=b.eye[1]+vec3{.009f,0,.001f};
      const vec3 up{0,1,0},side=cross(axis,up);
      const float w=d.luxury || d.clinical?.035f:.041f;
      // Recessed objective. The luminous power scale wraps only the outside
      // of the barrel. A faceted socket surrounds a polished aspheric lens.
      hub(c-axis*.006f,axis,w*1.09f,.014f,black,12);
      hub(c+axis*.008f,axis,w,.005f,satin,12);
      hub(c+axis*.013f,axis,w*.91f,.003f,brushed);
      hub(c+axis*.016f,axis,w*.85f,.002f,satin);
      hub(c+axis*.018f,axis,w*.66f,.001f,black);
      auto radial=[&](float a){return side*sinf(a)+up*cosf(a);};
      skin(n,q?6:3,smoke,[&](float u,float v){
        return c+axis*(.0191f+.0033f*(1-v*v))+radial(u*TAU)*(w*.291f*v);
      });
      hub(c+axis*.022f,axis,.0074f,.00056f,edge,10);
      hub(c+axis*.02256f,axis,.0031f,.00041f,strip,10);
      vec3 joint=c+side*(w*.46f)+axis*.009f;
      vec3 attach=b.grid[gid(R_UL,29)]+vec3{.001f,.003f,.003f};
      vec3 bend=lerpM(joint,attach,.57f)+vec3{.004f,.003f,.006f};
      cord({joint,bend,attach},.0058f,satin);
      hub(attach-axis*.004f,axis,.014f,.008f,edge,8);
      if(q){
        for(int i=0;i<8;i++)skin(3,1,i<3?strip:i<5?edge:brushed,[&](float u,float v){
          float a=PI*.25f*i+.59f*u;
          return c+axis*.01845f+radial(a)*(w*(.341f+.042f*v));
        });
        hub(c+axis*.02188f+side*.0038f+up*.0034f,axis,.0018f,.0009f,brushed,7);
        cord({joint+axis*.0057f,bend+axis*.0057f},.00086f,pigment);
        if(d.clinical || d.role==1){
          vec3 p=c+vec3{-.008f,.015f,.026f};
          hub(p,axis,.018f,.016f,satin);
          hub(p+axis*.016f,axis,.0115f,.002f,smoke);
          hub(p+axis*.018f,axis,.0058f,.001f,strip);
        }
      }
      return;
    }
    if(!l.glasses || d.crew>=0)return;
    const bool vintage=d.job>=49 && d.job<=54;
    const Finish frame=vintage?brushed:satin;
    // Open frames leave the gaze readable. Slightly upswept, clipped top
    // corners for city staff. Heritage brass frames have a circular wire.
    for(float s:{-1.f,1.f}){
      auto rim=[&](float x,float t) {
        float a=TAU*x,si=sinf(a),co=cosf(a);
        float z=s*(.036f+(.026f+t*.0031f)*(vintage?co:sgn(co)*powf(fabsf(co),.71f)));
        float y=.014f+(vintage?.024f:.018f)*(vintage?si:sgn(si)*powf(fabsf(si),.78f))+
                t*.0025f*si+.003f*co;
        return vec3{.099f-3.08f*z*z,y,z};
      };
      skin(n,2,frame,rim);
      skin(n,1,frame,[&](float x,float y){return rim(x,1)-vec3{.003f*y,0,0};});
      cord({rim(.0f,1),{.056f,.018f,s*.071f},{-.017f,.017f,.080f*s}},.0021f,frame);
      if(!vintage)cord({{.083f,.019f,s*.066f},{.065f,.019f,s*.070f}},.0013f,strip);
    }
    cord({{.098f,.019f,.0095f},{.100f,.023f,0},{.098f,.019f,-.0095f}},.0022f,frame);
  }
#include "underline/Headgear.inc"
  void audio() {
    for(int s:{-1,1}) {
      vec3 axis{0,0,float(s)};
      vec3 ear=b.grid[gid(R_LL-2,s*C_EAR)]+vec3{-.004f,-.004f,.003f*s};
      if(d.headset || d.hat==9) {
        float r=l.phones?.068f:.056f;
        hub(ear,axis,r,.022f,black);
        hub(ear+axis*.022f,axis,r*.85f,.007f,brushed);
        hub(ear+axis*.029f,axis,r*.76f,.005f,satin);
        hub(ear+axis*.034f,axis,r*.50f,.001f,strip);
        hub(ear+axis*.035f,axis,r*.43f,.002f,edge);
        if(q)for(int i=-1;i<=1;i++) {
          const float w=.007f-.002f*abs(i);
          vec3 p=ear+axis*.038f+vec3{0,i*.005f,0};
          cord({p-vec3{w,0,0},p+vec3{w,0,0}},.00135f,black);
        }
        if(s==1 && !l.phones) {
          vec3 end{.065f,-.054f,.048f};
          cord({ear+axis*.017f,{.040f,-.036f,.085f},end},.0032f,satin);
          m.st=black;m.ball(end,{.014f,.007f,.009f},q?10:6,5);
          hub(end,axis,.004f,.010f,strip,6);
        }
      } else if(d.aug && (s>0 || d.aug==2)) {
        const float dia=d.aug==2?.042f:d.luxury?.018f:.030f;
        hub(ear,axis,dia,.009f,satin);
        hub(ear+axis*.009f,axis,dia*.84f,.004f,brushed);
        hub(ear+axis*.013f,axis,dia*.60f,.0016f,black);
        hub(ear+axis*.015f,axis,dia*.35f,.0016f,strip);
        if(d.aug==2) {
          cord({ear+axis*.011f,{-.044f,-.036f,.075f*s},{-.055f,-.044f,.058f*s}},.0054f,satin);
        }
      } else if(d.job==5 || d.job==8 || d.crew==4 || (l.fem && d.variant==0)){
        vec3 p=ear+vec3{-.001f,-.026f,0};
        hub(p,axis,.008f,.007f,brushed);
        if(q && d.role!=11) {
          vec3 a=p+vec3{0,-.026f,.004f*s};
          cord({p,a},.00085f,brushed);
          m.st=edge;m.ball(a,{.0038f,.007f,.0038f},8,5);
        }
      }
    }
  }
};
static void hardware(Bust &b,const Look &l) {
  Mesh a; MB m(&a);
  HeadRig h(m,l,b);
  h.crown(); h.audio(); h.respirator(); h.lenses(); h.raceGear();
  // Hat fabric is stretched over a shell. Keep the existing garment shader
  // grain, but reduce the wrinkle strength appropriate for a loose coat.
  for(auto &v:a.v)if(v.m[0]==M_GARB) {
    v.c[3]=h.d.hat==5?120:40;
    if(h.d.hat!=5){v.uv.x*=.67f;v.uv.y*=.15f;}
  }
  const uint32_t base=(uint32_t)b.v.size();
  b.v.insert(b.v.end(),a.v.begin(),a.v.end());
  b.at.insert(b.at.end(),a.v.size(),(uint16_t)gid(R_CROWN,0));
  b.i.reserve(b.i.size()+a.i.size());
  for(uint32_t x:a.i)b.i.push_back(base+x);
}
} // namespace NeonPortrait
