// The Pit. Geometry is model-space (+X nose) and separates bumpers,
// lids, wheels and frame so a broken car never carries intact trim in air.
#include "vehicles/Models.hpp"

namespace HAL {
CarDef underProfile(int);
namespace UL {
namespace {
constexpr vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
const Finish forge=S(0x443832,M_METAL,.42f,0,.54f), titanium=S(0x68707a,M_METAL,.27f,0,.78f),
  pale=S(0xc5e7ee,M_METAL,.23f,0,.64f), tungsten=S(0x463d38,M_METAL,.28f,0,.77f),
  lens=S(0x9e191d,M_METAL,.17f,0,.23f);
const Finish black=S(0x161a20,M_METAL,.37f,0,.39f),carbon=S(0x262b30,M_METAL,.32f,0,.55f),
  rubber=S(0x1b1b1d,M_RUBBER,.77f),steel=S(0x9ca5ab,M_METAL,.255f,0,.84f),
  silver=S(0xdbdad1,M_METAL,.19f,0,.90f),brass=S(0xd29951,M_METAL,.25f,0,.75f),
  paint=S(0xfafafa,M_CARPAINT,.28f),dark=S(0x10141b,M_RUBBER,.67f),
  lamp=S(0xf3ffff,M_GLOW,.16f,.45f),red=S(0xff2e26,M_GLOW,.21f,.54f);

struct Shop {
  Pen p;
  MB &m;
  int k,option;
  const VehSpec &s;
  bool fine,utility;
  float L,W,H;
  Shop(Mesh &out,int kind,int id,bool detail):p(&out),m(p.m),k(kind),option(id),s(VEH[k]),
    fine(detail),utility(workTruck(k)||coachBus(k)||pickupCab(k)||k==VK_VAN),
    L(s.half.x),W(s.half.z),H(s.cy+s.half.y){}
  void bar(Finish f,vec3 a,vec3 b,float ra,float rb,int n=0){
    m.st=f;m.cyl(a,b,ra,rb,n?n:fine?12:7);
  }
  void cap(Finish f,vec3 a,vec3 h){
    m.st=f;m.ball(a,h,fine?16:9,fine?10:5);
  }
  // Sweep a closed, cambered section along a smooth path. The section
  // is parallel to our two references, never the projected screen.
  template<class Path>
  void foil(Finish f,Path path,vec3 wide,vec3 high,int n=0,float exponent=.68f){
    int steps=n?n:(fine?24:11);
    std::vector<Ring> r(steps+1);
    for(int i=0;i<=steps;i++){
      float t=float(i)/steps;
      vec3 a,b;vec3 pos=path(t,a,b);
      r[i]={pos,wide*a.x,high*b.x,f.col,f.mat,f.rough};
    }
    m.st=f;
    m.loft(r.data(),int(r.size()),fine?12:7,true,exponent);
  }
  template<class Path>
  void hose(Finish f,Path path,float width,float height,vec3 a,vec3 b,int steps=0){
    foil(f,[&](float t,vec3 &u,vec3 &v){u.x=width;v.x=height;return path(t);},a,b,steps,.76f);
  }
  void arch(const BodySkin &sh){
    const CarDef &d=sh.d;
    for(bool rear:{false,true}){
      float cx=rear?s.axR:s.axF,cy=axleOf(k,rear).R;
      bool separate=rear&&d.axR<-L-.02f;
      float radius=std::max(cy+.037f,(separate?cy+.057f:d.ra_(rear))+.002f);
      float ext=std::max(.06f,s.wheelW*.382f);
      for(float sn:{-1.f,1.f}){
        auto patch=[&](float u,float v){
          // A semicircle and two tangent legs, measured at the real
          // front/rear hubs. A broad rolled return goes INTO the shell.
          float ang=clampf(u,0,PI),fall=std::max(0.f,std::max(-u,u-PI));
          // End the leg on the bumper's shoulder. Previous flat ends
          // continued below the bumper on low coupe noses.
          float root=std::min(cy*.84f,std::max(.112f,d.y0+(utility?.068f:.074f)));
          float dy=cy-fall*(cy-root);
          float rad=radius+v*(utility?.078f:.083f);
          float x=cx+cosf(ang)*rad,y=dy+sinf(ang)*rad;
          float width=separate?W*.965f:sh.side(x,y).z;
          // Avoid running onto the bonnet at the crown of the arch.
          if(!separate){
            float top=sh.sh(sh.uOf(x));
            float c=std::max(cy+radius+.008f,top-.009f);
            y=std::min(y,c);
            width=std::max(width,sh.side(x,std::min(y,cy+radius)).z);
          }
          float taper=smooth(.15f,.999f,fall);
          float outward=ext*(1-.937f*taper)*(.98f-.11f*smooth(0.f,.5f,v)-.98f*smooth(.28f,1.02f,v));
          float outer=(separate?width:lerpM(width,W*.998f,.32f*(1-v)*(1-taper)))+outward;
          if(!separate)outer-=.012f*taper;
          return vec3{x,y,sn*outer};
        };
        auto sections=lin(0,PI,fine?46:20);
        const int steps=fine?8:4;
        for(int i=1;i<=steps;i++){sections.insert(sections.begin(),-float(i)/steps);sections.push_back(PI+float(i)/steps);}
        m.st=utility?carbon:paint;
        p.grid(sections,{0,.06f,.16f,.29f,.42f,.56f,.76f,.9f,1},patch,3);
        // Dark return lip shielding the tread. Extends into the original
        // wheel well, joining along exactly the same profile.
        m.st=utility?black:carbon;
        p.grid(sections,{0,.047f,.23f,1.f},[&](float u,float v){
          vec3 a=patch(u,0);
          a.z-=sn*(ext+.05f)*v;
          float b=clampf(u,0,PI),h=.005f*smooth(0,.24f,v);
          return a-(X*cosf(b)+Y*sinf(b))*h;
        });
        // A rolled inner bead, intersecting both arch and return. The
        // narrow reveal also catches streetlight on dark paint.
        if(fine){
          auto bead=k==VK_OBERON?brass:k==VK_CIRRUS?pale:utility?black:titanium;
          hose(bead,[&](float t){
            return patch(t*PI,.042f)+Z*(.001f*sn);
          },.004f,.005f,Z*sn,Y*.78f+X*.22f,42);
          // Air extractors cast into the road-going front shoulders.
          if(!utility && !rear && (k==VK_PRELUDE_R||k==VK_VANTA||k==VK_CIRRUS)){
            for(int j=0;j<4;j++){
              float angle=1.94f+j*.124f;
              auto vane=[&](float t){
                return patch(angle+.069f*t,.16f+t*.47f)+Z*(.002f*sn);
              };
              hose(carbon,vane,.004f,.008f,Z,Y,5);
              hose(k==VK_VANTA?tungsten:silver,[&](float t){return vane(t)+Y*.006f;},.005f,.002f,Z,Y,5);
            }
          }
        }
        if(fine&&utility)for(int j=0;j<=6;j++){
          float a=.12f+(PI-.24f)*j/6.f;
          vec3 v=patch(a,.26f),z=Z*sn;
          bar(steel,v-z*.007f,v+z*.007f,.0095f,.008f,8);
          bar(black,v+z*.006f,v+z*.008f,.0047f,.0047f,6);
        }
      }
    }
  }
  void apron(const BodySkin &sh,bool rear){
    auto &d=sh.d;
    bool separate=rear&&d.axR<-L-.02f;
    float end=rear?-1.f:1.f,ax=rear?s.axR:s.axF;
    float l=separate?W:sh.uOf(ax+end*(d.ra_(rear)+.044f));
    if(rear&&!separate)l=sh.L-l;
    float floor=std::max(.108f,d.y0)+.011f;
    if(separate)floor=std::max(.237f,s.wheelR*.89f);
    auto edge=[&](float t,float h,float extension){
      if(separate)return vec3{-L-.025f-extension+.11f*powf(fabsf(t),8.f),floor+h,t*W*.955f};
      float u=t*l;
      if(rear)u=sh.L-u;
      vec3 a=sh.tub(u,floor+h);
      auto normal=sh.at(sh.n,u);
      return a+vec3{normal.x,0,normal.y}*extension;
    };
    float rise=utility?.063f:.037f;
    auto splitter=[&](float t,float v){
      float x=(t-.5f)*2,h=rise*(.42f+.76f*smooth(.43f,1.f,fabsf(x)));
      return edge(x,h+.014f*cosf(v*PI*2.f),
        (option==1?.040f:.056f)+(.058f+.02f*smooth(.26f,.75f,fabsf(x)))*sinf(v*PI*2.f));
    };
    int rows=fine?64:28;
    m.st=black;
    p.grid(lin(0,1,rows),lin(0,1,10),splitter,3);
    m.st=option==2?steel:carbon;
    p.grid(lin(-1,1,rows),{0,.10f,.27f,.53f,.78f,.94f,1},[&](float x,float v){
      float h=rise*(.42f+.76f*smooth(.43f,1.f,fabsf(x)));
      float peak=.030f+.079f*smooth(.33f,.71f,fabsf(x));
      return edge(x,h+v*peak,.056f*(1-v)-.007f*v+.024f*sinf(v*PI));
    },3);
    if(rear){
      // Longitudinal turning vanes in the diffuser.
      for(int i=-2;i<=2;++i){
        vec3 a=edge(i*.157f,rise*.46f,.082f);
        foil(carbon,[&](float t,vec3 &u,vec3 &v){
          u.x=.008f;v.x=.009f+.039f*sinf(t*PI);
          return a+X*(t*.196f)+Y*(.022f-.053f*t);
        },Z,Y,7);
      }
    }
    if(rear&&fine&&(k==VK_PRELUDE_R||k==VK_CIRRUS||k==VK_OBERON)){
      // Curved sockets integrated into the diffuser. The Cirren's
      // electric chassis uses twin thermal outlets instead of tailpipes.
      int count=k==VK_PRELUDE_R?2:1;
      for(float sn:{-1.f,1.f})for(int j=0;j<count;j++){
        float x=.402f+j*.090f;
        vec3 mouth=edge(sn*x,rise+.048f,.104f);
        vec3 axis=norm(vec3{-1,-.027f,.04f*sn});
        float radius=clampf(L*.017f,.028f,.044f);
        if(k==VK_CIRRUS||k==VK_OBERON){
          hose(k==VK_OBERON?brass:pale,[&](float t){
            return edge(sn*(.36f+.22f*t),rise+.039f,.077f);
          },.016f,.020f,X,Y,12);
          hose(black,[&](float t){
            return edge(sn*(.37f+.20f*t),rise+.039f,.091f);
          },.006f,.013f,X,Y,12);
        }else{
          m.st=carbon;
          p.turn(mouth,axis,{{radius,-.132f},{radius,-.035f},{radius*1.08f,-.015f},{radius*1.06f,.004f}},20);
          m.st=steel;
          p.turn(mouth,axis,{{radius*1.09f,-.012f},{radius*1.1f,.004f},{radius*1.05f,.009f},{radius*.91f,.009f},{radius*.906f,.002f}},24);
          m.st=dark;
          p.turn(mouth,axis,{{radius*.905f,.003f},{radius*.805f,-.034f}},20);
          bar(black,mouth-axis*.042f,mouth-axis*.031f,radius*.92f,radius*.91f,20);
        }
      }
    }
    for(float side:{-1.f,1.f}){
      auto blade=[&](float t){return edge(side*(.24f+.67f*t),rise*(.57f+.74f*smooth(.27f,1.f,t)),option==2?.133f:.117f);};
      hose(utility?steel:paint,blade,.007f,.005f,X,Y,fine?29:12);
      if(fine&&rear){
        // Recessed red corner reflectors in a dark anodised socket.
        auto reflector=[&](float t){return edge(side*(.62f+.19f*t),rise+.047f+.012f*t,.049f);};
        hose(black,reflector,.015f,.018f,X,Y,12);
        hose(lens,[&](float t){return reflector(.04f+.92f*t)-X*.011f;},.008f,.010f,X,Y,10);
      }
      if(!rear&&option==1&&!utility){
        // Rolled, upswept dive planes share the outer bumper curve.
        int pairs=k==VK_PRELUDE_R||k==VK_CIRRUS?2:1;
        for(int i=0;i<pairs;++i){
          foil(k==VK_OBERON?tungsten:carbon,[&](float t,vec3 &u,vec3 &v){
            u.x=.039f+.016f*sinf(t*PI);v.x=.008f-.004f*t;
            return edge(side*(.62f+.32f*t),rise+.064f+.057f*i+.065f*t*t,.035f);
          },X*.46f+Z*(side*.89f),Y,fine?19:8);
        }
      }
      if(!rear&&option==2&&utility){
        vec3 a=edge(.32f*side,.093f,.065f);
        bar(steel,a,a+Y*.23f-X*.022f,.021f,.02f);
        bar(carbon,a+Y*.23f-X*.022f,a+Y*.23f-X*.022f-Z*.34f*side,.023f,.022f);
      }
    }
  }
  void flank(const BodySkin &sh){
    auto &d=sh.d;
    float a=s.axR+s.wheelR+.084f,b=s.axF-s.wheelR-.084f;
    for(float sign:{-1.f,1.f}){
      vec3 side=Z*sign;
      auto path=[&](float t){
        float x=lerpM(a,b,t),y=d.y0+ (utility?.082f:.042f)+.024f*powf(t*2-1,4);
        float z=x<sh.p[BodySkin::N].x+.16f?W*.90f:sh.side(x,y).z;
        return vec3{x,y,sign*std::max(.86f*W,z)};
      };
      foil(utility?carbon:paint,[&](float t,vec3 &u,vec3 &v){
        float sweep=powf(2*t-1,4);
        u.x=.070f+.023f*sweep;v.x=.045f+.041f*sweep;
        return path(t)+Y*.004f-side*.012f;
      },side,Y);
      hose(black,[&](float t){return path(t)+side*.051f-Y*.029f;},.033f,.015f,side,Y);
      if(fine&&option==1){
        // A dark inset and a second turned rail. The swept ending turns
        // into the painted rocker rather than stopping in mid-air.
        auto strip=[&](float t){return path(.015f+t*.97f)+side*(.049f+.009f*sinf(t*PI))+Y*.011f;};
        hose(carbon,strip,.012f,.014f,side,Y,27);
        hose(k==VK_OBERON?brass:k==VK_VANTA?tungsten:k==VK_CIRRUS?pale:steel,
          [&](float t){return strip(.015f+t*.97f)+side*.012f;},.004f,.0038f,side,Y,27);
      }
      if(option==2){
        hose(steel,[&](float t){return path(t)+side*.059f+Y*.004f;},.017f,.015f,side,Y);
        if(fine&&utility){
          int n=std::min(16,int((b-a)*6));
          for(int j=0;j<n;j++){
            vec3 q=path((j+.5f)/n)+side*.034f+Y*.036f;
            bar(j%4==0?steel:rubber,q-side*.042f,q+side*.033f,.008f,.009f,7);
          }
        }
        if(utility)for(int j=0;j<=3;j++){
          vec3 h=path(.053f+.3f*j);
          bar(carbon,h+side*.052f,h-side*.14f,.023f,.028f);
        }
      }
    }
  }
  void spoiler(const BodySkin &sh){
    auto &d=sh.d;
    bool roof=utility||d.C[0].x<-L+.37f||k==VK_COMPACT||k==VK_CIVIC||k==VK_MICA||k==VK_PEBBLE||k==VK_SUV||k==VK_WAYFARER;
    float width=(roof?d.roofW*.94f:W*.83f);
    width=clampf(width,.52f*W,.94f*W);
    float center=roof?d.C[2].x:-L+.227f;
    float top=roof?sh.roof(.927f,0).y:sh.topY(center,0);
    float rise=option==2?(roof?.105f:.216f):(roof?.042f:.075f);
    if((k==VK_CIRRUS||k==VK_VANTA)&&!roof)rise+=.112f;
    for(float side:{-1.f,1.f}){
      vec3 foot=roof?sh.roof(.904f,side*.54f):sh.top(center+.049f,width*.55f*side);
      foot.y-=.03f;
      vec3 head={center-.086f,top+rise,width*.55f*side};
      foil(carbon,[&](float t,vec3 &u,vec3 &v){
        u.x=.053f-.026f*sinf(t*PI);v.x=.019f-.007f*sinf(t*PI);
        return lerpM(foot,head,t)+X*(.045f*sinf(t*PI));
      },X,Z,10);
      if(option==2&&!roof){
        vec3 a={center-.112f,top+rise+.015f,side*width};
        foil(black,[&](float t,vec3 &u,vec3 &v){
          u.x=.007f;v.x=.011f+.046f*sinf(t*PI);
          return a+X*((t-.5f)*.222f)-Y*(.032f*t);
        },Z,Y,10);
      }
    }
    foil(option==2?carbon:paint,[&](float t,vec3 &u,vec3 &v){
      float e=powf(2*t-1,2);
      u.x=.091f+.012f*e;v.x=.019f-.006f*e;
      return vec3{center-.093f-.034f*e,top+rise+.018f*e,(2*t-1)*width};
    },X-Y*.127f,Y);
    if(option==2&&!roof&&(k==VK_CIRRUS||k==VK_PRELUDE_R)){
      // A second slim Gurney plane nests between swept stanchions.
      float tip=width*.95f;
      foil(k==VK_CIRRUS?pale:carbon,[&](float t,vec3 &u,vec3 &v){
        float e=powf(2*t-1,2);
        u.x=.052f-.014f*e;v.x=.011f;
        return vec3{center-.143f-.022f*e,top+rise-.062f+.028f*e,(2*t-1)*tip};
      },X-Y*.199f,Y);
      for(float sn:{-1.f,1.f}){
        vec3 p0={center-.145f,top+rise,sn*tip*.876f};
        bar(black,p0,p0-X*.016f-Y*.044f,.017f,.012f,9);
      }
    }
    if(fine)hose(k==VK_OBERON?brass:steel,[&](float t){
      float e=powf(2*t-1,2);
      return vec3{center-.182f-.046f*e,top+rise+.011f+.018f*e,(2*t-1)*width};
    },.005f,.004f,X,Y);
  }

  void cockpit(const BodySkin &sh){
    // Woven inserts on both front bolsters and a matching dash brow.
    // These are picked up by the interior camera and side glass.
    const float h=sh.d.A[0].y;
    for(float side:{-1.f,1.f}){
      vec3 base=s.seat;base.z=fabsf(base.z)*side;
      if(coachBus(k)&&side>0)continue;
      for(float f:{-1.f,1.f}){
        vec3 a=base+vec3{-.228f,.04f,f*.179f};
        hose(paint,[&](float t){return a+vec3{-.08f*t,.47f*t,-f*.034f*t*t};},.016f,.020f,X,Z,7);
      }
    }
    // Hand-trimmed brow profiles follow each model's glass, with
    // uninterrupted sightlines from the driver's seat.
    for(float a:{-.70f,.20f}){
      auto band=[&](Finish surface,float l,float r,float y,float depth){
        hose(surface,[&](float t){
          vec3 g=sh.screen(false,a+lerpM(l,r,t)*.5f,.046f);
          g.y=std::min(h+.012f,g.y)+y;
          return g-X*.084f;
        },.022f,depth,X,Y,7);
      };
      band(paint,0,1,0,k==VK_VANTA?.005f:.012f);
      if(!fine)continue;
      if(k==VK_PRELUDE_R)band(paint,0,.79f,-.020f,.004f);
      if(k==VK_MANTICORE)for(int j=0;j<4;j++)band(steel,.23f*j,.23f*j+.04f,.011f,.006f);
      if(k==VK_CIRRUS)for(int j=0;j<7;j++)band(paint,.14f*j,.14f*j+.08f,-.019f,.004f);
      if(k==VK_OBERON){
        band(brass,.02f,.98f,.012f,.004f);
        band(brass,.02f,.98f,-.012f,.004f);
      }
      if(k==VK_VANTA)band(carbon,.02f,.98f,-.012f,.009f);
    }
  }
  void roof(const BodySkin &sh){
    // Rack is pinned to the roof, not to the deck of a split utility cab.
    float beam=clampf(sh.d.roofW*.72f,.24f,.78f);
    vec3 hub=sh.roof(.35f,0)+Y*.065f;
    for(float side:{-1.f,1.f}){
      vec3 a=sh.roof(.35f,.7f*side);
      bar(black,a-Y*.031f,hub+Z*(beam*side),.034f,.028f);
    }
    bar(steel,hub-Z*beam,hub+Z*beam,.021f,.021f);
    for(int i=0;i<4;i++){
      vec3 h=hub+Z*((i-1.5f)*beam*.49f)+Y*.055f;
      bar(black,h-X*.052f,h+X*.028f,.039f,.067f,20);
      bar(steel,h+X*.028f,h+X*.035f,.067f,.065f,20);
      bar(lamp,h+X*.035f,h+X*.039f,.053f,.052f,20);
      if(fine)bar(carbon,h+X*.042f-Y*.061f,h+X*.042f+Y*.061f,.004f,.004f,6);
    }
  }
  void rims(bool rear){
    Axle axis=axleOf(k,rear);
    const float r=axis.R,h=axis.W*.5f,b=r*(utility?.626f:.742f);
    int n=fine?72:28;
    auto lathe=[&](Finish f,const Tab &q){m.st=f;p.turn({},Z,q,n);};
    lathe(rubber,{{b,-h*.8f},{b+.02f,-h},{r*.94f,-h},{r*.983f,-h*.91f},{r,-h*.76f},
      {r,-h*.366f},{r-.004f,-h*.334f},{r-.004f,-h*.299f},{r,-h*.265f},
      {r,h*.265f},{r-.004f,h*.299f},{r-.004f,h*.334f},{r,h*.366f},
      {r,h*.76f},{r*.983f,h*.91f},{r*.94f,h},{r*.86f,h},{r*.85f,h*.98f},{r*.84f,h},{b,h*.938f},{b-.006f,h*.829f}});
    if(fine){
      // Embossed cheek lines merge smoothly into both bead seats. Keep
      // the outermost ring inside the stock half-width and tyre envelope.
      auto graphite=S(0x272828,M_RUBBER,.64f);
      lathe(graphite,{{r*.887f,h*.992f},{r*.893f,h},{r*.902f,h}});
      lathe(graphite,{{b+.008f,h*.913f},{b+.013f,h*.957f},{b+.018f,h*.969f}});
      for(int j=0;j<4;j++){
        m.st=utility?forge:titanium;
        float a=j*PI*.5f+.09f;
        p.turn({},Z,{{r*.832f,h*.986f},{r*.837f,h*.999f},{r*.844f,h*.996f}},
               12,a,a+.41f);
      }
    }
    lathe(black,{{b,-h*.82f},{b-.012f,-h*.83f},{b-.014f,h*.773f},{b,h*.922f}});
    Finish face=option==1?silver:option==2?S(0x747c82,M_METAL,.31f,0,.60f):S(0xdfaa61,M_METAL,.24f,0,.56f);
    if(k==VK_OBERON&&option==1)face=S(0xe0c992,M_METAL,.23f,0,.79f);
    if(k==VK_CIRRUS&&option==3)face=pale;
    if(k==VK_MANTICORE&&option==2)face=forge;
    lathe(face,{{b-.016f,h*.77f},{b-.008f,h*.948f},{b,h*.963f},{b+.005f,h*.941f},{b+.009f,h*.878f}});
    lathe(paint,{{b-.012f,h*.884f},{b-.009f,h*.942f},{b-.007f,h*.951f}});
    // Brake bells and vented rotor behind new castings.
    lathe(steel,{{b*.32f,h*.05f},{b*.77f,h*.05f},{b*.78f,h*.15f},{b*.47f,h*.15f},{b*.42f,h*.24f}});
    bar(black,-Z*(h*.22f),Z*(h*.42f),b*.43f,b*.40f,22);
    if(fine){
      // Visible rotor perforations, slots and a machined lip behind the
      // spoke plane. Indexing the holes to the rotor avoids brake shimmer.
      lathe(titanium,{{b*.697f,h*.145f},{b*.700f,h*.156f},{b*.711f,h*.156f}});
      for(int j=0;j<14;j++){
        float a=TAU*j/14;
        for(int i=0;i<2;i++){
          float theta=a+.107f*i;
          vec3 q=(X*cosf(theta)+Y*sinf(theta))*(b*(.624f+.112f*i));
          bar(black,q+Z*(h*.142f),q+Z*(h*.158f),b*.019f,b*.017f,7);
        }
      }
      if(k==VK_MANTICORE||utility){
        lathe(forge,{{b*.865f,h*.81f},{b*.893f,h*.916f},{b*.98f,h*.922f}});
        for(int j=0;j<18;j++){
          float a=TAU*j/18;
          vec3 q=(X*cosf(a)+Y*sinf(a))*(b*.929f);
          bar(silver,q+Z*(h*.894f),q+Z*(h*.968f),.006f,.005f,6);
        }
      }
    }
    int count=option==1?7:option==2?11:6;
    for(int i=0;i<count;i++){
      float a=TAU*i/count;
      vec3 spoke=X*cosf(a)+Y*sinf(a),normal=Y*cosf(a)-X*sinf(a);
      for(int j=0;j<(option==3?2:1);j++){
        float sweep=option==3?(j?.173f:-.173f):option==2?.098f:.267f;
        foil(face,[&](float t,vec3 &u,vec3 &v){
          float width=option==3?.044f:option==1?.084f+.045f*t:.068f+.088f*t;
          u.x=width*b;v.x=h*.15f;
          return spoke*(b*(.22f+.74f*t))+normal*(b*sweep*t*t)+Z*(h*(.50f+.20f*t+.105f*sinf(t*PI)));
        },normal,Z,fine?10:4,.51f);
        if(fine){
          // Cut the bright facet along the true curved spoke centreline.
          hose(option==2?paint:option==3?silver:titanium,[&](float x){
            float t=.204f+.70f*x;
            return spoke*(b*(.22f+.74f*t))+normal*(b*sweep*t*t)+Z*(h*(.646f+.20f*t+.105f*sinf(t*PI)));
          },b*(option==3?.009f:.024f),h*.016f,normal,Z,8);
        }
      }
    }
    bar(face,Z*(h*.39f),Z*(h*.684f),b*.33f,b*.271f,n);
    bar(black,Z*(h*.684f),Z*(h*.74f),b*.16f,b*.145f,16);
    if(fine){
      m.st=titanium;
      p.turn({},Z,{{b*.24f,h*.67f},{b*.236f,h*.693f},{b*.252f,h*.694f}},48);
      m.st=face;
      p.turn({},Z,{{b*.131f,h*.719f},{b*.139f,h*.751f},{b*.15f,h*.75f}},24);
    }
    bar(paint,Z*(h*.745f),Z*(h*.768f),b*.112f,b*.091f,12);
    if(fine)for(int j=0;j<6;j++){
      float a=TAU*j/6;
      vec3 h0=(X*cosf(a)+Y*sinf(a))*(b*.215f);
      bar(silver,h0+Z*(h*.68f),h0+Z*(h*.73f),.011f,.010f,6);
    }
  }
  void caliper(){
    float r=s.wheelR,h=s.wheelW*.5f;
    m.st=paint;
    p.turn({},Z,{{r*.413f,h*.22f},{r*.415f,h*.31f},{r*.467f,h*.412f},{r*.612f,h*.412f},
      {r*.637f,h*.342f},{r*.631f,h*.03f}},fine?16:9,PI-.408f,PI+.408f);
    for(float side:{-1.f,1.f}){
      vec3 h0={-.536f*r,side*.116f*r,h*.409f};
      bar(black,h0,h0+Z*.009f,.018f,.016f);
      if(fine)bar(silver,h0+Z*.009f,h0+Z*.013f,.009f,.008f,6);
    }
  }
  void lampRail(const BodySkin &sh){
    float h=lerpM(sh.d.y0,sh.d.yF,.51f);
    for(float sn:{-1.f,1.f}){
      float a=.302f,b=.654f;
      int count=option==3?7:option==2?3:1;
      for(int i=0;i<count;i++){
        float x=a+(b-a)*i/count,z=a+(b-a)*(i+.83f)/count;
        hose(lamp,[&](float t){
          float slope=option==2?.041f:option==3?.024f:.012f;
          return sh.skin(sn*W*lerpM(x,z,t),h+slope*t,.018f);
        },.027f,option==3?.0085f:.007f,X,Y,fine?10:4);
        if(option==1){
          hose(lamp,[&](float t){
            return sh.skin(sn*W*lerpM(z,z+.032f,t),h+.012f+.052f*t*t,.018f);
          },.025f,.006f,X,Y,fine?9:5);
        }
      }
    }
  }
  void rail(bool bike){
    // Recessed strip behind the sill. Three small sections permit
    // sequential illumination without any screen-space decals.
    float stop=s.axF-s.wheelR-.06f,start=s.axR+s.wheelR+.06f;
    float height=bike?(pedalBike(k)?.289f:.183f):std::max(.078f,s.cy-s.half.y+.009f);
    if(pedalBike(k)){
      vec3 head={k==VK_BMX?.342f:.327f,k==VK_BMX?.64f:.66f,0};
      bar(lamp,{-.082f,.275f,0},head-Y*.026f,.006f,.006f,7);
      return;
    }
    // A recessed lens is supported by an extruded carrier and saddle clips.
    // On the long fork bikes the front overhang of the engine stops well
    // short of the near wheel. Mount to the sump instead of spanning the gap.
    if(bike){
      float frame=bikeFamily(k)==VK_CHOPPER?.34f:bikeFamily(k)==VK_SCOOTER?.297f:.318f;
      start=std::max(start,-frame);stop=std::min(stop,frame);
      height=bikeFamily(k)==VK_SCOOTER?.213f:.227f;
    }else{
      float margin=utility?.177f:.103f;
      start+=margin;stop-=margin;
      height+=utility?.031f:.013f;
    }
    for(float sign:{-1.f,1.f}){
      vec3 side=Z*sign;
      float z=W*(bike?.17f:.77f);
      auto tray=[&](float t){
        float h=height+(bike?.013f:.022f)*powf(2*t-1,4);
        return vec3{lerpM(start,stop,t),h,z*sign};
      };
      hose(black,[&](float t){return tray(t)+Y*.019f;},.029f,.024f,side,Y,16);
      hose(lamp,[&](float t){return tray(.03f+.94f*t)+side*.009f;},.011f,.006f,side,Y,16);
      for(float f:{.11f,.50f,.89f}){
        vec3 o=tray(f)+Y*.013f;
        bar(carbon,o,o+Y*(bike?.071f:utility?.164f:.092f)-side*(bike?.014f:.054f),.018f,.024f,8);
      }
    }
  }
  void bike(Fit fit){
    bool pedal=pedalBike(k);
    int b=bikeFamily(k)-VK_SPORTBIKE;
    bool front=fit==Fit::FrontRim;
    float body=s.seat.y,w=b==3?.049f:b==1?.171f:b==2?.127f:.187f;
    float r=s.wheelR;
    vec3 head={b==1?.505f:b==3?.33f:b==2?.315f:.42f,b==3?.644f:.875f,0};
    if(fit==Fit::Rail){rail(true);return;}
    if(fit==Fit::Lamp){
      vec3 eye=head+X*(b==1?.242f:b==3?.084f:b==2?.126f:.244f)+Y*(b==3?.11f:b==2?.051f:-.132f);
      bar(black,head,eye,.014f,.037f);
      bar(steel,eye,eye+X*.028f,.04f,.039f,20);
      bar(black,eye+X*.028f,eye+X*.032f,.037f,.034f,20);
      if(option==3){
        for(int i=-1;i<=1;i++){
          float span=i?.019f:.026f;
          vec3 center=eye+X*.034f+Y*(.013f*i);
          bar(lamp,center-Z*span,center+Z*span,.004f,.004f,8);
        }
      }else{
        bar(lamp,eye+X*.032f,eye+X*.035f,.030f,.029f,20);
        if(option==2)for(float side:{-1.f,1.f})
          bar(black,eye+X*.038f+Y*.032f+Z*side*.013f,eye+X*.038f-Y*.032f+Z*side*.013f,.003f,.003f,6);
      }
      return;
    }
    if(fit==Fit::Apron){
      if(pedal){
        // The small battery fairing is slung from the top tube with
        // two collars. Its lower edge tracks the diagonal tube.
        vec3 a=k==VK_BMX?vec3{-.195f,.535f,0}:vec3{-.163f,.551f,0};
        vec3 z=k==VK_BMX?vec3{.311f,.667f,0}:vec3{.295f,.686f,0};
        for(float t:{.24f,.72f}){
          vec3 q=lerpM(a,z,t),axis=norm(z-a);
          bar(titanium,q-axis*.012f,q+axis*.012f,.026f,.026f,14);
          bar(carbon,q,q-Y*.055f,.012f,.019f);
        }
        auto form=[&](float t,float v){
          float u=.117f+t*.712f;
          float y=(.094f+.053f*sinf(t*PI))*(1-.73f*t);
          return lerpM(a,z,u)-Y*(.022f+v*y);
        };
        foil(paint,[&](float t,vec3 &x,vec3 &y){
          x.x=.036f*(1-.26f*t);y.x=.5f*(form(t,0).y-form(t,1).y);
          return form(t,.5f);
        },Z,Y,fine?22:9,.57f);
        for(float sign:{-1.f,1.f}){
          hose(option==2?steel:carbon,[&](float t){
            return form(t,.61f)+Z*(sign*.035f*(1-.26f*t));
          },.0035f,.004f,Z,Y,11);
        }
        return;
      }
      float top=b==2?.48f:b==1?.71f:.728f;
      float start=b==1?-.115f:b==2?.083f:-.043f;
      float stop=b==1?.433f:b==2?.291f:.365f;
      float down=b==0?.347f:b==1?.231f:b==2?.19f:.141f;
      for(float side:{-1.f,1.f}){
        m.st=paint;
        p.grid(lin(0,1,fine?22:9),{0,.05f,.24f,.51f,.72f,.94f,1},[&](float t,float v){
          float bow=sinf(PI*t);
          float x=lerpM(start,stop,t)+down*(.052f-.18f*t)*v;
          float y=top+.036f*t-down*(.14f+v*(.54f+.288f*bow));
          float z=w*(.59f+.41f*bow+.089f*sinf(PI*v))*(1-.35f*v);
          return vec3{x,y,z*side};
        },15,nullptr,.015f);
        if(fine){
          // A rolled seam follows the curved top edge of each fairing.
          hose(option==2?carbon:titanium,[&](float t){
            float bow=sinf(PI*t);
            return vec3{lerpM(start,stop,t),top+.036f*t-down*.14f,side*w*(.59f+.41f*bow)};
          },.006f,.008f,Z,Y,20);
        }
        if(option==2)for(int j=0;j<3;j++){
          float a=.45f+j*.094f;
          vec3 q={lerpM(start,stop,a),top-down*.264f,side*w*1.012f};
          bar(carbon,q,q-vec3{.032f,down*.29f,.138f*w*side},.008f,.006f,7);
        }
      }
      return;
    }
    if(fit==Fit::Spoiler){
      if(pedal){
        // s.seat describes the rider's hip, not the metal mounting
        // point. Use the actual model-specific saddle and post coordinates.
        bool piston=k==VK_PISTON;
        vec3 pin=piston?vec3{-.188f,.641f,0}:vec3{-.224f,.633f,0};
        vec3 tip={piston?-.369f:-.395f,pin.y+(option==2?.028f:.012f),0};
        bar(carbon,pin-Y*.024f,pin+Y*.018f,.018f,.020f,12);
        foil(paint,[&](float t,vec3 &u,vec3 &v){
          u.x=.038f+.007f*sinf(t*PI)-.015f*t;
          v.x=.014f-.006f*t;
          return lerpM(pin,tip,t)-Y*(.005f+.009f*sinf(PI*t));
        },Z,Y,12);
        if(option==2)for(float sign:{-1.f,1.f})
          bar(titanium,pin-Y*.038f,lerpM(pin,tip,.70f)-Y*.014f+Z*(sign*.021f),.005f,.004f,7);
        bar(red,tip-Z*.021f-Y*.006f,tip+Z*.021f-Y*.006f,.006f,.006f,8);
        return;
      }
      vec3 mount=s.seat-X*(b==1?.149f:.112f);
      vec3 tip={std::max(-L+.115f,mount.x-.52f),body+(option==2?.125f:.063f),0};
      if(b==1)tip.y-=.03f;
      foil(paint,[&](float t,vec3 &u,vec3 &v){
        u.x=w*.772f*(1.f-.452f*t);v.x=.045f*(1.f-.72f*t);
        return lerpM(mount,tip,t)-Y*(.036f*sinf(t*PI)+.028f);
      },Z,Y);
      bar(red,tip-Z*w*.25f-Y*.026f,tip+Z*w*.25f-Y*.026f,.008f,.008f,8);
      return;
    }
    if(fit==Fit::Motor){
      if(pedal){
        vec3 ctr={-.088f,.29f,0};
        bar(black,ctr-Z*.049f,ctr+Z*.049f,.077f,.077f,24);
        for(float sign:{-1.f,1.f}){
          vec3 q=ctr+Z*.048f*sign;
          bar(steel,q,q+Z*.007f*sign,.061f,.05f,18);
          bar(paint,q+Z*.007f*sign,q+Z*.011f*sign,.042f,.038f,18);
        }
        return;
      }
      int n=option==2?2:1;
      for(int i=0;i<n;i++){
        float sign=i?-1.f:1.f;
        vec3 axis=norm(vec3{-1,.24f,0}),base={s.axR+.305f,r+.061f,sign*(w+.025f)};
        bar(steel,{.04f,.264f,w*.69f*sign},base,.027f,.036f);
        bar(carbon,base,base+axis*.293f,.048f,.061f,18);
        bar(steel,base+axis*.284f,base+axis*.349f,.062f,.044f,18);
        bar(dark,base+axis*.35f,base+axis*.352f,.039f,.038f,16);
        if(fine){
          m.st=steel;
          p.turn(base,axis,{{.040f,.343f},{.044f,.352f},{.042f,.359f},{.035f,.359f},{.034f,.352f}},24);
          m.st=dark;
          p.turn(base,axis,{{.034f,.35f},{.031f,.356f}},20);
          vec3 side=Z*sign;
          for(int j=0;j<5;j++){
            vec3 q=base+axis*(.064f+.036f*j)+side*(.049f+.0017f*j);
            bar(titanium,q-Y*.016f,q+axis*.022f+Y*.012f,.004f,.005f,7);
          }
        }
        for(float x:{.041f,.249f})bar(brass,base+axis*x,base+axis*(x+.011f),.058f,.058f,16);
      }
      return;
    }
    if(fit==Fit::FrontRim||fit==Fit::RearRim){
      vec3 hub={front?s.axF:s.axR,r,0};
      float rad=r*(pedal?.889f:b==2?.612f:.738f);
      for(float e:{-1.f,1.f}){
        float h=(pedal?.016f:front?.031f:.044f);
        m.st=paint;
        p.turn(hub,Z*e,{{rad-.013f,h*.71f},{rad-.019f,h},{rad-.007f,h+.006f},{rad+.006f,h+.007f},{rad+.014f,h}},fine?48:20);
        for(int i=0;i<(option==2?9:5);i++){
          float t=TAU*i/(option==2?9:5);
          vec3 f=X*cosf(t)+Y*sinf(t),g=Y*cosf(t)-X*sinf(t);
          if(pedal){
            for(float q:{-1.f,1.f})bar(option==3?brass:steel,hub+Z*h*e+f*.024f,
              hub+Z*h*e+f*(rad-.009f)+g*(q*.031f),.0025f,.0016f,6);
          }else{
            // Raked flyweights on the turbine, a shallow internal Y on
            // split rims. Thin enough to keep the original brake visible.
            for(int j=0;j<(option==3?2:1);j++){
              float sweep=option==3?(j?.146f:-.146f):option==2?.128f:.242f;
              foil(option==3?brass:steel,[&](float u,vec3 &x,vec3 &y){
                x.x=option==3?.005f:.009f+.009f*u;y.x=.008f;
                return hub+Z*h*e+f*(.041f+(rad-.05f)*u)+g*(sweep*rad*u*u);
              },g,Z,fine?7:4);
            }
          }
        }
      }
      return;
    }
    if(fit==Fit::Caliper){
      vec3 q={s.axF-r*.27f,r+.028f,s.wheelW*.31f};
      cap(paint,q,{.026f,.059f,.018f});
      return;
    }
    for(float sign:{-1.f,1.f}){
      if(fit==Fit::Fork){
        float z=pedal?.049f:.091f;
        vec3 a={s.axF,r,z*sign},b1=head+Z*z*sign;
        bar(carbon,a,lerpM(a,b1,.55f),pedal?.014f:.025f,pedal?.023f:.034f);
        bar(option==1?brass:steel,lerpM(a,b1,.53f),lerpM(a,b1,.823f),pedal?.018f:.028f,pedal?.016f:.026f);
      }
      if(fit==Fit::Stay){
        vec3 a={s.axR,r,(pedal?.044f:.125f)*sign},b1={pedal?-.09f:-.232f,pedal?.285f:.37f,a.z};
        hose(paint,[&](float t){return lerpM(a,b1,t)+Y*(.04f*sinf(t*PI));},pedal?.007f:.016f,pedal?.012f:.024f,Z,Y,9);
      }
    }
  }
};
} // anonymous namespace

void fabricate(Mesh &out,int kind,Fit fit,int variant,bool detail){
  Shop q(out,kind,variant,detail);
  if(twoWheeler(kind)){q.bike(fit);return;}
  if(fit==Fit::FrontRim||fit==Fit::RearRim){q.rims(fit==Fit::RearRim);return;}
  if(fit==Fit::Caliper){q.caliper();return;}
  if(fit==Fit::Rail){q.rail(false);return;}
  // Cached outlines are read-only after construction. Split utility cabs
  // have independent rear supports, never sample the cab for bed geometry.
  static thread_local std::unique_ptr<BodySkin> profiles[VK_N];
  auto &skin=profiles[kind];
  if(!skin)skin=std::make_unique<BodySkin>(underProfile(kind));
  switch(fit){
    case Fit::Apron:case Fit::Diffuser:q.apron(*skin,fit==Fit::Diffuser);break;
    case Fit::Arch:q.arch(*skin);break;
    case Fit::Flank:q.flank(*skin);break;
    case Fit::Spoiler:q.spoiler(*skin);break;
    case Fit::Cockpit:q.cockpit(*skin);break;
    case Fit::Roof:q.roof(*skin);break;
    case Fit::Lamp:q.lampRail(*skin);break;
    default:break;
  }
}
} // namespace UL
} // namespace HAL
