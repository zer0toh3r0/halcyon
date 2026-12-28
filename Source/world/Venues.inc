#include "world/NightPrint.inc"
#include "world/Noir.inc"
#include "world/Streetscapes.inc"
#include "chrome/Kit.inc"
  static void venueSigns(Sheet &A){
    surgerySigns(A);
    for (int i=0;i<10;i++)vArt[i]=A.add(384,80,[&](Paint &p){
      unsigned c=vTone[i];
      venueMark(p,i,c);
      p.text(vName[i],F_IMPACT,47,85,50,0xf2f9ff,264,-1);
      p.text(vType[i],F_HELV,17,87,14,c,245,-1);
      p.line(c,368,13,368,67,3);
      p.fill(c,302,9,48,3);
    });
  }
#include "underline/Frontage.inc"
  bool publicBay(const WWall &w,float x,float bay,bool nr){
    if(motorDoor(w,x,bay,nr))return true;
    vec3 anchor=wPt(w,x,0,0);
    // Reserve the entire surveyed opening. halLocal builds the anchored front
    // with its own structural supports, so the active contact and its fixtures
    // stay together even when the floors of the parent tower collapse.
    for(int i=0;i<ChromeArt::count;i++)if(ChromeArt::sites[i].owns(anchor,w.n,bay)){
      if(nr)baysBehind.push_back({anchor,w.n,bay*.5f,surgeryHeader[i],ChromeArt::accent(i),districtAt(anchor)});
      return true;
    }
    for(auto &d:venues){
      if(len2(anchor-d.wall())>.01f || dot(w.n,d.normal())<.99f)continue;
      int k=d.type;
      MB m=wAt(w);m.X=m.X*mTrans({x,0,0});
      float half=bay*.5f-.12f;
      unsigned c=vTone[k];
      if(nr)baysBehind.push_back({anchor,w.n,bay*.5f,vArt[k],c,k<2?1:districtAt(anchor)});
      auto steel=S(k==2?0x141419:0x172437,M_METAL,k==2?.18f:.31f,0,.68f),glow=S(c,M_GLOW,.4f,.42f);
      m.st=steel;m.box({0,2.18f,.15f},{half,2.18f,.26f});
      float width=std::min(6.6f,bay-.53f);
      decal(m,{-width*.5f,3.012f,.51f},{width,0,0},{0,1.29f,0},vArt[k],.50f);
      m.st=glow;m.box({0,4.38f,1.68f},{half,.054f,.05f});
      if(!nr)return true;
      m.st=steel;m.roundBox({0,4.5f,.95f},{half,.14f,.73f},.057f);
      for(float u:{-1.f,1.f}){
        m.st=S(0x394251,M_METAL,.21f,0,.81f);
        m.roundBox({u*.634f,1.435f,.459f},{.619f,1.426f,.087f},.051f);
        m.st=S(k<2?0x36213d:0x102436,M_WINDOW,.13f,.056f);
        m.box({u*.634f,1.51f,.555f},{.55f,1.21f,.028f});
        m.st=glow;m.box({u*1.35f,1.52f,.556f},{.042f,1.42f,.05f});
        m.st=S(0xaaaeb5,M_METAL,.14f);
        m.cyl({u*.17f,.91f,.64f},{u*.17f,1.64f,.64f},.034f,.034f,9);
      }
      m.st=glow;m.box({0,2.93f,.58f},{1.4f,.042f,.05f});
      for(int j=0;j<3;j++)for(float u:{-1.f,1.f})
        m.cyl({0,.028f,1.1f+j*.52f},{u*.44f,.028f,1.42f+j*.52f},.026f,.026f,6);
      venuePortal(m,w,x,half,k,c);
      playbill(m,half,int(&d-venues),c);
      return true;
    }
    return false;
  }
  void hArcade(const WWall &w,int d,int seed,float top,bool nr,bool heroFront=false){
    if(w.w<3.8f||d>DS_DROWNED_QUARTER)return;
    const bool workshop=d==3||d==7||d==10,market=d==2||d==8,club=d==1;
    const int bays=std::max(1,int(roundf(w.w/(market?8.8f:workshop?14.f:11.2f))));
    float bay=w.w/bays;
    MB m=wAt(w);
    Finish steel=S(0x243341,M_METAL,.31f,0,.68f), dark=S(0x111823,M_METAL,.4f,0,.5f);
    Rng rng(seed);
    m.st=streetCornice(d,(unsigned(seed)*2654435761u)>>31);
    m.bbox({0,4.37f,-.2f},{w.w,4.84f,1.22f});
    int lastMark=-1,previousMark=-1;
    for(int i=0;i<bays;i++){
      if(publicBay(w,bay*(i+.5f),bay,nr))continue;
      int key=seed+i*17,id=2*d+((key+i*2)&1);
      unsigned mixid=unsigned(key)*2654435761u;
      if(((mixid>>14)%11)==0)id=(mixid>>17)%24;
      bool resident=!heroFront && ((mixid>>19)%9<4);
      int occupant=d*2+((mixid>>27)&1);
      if(heroFront)id=i==0?4:i==1?2:i==2?5:19;
      unsigned col=id%2?hFill[d]:hKey[d];
      float a=bay*i,b=a+bay,x=a+bay*.5f;
      bool shutter=!heroFront&&((key%7==3&&d!=0&&d!=1&&d!=5)||workshop&&key%3==2);
      bool lit=!shutter && (market||club||key%3!=0);
      // Keep dark intervals in the street. Group the brighter windows in pairs
      // between quieter storefronts instead of tracing every cornice at full power.
      const bool display=((mixid>>23)&7)<(club||market?4u:3u);
      float e=lit?(display?.44f:.205f):.052f;
      bool local=!heroFront&&!resident&&((mixid>>27)%5==1);
      int shop=(mixid>>12)%tShop.size();
      // The stride between bays gives long runs of the same high bit in
      // mixid. Keep the two previous marks off the next sign. Leave the
      // opening street and public doors authored. No simulation draws.
      auto mark=[&](){return local?64+shop:resident?32+occupant:id;};
      if(!heroFront){
        if(local){
          while(mark()==lastMark||mark()==previousMark)shop=(shop+1)%int(tShop.size());
        }else if(mark()==lastMark||mark()==previousMark){
          for(int k=0;k<4;k++){
            int choice=(k+int(mixid>>29))&3;
            resident=(choice&2)!=0;
            if(resident)occupant=2*d+(choice&1);
            else id=2*d+(choice&1);
            if(mark()!=lastMark&&mark()!=previousMark)break;
          }
        }
      }
      previousMark=lastMark;lastMark=mark();
      if(resident)col=occupant%2?hFill[d]:hKey[d];
      else if(local)col=ndColour(shop+1);
      else col=id%2?hFill[id/2]:hKey[id/2];
      if(nr)baysBehind.push_back({wPt(w,x,0,0),w.n,bay*.5f,
        resident?hTenant[occupant]:local?tShop[shop]:hTrade[id],col,resident||local?d:id/2});
      if(lit || !workshop){
        decal(m,{a+.24f,3.04f,.225f},{bay-.48f,0,0},{0,1.28f,0},resident?hTenant[occupant]:local?tShop[shop]:hTrade[id],e);
        if(nr&&lit){
          // Lit display glass contributes a short line reflection. Cooler open
          // work bays contrast against the hot ore light on the upper floors.
          unsigned tint=d==0?0xffd692:d==1?0xff5476:d==2?0xffac55:
                        d==3||d==10?0xd9edff:d==5?0xc1b4ff:d==6?0x4fe9c0:
                        d==7?0x9489ff:d==11?0xffac60:0xffe6c6;
          vec3 bulb=lerpM(rgb(col),rgb(tint),display?.12f:workshop?.89f:.58f);
          float power=display?(club?7.4f:6.25f):market?3.95f:2.9f;
          float reach=display?(market?11.8f:10.3f):7.6f;
          lights.push_back({wPt(w,x,market?2.54f:3.14f,market?2.09f:1.6f),
                            bulb*power,reach,{},0,w.r*(reach*.062f),false,display?.88f:.41f});
        }
      }
      if(!nr) continue;
      if(shutter||workshop){
        m.st=S(workshop?0x5d5960:0x454954,M_CORRUGATE,.49f,0,.4f);
        m.bbox({a+.23f,.12f,-.05f},{b-.23f,3,.12f},16);
        m.st=S(d==7?0x8897b2:0xffad48,M_METAL,.6f);
        m.box({x,.59f,.14f},{bay*.46f,.047f,.02f});
        if(workshop)for(int j=0;j<4;j++){
          m.st=S(d==7?0xac96ff:j==0?0xe0f3ff:0xff9842,M_GLOW,.5f,j==0?.255f:.125f);
          m.box({x+(j-1.5f)*bay*.18f,2.38f,.154f},{bay*.064f,.17f,.035f});
        }
        // Ribbed shutter end guides and a numbered plate. Keep hot panels
        // below the workshop transom and clear of wall-mounted kiosks.
        if(bay>7.5f){
          float u=x+(key%2?-1.f:1.f)*bay*.171f;
          m.st=dark;m.box({u,1.396f,.162f},{.565f,.566f,.053f},16);
          if(workshop){
            decal(m,{u-.51f,.886f,.224f},{1.02f,0,0},{0,1.02f,0},hUnit[(mixid>>20)&3],.134f);
            for(float q:{-.72f,.72f}){
              m.st=steel;m.box({u+q,1.38f,.182f},{.052f,.649f,.058f},16);
            }
          }else{
            decal(m,{u-.447f,.77f,.224f},{.894f,0,0},{0,1.274f,0},hHoard[(mixid>>18)%6],.085f);
          }
        }
      } else {
        vec3 tint=lerpM(rgb(col),rgb(0xffe6c6),.80f);
        decal(m,{a+.16f,.32f,.048f},{bay-.32f,0,0},{0,2.66f,0},
              local?tWin[shopArt(shop)]:nightShop[resident?occupant:id],lit?(local?.135f:.245f):.059f,tint);
        m.st=steel;
        m.box({x,.19f,.17f},{bay*.5f,.19f,.17f});
        m.box({x,2.98f,.15f},{bay*.5f,.10f,.13f});
        for(int j=1;j<5;j++)m.box({a+bay*j*.2f,1.6f,.13f},{.043f,1.36f,.063f},16);
        float door=key%2?a+bay*.3f:b-bay*.3f;
        m.st=dark;m.box({door,1.24f,.2f},{.84f,1.24f,.07f});
        m.st=S(0x293943,M_WINDOW,.10f,.02f);
        m.box({door,1.37f,.28f},{.76f,1.02f,.02f},16);
        m.st=S(0xb7bdc2,M_METAL,.22f,0,.7f);m.box({door+.62f,1.16f,.34f},{.024f,.44f,.035f});
        m.st=S(col,M_GLOW,.32f,e);
        m.box({door,2.57f,.23f},{.84f,.039f,.08f});
        if(market||(d==4&&key%3==1)){
          float reach=market?2.16f:1.55f;
          m.st=S(key%2?0xa04428:0x185c65,M_CLOTH,.65f);
          m.quad({a+.1f,2.83f,reach},{b-.1f,2.83f,reach},{b-.1f,3.21f,.19f},{a+.1f,3.21f,.19f});
          m.box({x,2.73f,reach},{bay*.5f-.1f,.1f,.046f});
          for(float q:{a+.33f,b-.33f}){
            m.st=steel;
            m.cyl({q,2.27f,.15f},{q,2.8f,reach},.03f,.03f,5,false);
          }
          if(key%3)for(int j=0;j<3;j++){
            float u=b-.77f-.75f*j;
            m.st=S(0x191616,M_METAL,.53f);m.box({u,2.43f,reach-.19f},{.11f,.29f,.10f});
            m.st=S(j==1?0xffc56f:0xff5029,M_GLOW,.48f,.42f);
            m.ball({u,2.39f,reach-.19f},{.21f,.29f,.21f},8,5);
          }
        }
      }
      m.st=steel;
      m.box({a+.14f,2.2f,.21f},{.14f,2.2f,.22f});
      if(key%3==1){
        m.st=S(0x78838b,M_METAL,.32f,0,.53f);
        m.cyl({a+.21f,.22f,.52f},{a+.21f,4.4f,.52f},.069f,.069f,6,false);
      }
      if(!shutter||workshop)hTenantFront(m,d,key,x,bay);
      // Quiet intervals between the windows with relief. Keep the starter
      // bay and open public doors independent of the window equipment.
      if(bay>=8.f && (!shutter||workshop) && ((mixid>>17)%5<2 || i==0) &&
         !(d==DS_STACKS&&key%3==0) && !(d==DS_GLASSWORKS&&key%3==1))
        streetWindow(m,d,key,x,bay);
      if(lit){
        m.st=S(col,M_GLOW,.37f,display?.35f:.108f);
        m.box({x,4.49f,1.24f},{bay*.48f,.032f,.024f});
      }
    }
    streetCorner(w,d,seed,top,nr,bays);
    if(top<8||w.w<8)return;
    // The projecting blade is readable both ways down the street.
    int blades=(d==0||d==4||d==5||d==6)?0:std::max(1,(int)(w.w/(club||market?18:32)));
    for(int i=0;i<blades;i++){
      if(workshop&&i>0)break;
      int k=seed+7*i;
      float x=(i+.24f+.48f*rng.f())*w.w/blades,y=4.94f+rng.r(0,2.1f);
      unsigned code=(unsigned(k)*2654435761u)>>21;
      if(code%5==1&&i==0&&w.w>21)continue;
      float height=std::min(top-y+.4f,(club?12.4f:market?6.5f:9.4f)*(.58f+.54f*rng.f())),width=.24f*height;
      if(height<2.8f)continue;
      m.st=dark;
      m.box({x,y+height*.5f,.8f+width*.5f},{.16f,height*.5f+.09f,width*.5f+.09f});
      if(nr)for(float t:{.12f,.85f})m.box({x,y+height*t,.42f},{.09f,.09f,.45f});
      for(float q:{-1.f,1.f})
        decal(m,{x+q*.17f,y,.8f+(q>0?width:0)},{0,0,-q*width},{0,height,0},ndBlade[code%3?d:(code%16)],k%2?.56f:.38f);
      if(nr){
        m.st=S(hKey[d],M_GLOW,.44f,.48f);
        m.box({x,y+height*.5f,.93f+width},{.037f,height*.49f,.026f});
        lights.push_back({wPt(w,x,y+.61f,1.78f),rgb(hKey[d])*(i?3.9f:6.35f),11.7f,{},0,
                          {0,std::min(.82f,height*.18f),0},false,i?.45f:.9f});
      }
    }
    if(nr&&w.w>14&&(d==2||d==3||d==10||d==11)){
      // Service conduit, hanging line and an external air unit.
      for(int i=0;i<2;i++){
        float base=5.44f+i*.21f; vec3 last{0,base,1.06f};
        for(int j=1;j<=6;j++){
          float t=j/6.f;vec3 q{t*w.w,base-(.48f+i*.23f)*sinf(t*PI),1.06f};
          m.st=dark;m.cyl(last,q,.023f,.023f,4,false);last=q;
        }
      }
      for(float u=5;u<w.w-2;u+=13){
        m.st=S(0x56606a,M_STEEL,.47f,0,.67f);m.box({u,5.74f,.35f},{.95f,.5f,.37f});
        m.st=dark;
        for(float t:{-.42f,.42f})m.cyl({u+t,5.74f,.68f},{u+t,5.74f,.75f},.36f,.36f,10);
      }
    }
  }
  static vec3 hCentre(const Poly &p,float y=0){
    vec3 c={0,y,0};
    for(auto q:p){c.x+=q.x/p.size();c.z+=q.y/p.size();}
    return c;
  }
  static Poly hScale(const Poly &p,float sx,float sz,float bias=0){
    vec3 c=hCentre(p); Poly q=p;
    for(auto &v:q)v={c.x+(v.x-c.x)*sx+bias,c.z+(v.y-c.z)*sz};
    return q;
  }
  void hRing(MB &m,vec3 p,float radius,float tube,int n=32){
    vec3 a=p+vec3{radius,0,0};
    for(int j=1;j<=n;j++){
      float t=TAU*j/n;
      vec3 b=p+vec3{radius*cosf(t),0,radius*sinf(t)};
      m.cyl(a,b,tube,tube,5,false);a=b;
    }
  }
  void hSpire(MB &m,vec3 p,float h,unsigned c,bool nr){
    m.st=S(0x5d6772,M_METAL,.3f,0,.76f);m.cyl(p,p+vec3{0,h,0},.21f,.048f,6);
    if(nr)for(int j=0;j<4;j++)m.box(p+vec3{0,h*(.45f+j*.14f),0},{.52f,.08f,.52f});
    m.st=S(c,M_GLOW,.4f,.82f);m.box(p+vec3{0,h,0},{.16f,.48f,.16f});
  }
  void hTower(const Poly &floor,int d,int seed,float y,float height,bool nr){
    if(floor.size()<3||height<=y+3)return;
    const bool clear=d==0||d==1||d==5||d==6;
    unsigned base[]={0x354e6c,0x662348,0x6d4d40,0x644638,0x997263,0x578b9a,0x436750,0x41444a,0x325861,0x525662,0x674433,0x45496a};
    Rng rng(seed);
    int tiers=height>97?3:height>48?2:1;
    Finish steel=S(0x2e3946,M_METAL,.34f,0,.74f), light=S(hKey[d],M_GLOW,.4f,.34f);
    MB m=mb();
    Poly p=floor;
    for(int j=0;j<tiers;j++){
      float z=lerpM(y,height,(j+1.f)/tiers);
      float y0=lerpM(y,height,(float)j/tiers);
      if(j)p=hScale(p,d==4&&j%2?1.f:.78f,d==4?.94f:.83f);
      int style=clear?(d==5?14:(d==1?13:10+rng.i(3))):(d==4?2:1+rng.i(6));
      Finish win=wStyle(style,base[d]); win.col=win.col*rng.r(.78f,1.10f);
      wMass(p,y0,z,win,seed+j,nr,WM_PLAINTOP);
      for(auto &w:wWalls(p)){
        if(w.w<4)continue;
        MB f=wAt(w);
        f.st=steel;
        f.box({w.w*.5f,z-.43f,0},{w.w*.5f+.09f,.48f,.36f});
        if(clear||d==4||d==8||seed%4==0){
          if(d!=4||j==tiers-1){
            float len_=w.w*(seed%3?.64f:.94f);
            f.st=light;
            f.box({w.w*.5f,z-.47f,.4f},{len_*.5f,.081f,.048f});
          }
        }
        if(!nr&&height<65)continue;
        float H=z-y0;
        if(clear||d==4)hFrame(w,d,seed,y0,z,nr,j==tiers-1);
        if(d==4||d==2||d==8||d==11){
          for(float level=y0+4.f;level<z-2;level+=d==4?3.5f:6.8f){
            float len_=w.w*(.57f+.38f*rng.f()),x=rng.r(len_*.5f,w.w-len_*.5f);
            f.st=steel;
            f.box({x,level,.52f},{len_*.5f,.18f,.76f});
            if(nr){
              f.box({x,level+.82f,1.24f},{len_*.5f,.053f,.043f});
              for(float u=x-len_*.5f;u<x+len_*.5f;u+=3.8f)f.box({u,level+.5f,1.24f},{.04f,.36f,.04f});
              if(d==4&&len_>12&&rng.chance(.65f)){
                for(int k=0;k<6;k++){
                  f.st=S(k%3==0?0xc88071:k%3==1?0x446482:0xa3a298,M_CLOTH,.89f);
                  f.box({x-2.6f+k*.91f,level+.61f,1.34f},{.34f,.45f,.044f},16);
                }
              }
            }
          }
        }
        if(nr&&d==6&&w.w>12)for(float yy=y0+2;yy<z-2;yy+=6){
          f.st=S(0x143c34,M_METAL,.52f);f.box({w.w*.5f,yy,.65f},{w.w*.47f,.5f,.8f});
          for(float q=2;q<w.w-1;q+=3){
            f.st=S(q<5?0x389450:0x5f9734,M_LEAF,.63f,.012f);
            f.ball({q,yy+1.12f,1},{1.85f,rng.r(1.22f,2.24f),1},6,4);
          }
        }
      }
    }
    vec3 crown=hCentre(p,height+CURB);
    m.st=steel;m.box(crown+vec3{0,1.4f,0},{3.1f,1.42f,2.6f});
    if(nr){
      m.st=S(0x434752,M_CORRUGATE,.66f);
      for(int k=0;k<3;k++)m.box(crown+vec3{-3+k*2.7f,.87f,4.2f},{1.13f,.87f,1.3f});
    }
    if(height<200 && fabsf(polyArea(p))>225)hRoofIdentity(m,crown,height,d,seed,nr);
    if(seed%3||height>75)hSpire(m,crown,7+height*.09f,0xff4332,nr);
  }
  // Start with a polygon from the road survey, split it into smaller plots
  // with passages between clusters. Upper storeys share the same lot seed.
  void halParcel(const Block &b,const Poly &parcel,int piece,bool nr){
    int seed=b.id*67+piece*7+241;
    vec3 mid=hCentre(parcel);
    int d=districtAt(mid);
    if(d>DS_DROWNED_QUARTER)return; // reclaimed parcels use their own authored block kit
    Rng rng(seed);
    float x0=1.e7f,x1=-1.e7f,z0=1.e7f,z1=-1.e7f;
    for(auto v:parcel){x0=std::min(v.x,x0);x1=std::max(v.x,x1);z0=std::min(v.y,z0);z1=std::max(v.y,z1);}
    const float width=x1-x0,depth=z1-z0;
    bool quad=parcel.size()==4&&fabsf(polyArea(parcel))>width*depth*.998f;
    if(quad&&hMonument(b.i,b.n,parcel,seed,nr))return;
    const auto &lease=HCPD::precincts[d];
    const bool stationBlock=quad&&b.i==lease.avenue&&b.n==lease.street;
    if(d==DS_SPAN){
      if(stationBlock)hPrecinct(d,(z0+z1)*.5f+1.55f,nr);
      return;
    }
    bool port=d==7||d==10||d==3;
    int nx=quad?std::max(1,int(roundf(width/(d==4?67.f:port?60.f:49.f)))):1;
    int nz=quad&&depth>67?std::max(2,int(roundf(depth/56))):1;
    static constexpr float height[]={147,82,52,31,96,124,71,26,48,20,19,45};
    for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
      float ax=x0+i*width/nx,az=z0+j*depth/nz,bx=x0+(i+1)*width/nx,bz=z0+(j+1)*depth/nz;
      float gap=port?5.3f:d==0?2.3f:1.55f;
      Poly p=quad?wRect(ax+(i?gap:0),bx-(i<nx-1?gap:0),az+(j?gap:0),bz-(j<nz-1?gap:0)):parcel;
      auto c=hCentre(p);
      int id=seed*13+i+j*4;
      bool precinct=stationBlock && i==lease.column && j==nz-1;
      if(quad&&((d==6&&id%5==1)||id%47==11||(d==10&&id%3==2)||(d==7&&id%4==1))){
        if(precinct)hPrecinct(d,p[0].y,nr);else hCourt(p,d,nr,id);
        continue;
      }
      if(quad&&d!=4&&d!=7&&id%3!=0){
        float bevel=std::min({(bx-ax)*.13f,(bz-az)*.14f,d==0?6.f:3.f});
        if(id%2)p=clipPoly(p,{p[0].x+bevel,p[0].y},{1,1});
        else p=clipPoly(p,{p[2].x-bevel,p[2].y},{-1,-1});
      }
      float top=height[d]*rng.r(.44f,1.31f);
      if(!quad)top=std::min(66.f,top);
      if(d==11)top*=.72f;
      float base=std::max(8.f,std::min(top,rng.r(11,24)));
      unsigned wall[]={0x354e6c,0x5e243e,0x6a5246,0x623e32,0x956d59,0x55808e,0x385540,0x384459,0x395e66,0x4a4644,0x745345,0x4e5069};
      if(precinct){
        // Consume the same parcel draws to preserve adjacent shopfronts.
        if(!port&&d!=0&&d!=5)rng.i(6);
        if(!port&&top>base+5&&d!=4)rng.r(.68f,.9f);
        hPrecinct(d,az+(j?gap:0),nr);
        continue;
      }
      auto frame=beginStructure(p,!port && top>base+5?top:base);
      wMass(p,0,base,wStyle(port?3:(d==0||d==5?13:rng.i(6)),wall[d]),id,nr,WM_PLAINTOP);
      for(auto &w:wWalls(p)){
        if(w.w<3.6f)continue;
        bool outside=(!i&&w.n.x<-.6f)||(i==nx-1&&w.n.x>.6f)||(!j&&w.n.z<-.6f)||(j==nz-1&&w.n.z>.6f);
        if(!outside)continue;
        int code=id+int(w.n.x*4+w.n.z*7);
        hArcade(w,d,code,base,nr);
        hBoroughFace(w,d,code,base,nr);
      }
      if(port){
        if(quad && bx-ax>36 && bz-az>32 && id%3!=0){
          MB f=mb();hIndustryRoof(f,c+vec3{0,CURB+base,0},d,id,nr);
        }else hIndustry(c,base,d,id,nr);
        finishStructure(frame);
        continue;
      }
      if(top>base+5){
        auto tower=hScale(p,d==4?.96f:rng.r(.68f,.9f),d==0?.79f:.85f);
        hTower(tower,d,id,base,top,nr);
      }else if(nr)wRoof(p,base,id,nr);
      finishStructure(frame);
    }
  }
  void hIndustry(vec3 c,float y,int d,int id,bool nr){
    MB m=mb();c.y=y+CURB;
    Finish iron=S(0x513f36,M_STEEL,.51f,0,.62f), rail=S(0x967555,M_METAL,.43f,0,.68f);
    if(d==7||id%3==0){
      m.st=rail;
      for(float x:{-4.f,4.f}){
        m.st=iron;m.box(c+vec3{x,1.3f,0},{1.6f,1.3f,4.6f});
        m.st=rail;
        if(nr)for(int j=0;j<4;j++)m.cyl(c+vec3{x,2.52f,j*2.15f-3},c+vec3{x,2.85f,j*2.15f-3},.86f,.86f,10);
      }
    }else{
      for(int j=0;j<2;j++){
        vec3 p=c+vec3{j?3.5f:-3.5f,0,0}; float h=6+(id*3+j*13)%16;
        m.st=iron;m.cyl(p,p+vec3{0,h,0},2.1f,1.6f,10);
        m.st=rail;
        for(int k=1;k<4;k++)m.cyl(p+vec3{0,h*k/4,0},p+vec3{0,h*k/4+.37f,0},2.12f,2.12f,10);
        m.st=S(hKey[d],M_GLOW,.5f,.61f);m.cyl(p+vec3{0,h,0},p+vec3{0,h+.25f,0},1.66f,1.66f,10);
        if(nr&&j==0)emit.push_back({2,p+vec3{0,h+.31f,0}});
      }
    }
  }
  void hCourt(const Poly &p,int d,bool nr,int id){
    auto c=hCentre(p,CURB); MB m=mb();
    if(d==7||d==10){
      for(int j=-1;j<=1;j++){
        int n=(id+4+j)%3+1;
        vec3 a=c+vec3{0,0,j*4.6f};
        if(nr)streetTag(solidBox(a-vec3{6,.1f,1.35f},a+vec3{6,2.8f*n,1.35f},SF_METAL),a,ST_CARGO);
        if(streetDown(a,ST_CARGO)){streetCrate(a,6,1.35f);continue;}
        for(int k=0;k<n;k++){
          vec3 q=a+vec3{0,1.4f+2.8f*k,0};
          m.st=S(k==0?0x365966:k==1?0x963c23:0x9e7235,M_CORRUGATE,.67f,0,.25f);
          m.box(q,{6,1.395f,1.35f});
          if(nr){
            m.st=S(0x37383a,M_METAL,.47f,0,.53f);
            for(float x:{-5.92f,5.92f})for(float z:{-1.32f,1.32f})m.box(q+vec3{x,0,z},{.13f,1.4f,.095f});
            decal(m,q+vec3{-4,0,1.37f},{4,0,0},{0,.8f,0},hTrade[2*d],.04f);
          }
        }

      }
      return;
    }
    for(float side:{-1.f,1.f}){
      vec3 a=c+vec3{side*6.8f,0,0};
      if(nr)solidBox(a-vec3{1.46f,0,8.4f},a+vec3{1.46f,.64f,8.4f},SF_CONCRETE);
      m.st=S(0x45473c,M_STONE,.77f);m.box(a+vec3{0,.32f,0},{1.46f,.32f,8.4f});
      for(float sign:{-1.f,1.f})for(int seg=-2;seg<=2;seg++){
        vec3 seat=a+vec3{sign*1.68f,0,seg*3.36f};
        if(nr)streetTag(solidBox(seat-vec3{.22f,0,1.68f},seat+vec3{.22f,.64f,1.68f},SF_CONCRETE),seat,ST_PLANTER,true);
        if(streetDown(seat,ST_PLANTER)){streetRemnant(seat,{0,0,1},1.66f,true);continue;}
        m.st=S(0x696b6a,M_STONE,.68f);m.box(seat+vec3{0,.32f,0},{.22f,.32f,1.676f});
        m.st=S(hFill[d],M_GLOW,.3f,.26f);m.box(seat+vec3{0,.48f,0},{.25f,.042f,1.676f});
      }
      for(int j=-1;j<=1;j++){
        if(nr)put(PR_TREE_A+(j+1)%3,a.x,a.z+j*6,0,.75f);
        else{m.st=S(0x284837,M_LEAF,.63f);m.ball(a+vec3{0,5,j*6.f},{2.8f,3.8f,2.8f},6,4);}
      }
      if(nr)lights.push_back({a+vec3{0,2,0},rgb(hFill[d])*3,9,{},0});
    }
  }
  // Individually surveyed buildings. The terminal, lock gate and bridge use
  // separate waterfront placements. Their silhouettes survive the LOD switch.
  bool hMonument(int i,int n,const Poly &p,int seed,bool nr){
    int d=i==13&&n==41?0:i==16&&n==43?1:i==11&&n==38?2:i==7&&n==39?3:i==19&&n==40?4:
          i==19&&n==47?5:i==11&&n==48?6:i==7&&n==35?7:i==1&&n==41?10:i==20&&n==35?11:-1;
    if(d<0)return false;
    MB m=mb();
    auto c=hCentre(p,CURB); float span=0,dep=0;
    for(auto v:p){span=std::max(span,2*fabsf(v.x-c.x));dep=std::max(dep,2*fabsf(v.y-c.z));}
    Finish steel=S(0x31404c,M_METAL,.31f,0,.72f),beige=S(0x988577,M_STEEL,.46f,0,.42f),
      lit=S(hKey[d],M_GLOW,.38f,.55f), cool=S(hFill[d],M_GLOW,.38f,.49f);
    if(d==6){
      hCourt(p,d,nr,seed);
      float r=std::min(span,dep)*.48f;
      m.st=steel;
      const int N=24;
      auto q=[&](int j,int k){
        float a=(j+.5f*(k%2))*TAU/N,ph=k*PI/14;
        return c+vec3{r*cosf(a)*cosf(ph),9+r*sinf(ph),r*sinf(a)*cosf(ph)};
      };
      for(int j=0;j<N;j++){
        vec3 a=q(j,0),foot=a-vec3{0,9,0},other=q(j+1,0),chord=other-a;
        if(nr){
          if(halJobClear(foot.x,foot.z,1.f))
            streetTag(solid(SOL_CYL,foot,{.26f,0,.26f},0,foot.y,a.y,a.y,SF_METAL,true),foot,ST_DOME,true);
          streetTag(solid(SOL_BOX,(a+other)*.5f,{len(flat(chord))*.5f,0,.26f},atan2f(chord.z,chord.x),
                          a.y-.22f,a.y+.22f,a.y+.22f,SF_METAL,true),foot,ST_DOME,true);
        }
        if(streetDown(foot,ST_DOME)){
          streetRemnant(foot,norm(chord),.26f,false);
          continue;
        }
        m.st=cool;m.cyl(a,other,.22f,.22f,5,false);
        m.st=steel;m.cyl(foot,a,.26f,.26f,6);
        for(int k=0;k<7;k++){
          vec3 t=q(j,k),b=q(j+1,k),u=q(j,k+1),v=q(j+1,k+1);
          m.st=S((j+k)%3?0x23584a:0x388053,M_METAL,.12f,.09f,.8f);
          m.quad(b,t,u,v);
          m.st=k%3?steel:lit;m.cyl(t,b,.105f,.105f,5,false);
          m.st=j%4?steel:cool;m.cyl(t,u,.12f,.12f,5,false);
          if(nr){m.st=steel;m.cyl(k%2?t:b,k%2?v:u,.076f,.076f,4,false);}
        }
      }

      if(nr)for(int j=0;j<6;j++){
        float a=TAU*j/6;
        if(streetDown(q(j*4,0)-vec3{0,9,0},ST_DOME))continue;
        // A damp green court with cyan rib lights. Missing ribs stay dark.
        vec3 axis{cosf(a),0,sinf(a)};
        m.st=steel;m.cyl(c+axis*r+vec3{0,6,0},c+axis*r+vec3{0,7.5f,0},.41f,.41f,8);
        m.st=j%2?lit:cool;m.cyl(c+axis*r+vec3{0,6.14f,0},c+axis*r+vec3{0,7.29f,0},.422f,.422f,8);
        lights.push_back({c+axis*(r-.55f)+vec3{0,6.45f,0},rgb(j%2?0x9fe953:0x4bdaca)*8.55f,
                          15,{},0,{0,.52f,0},false,.87f});
      }
      return true;
    }
    float y=d==2?13:d==7?10:17;
    auto frame=beginStructure(p,d==0?258:d==1?116:d==5?183:d==4?110:d==11?61:y);
    wMass(p,0,y,wStyle(d==0||d==5?13:2,0x454451),seed,nr,WM_PLAINTOP);
    for(auto &w:wWalls(p)){
      hArcade(w,d,seed+int(w.n.x*4+w.n.z*7),y,nr);
      float sz=std::min(w.w*.68f,31.f);
      wBoard(w,(w.w-sz)*.5f,6.f,sz,sz*.19f,hPlace[d],.43f,nr,1.13f);
      // The marquee frames already have floodlight arms. Let the two edge
      // fittings graze the wall and carry the landmark colour along the roof.
      if(nr && sz>9){
        constexpr unsigned trim[]={0xffc664,0xff3361,0xff992b,0xff6419,0xffba70,0x93deff,
                                   0x9fec45,0xff9637,0x9fffe8,0xff8865,0xff7322,0xa176ff};
        constexpr unsigned rim[]={0xa3e5ff,0xbf78ff,0x65ece9,0xc0e2ff,0xffead1,0xb598ff,
                                  0x69ffd6,0x938fff,0x78edff,0xffedb5,0xe2edff,0xffb360};
        auto cornice=wAt(w);
        for(float side:{-1.f,1.f}){
          unsigned colour=side<0?trim[d]:rim[d];
          float centre=w.w*.5f+side*(sz*.5f+1.14f);
          float beam=y-5.8f;
          cornice.st=steel;
          cornice.box({centre,5.6f+beam*.5f,.46f},{.32f,beam*.5f,.57f},16);
          cornice.st=S(colour,M_GLOW,.38f,.34f);
          cornice.box({centre,5.6f+beam*.5f,1.052f},{.084f,beam*.45f,.04f},16);
          cornice.box({centre,5.68f,1.43f},{.39f,.075f,.49f});
          lights.push_back({wPt(w,centre,5.95f,1.94f),rgb(colour)*(side<0?13.f:8.f),13.f,
                            norm(vec3{0,1,0}-w.n*.22f),.76f,{},false,.78f});
        }
      }
    }
    auto at=[&](float x,float yy,float z){return c+vec3{x,yy,z};};
    if(d==0||d==5||d==1){
      float tall=d==0?258:d==1?116:183;
      hTower(hScale(p,d==1?.68f:d==0?.62f:.91f,d==5?.4f:.71f),d,seed,y,tall,nr);
      if(d==0){
        m.st=steel;m.cyl(at(0,tall,0),at(0,331,0),9,.46f,12);
        for(int j=0;j<8;j++){
          float a=j*TAU/8;
          m.st=steel;m.cyl(at(0,tall,0),at(32*cosf(a),tall+18,32*sinf(a)),.32f,.19f,6);
        }
        for(int j=0;j<3;j++){m.st=j==1?cool:lit;hRing(m,at(0,tall+16+2.2f*j,0),32-j*.3f,.63f,48);}
        // Suspended gold needles pick out the crown even at the distant LOD.
        for(int j=0;j<4;j++){
          float a=(j+.5f)*PI*.5f;
          vec3 radial{cosf(a),0,sinf(a)};
          vec3 foot=at(0,tall+20,0)+radial*31.4f;
          m.st=steel;m.cyl(foot,at(0,314,0)+radial*2.7f,.45f,.16f,5,false);
          m.st=S(0xffc666,M_GLOW,.34f,.44f);
          m.cyl(foot+radial*.42f,at(0,314,0)+radial*2.96f,.32f,.11f,5,false);
        }
        hSpire(m,at(0,330,0),18,0xff5921,nr);
      }else if(d==5){
        for(float s:{-1.f,1.f}){
          m.st=steel;m.box(at(s*span*.42f,102,0),{2.8f,92.f,dep*.22f});
          m.st=lit;m.box(at(s*span*.42f,102,dep*.221f),{.33f,92.f,.24f});
        }
      }else{
        for(auto&w:wWalls(hScale(p,.72f,.75f))){
          wBoard(w,w.w*.13f,20,w.w*.74f,50,{},.34f,nr,.9f,seed%8);
          wBoard(w,w.w*.21f,71,w.w*.58f,10,hPlace[1],.62f,nr,1.01f);
        }
        for(int j=0;j<4;j++){m.st=j==1?cool:lit;hRing(m,at(0,117+j*2,0),24-j*2,.48f);}
      }
    }else if(d==4){
      for(int k=-2;k<=2;k++){
        float x=span*k*.18f;
        Poly q=wRect(c.x+x-span*.072f,c.x+x+span*.072f,c.z-dep*.42f,c.z+dep*.42f);
        hTower(q,4,seed+k,y,110-abs(k)*16,nr);
      }
      for(int k=0;k<3;k++){
        m.st=steel;m.box(at(0,31+k*21,0),{span*.44f,2.8f,dep*.21f});
        m.st=cool;m.box(at(0,30+k*21,0),{span*.44f,.13f,dep*.212f});
      }
    }else if(d==2){
      for(int j=0;j<14;j++){
        float a=PI*j/14,b=PI*(j+1)/14;
        auto v=[&](float t,float x){return at(x,y+21*sinf(t),dep*.5f*cosf(t));};
        m.st=S(j%4==0?0x895836:0x36474c,M_METAL,.26f,0,.63f);
        m.quad(v(a,-span*.5f),v(a,span*.5f),v(b,span*.5f),v(b,-span*.5f));
        for(int k=-4;k<=4;k++){m.st=abs(k)==4?lit:steel;m.cyl(v(a,span*k/8),v(b,span*k/8),.3f,.3f,6,false);}
      }
      for(float s:{-1.f,1.f})for(int j=0;j<6;j++){
        m.st=j%2?beige:cool;m.box(at(s*span*.5f,y+2+j*2.8f,0),{.39f,1.29f,dep*(.49f-.011f*j*j)});
      }
    }else if(d==3||d==10){
      for(int k=-1;k<=1;k++){
        vec3 o=at(k*span*.26f,y,k*5);float h=(d==3?89:61)+k*12;
        m.st=S(0x663425,M_STEEL,.46f,0,.45f);m.cyl(o,o+vec3{0,h,0},7.5f,3.6f,16);
        for(int j=0;j<7;j++){
          float r=7.8f-j*.63f; m.st=j>4?lit:beige;
          m.cyl(o+vec3{0,h*j/7,0},o+vec3{0,h*j/7+1,0},r,r,16);
        }
        m.st=lit;hRing(m,o+vec3{0,h,0},3.7f,.51f,18);
        if(nr){
          vec3 lamp=o+vec3{0,15,7.12f};
          m.st=steel;m.box(lamp,{1.9f,.21f,1.25f});
          m.st=S(0xff8a30,M_GLOW,.43f,.65f);m.box(lamp+vec3{0,.23f,.58f},{1.37f,.08f,.52f});
          lights.push_back({lamp+vec3{0,.43f,.9f},rgb(0xff6623)*16,22,{0,1,-.28f},.84f,{},false,1.f});
        }
        if(nr)emit.push_back({2,o+vec3{0,h+.12f,0}});
      }
      m.st=steel;m.box(at(0,36,0),{span*.48f,2,5});
    }else if(d==7){
      for(int k=-1;k<=1;k++)hCrane(at(k*span*.31f,y,5),nr);
    }else{
      hTower(hScale(p,.42f,.6f),d,seed,y,61,nr);
      m.st=steel;m.cyl(at(0,61,0),at(0,79,0),12,10,8);
      m.st=lit;hRing(m,at(0,76,0),11,.34f);
      m.st=steel;m.cyl(at(0,79,0),at(0,122,0),12,.45f,8);
      for(float s:{-1.f,1.f}){
        m.st=cool;m.cyl(at(0,69,0),at(0,69,s*11.7f),5.4f,5.4f,24);
        m.st=steel;m.cyl(at(0,69,s*11.72f),at(0,69,s*11.78f),4.8f,4.8f,24);
        m.st=lit;m.cyl(at(0,69,s*11.9f),at(-2.7f,70,s*11.9f),.19f,.19f,5);
        m.cyl(at(0,69,s*11.9f),at(2.6f,72,s*11.9f),.15f,.15f,5);
      }
    }
    finishStructure(frame);
    return true;
  }
  void hCrane(vec3 o,bool nr){
    MB m=mb();m.X=mTrans(o);
    m.st=S(0xb45828,M_STEEL,.5f,0,.4f);
    for(float s:{-1.f,1.f}){
      m.cyl({s*6,0,0},{s*2,38,0},1.15f,1,6);
      m.cyl({s*6,0,-12},{s*2,38,0},.86f,.86f,6);
      m.box({s*2,37,12},{.46f,1.6f,37});
    }
    m.box({0,43,-5},{2.35f,8,2});
    m.box({0,38,-21},{4,4,5});
    m.st=S(0x6f8089,M_METAL,.4f,0,.74f);
    for(float z:{-24.f,24.f,48.f})m.cyl({0,50,-5},{0,38,z},.12f,.12f,6);
    m.cyl({0,36,36},{0,22,36},.14f,.14f,5);
    m.box({0,22,36},{2,.55f,1.5f});
    m.st=S(0xff8234,M_GLOW,.4f,.74f);m.box({0,38,49},{2.5f,.39f,.39f});
    if(nr)lights.push_back({o+vec3{0,35,46},rgb(0xff9b54)*14,44,{},0});
  }
  void hWatercraft(vec3 p,int k,bool nr){
    MB m=mb();m.X=mAt(p,.064f*(k%5-2));
    unsigned c=k<5?0x2defc8:0x747aff;
    m.st=S(0x252935,M_STEEL,.36f,0,.47f);
    m.box({0,.32f,0},{9,.8f,3.8f});
    m.st=S(0x665549,M_WOOD,.67f);m.box({0,1.15f,0},{9.27f,.12f,4.1f});
    m.st=S(0x404552,M_CORRUGATE,.66f);m.box({-.8f,2.7f,0},{6,1.44f,2.9f});
    m.st=S(0x393246,M_METAL,.33f,0,.75f);m.box({-.8f,4.24f,0},{6.7f,.13f,3.8f});
    for(float side:{-1.f,1.f}){
      m.st=S(0xffb661,M_GLOW,.5f,.28f);
      m.box({-.8f,2.8f,side*2.9f},{5.45f,.68f,.03f});
      if(nr)for(int j=-5;j<=4;j++){
        m.st=S(0x181b24,M_METAL,.4f);m.box({(float)j,2.8f,side*2.94f},{.048f,.72f,.06f});
      }
      m.st=S(c,M_GLOW,.37f,.61f);m.box({-.8f,4.25f,side*3.84f},{6.64f,.055f,.051f});
      decal(m,{-.8f-side*3,4.4f,side*2.8f},{6*side,0,0},{0,1,0},hTrade[k<5?16:22],.4f);
    }
    if(nr){solidBox(p+vec3{-9,-1,-4},p+vec3{9,1.27f,4},SF_WOOD);solidBox(p+vec3{-6.8f,1.27f,-3},p+vec3{5.2f,4.3f,3},SF_METAL);
      lights.push_back({p+vec3{4,3.7f,3.23f},rgb(c)*7,14,{},0});}
  }
  void halLocal(float x0,float x1,float z0,float z1,bool nearDetail){
    bool nr=nearDetail;
    auto owns=[&](vec3 p){return p.x>=x0&&p.x<x1&&p.z>=z0&&p.z<z1;};
    if(owns(transitPoint()))transferArch(nr);
    for(int i=0;i<ChromeArt::count;++i)if(owns(ChromeArt::sites[i].base))surgery(i,nr);
    for(int i=0;i<H_STOP_N;++i)if(owns(hStopPoint(i)))hAccess(i,nr);
    MB m=mb();
    const auto steel=S(0x28323e,M_METAL,.34f,0,.71f), grey=S(0x434d56,M_CONCRETE,.59f,0,.57f), light=S(0x3dfded,M_GLOW,.38f,.58f),amber=S(0xff952f,M_GLOW,.39f,.53f);
    // Homes above the market and the workshop facing the starter vehicle.
    if(owns(hDoorstep)){
      auto p=wRect(60,92,254,296);
      auto frame=beginStructure(p,45);
      wMass(p,0,14,wStyle(2,0x645152),832,nr,WM_PLAINTOP);
      hTower(wIn(p,1.f),2,832,14,45,nr);
      for(auto &w:wWalls(p)){
        hArcade(w,2,298,14,nr,true);
        if(w.n.z>.98f)wBoard(w,4,6.6f,23,4.4f,hPlace[2],.54f,nr,.69f);
        if(w.n.x>.98f)wBoard(w,11,6,16,6.7f,{},.46f,nr,1.f,5);
      }
      for(int k=0;k<5;k++){
        m.st=steel;m.box({74.f,13.f+k*3.5f,297.16f},{6,.13f,1.5f});
        m.st=amber;m.box({74.f,13.f+k*3.5f,298.68f},{5.96f,.033f,.045f});
        if(nr){
          m.st=steel;m.cyl({k%2?70.f:78.f,13.3f+k*3.5f,298.18f},{k%2?78.f:70.f,16.8f+k*3.5f,298.18f},.12f,.12f,6);
        }
      }
      if(nr)lights.push_back({{83,4.7f,299},rgb(0xff9538)*7,15,{},0});
      finishStructure(frame);
    }
    // The Curve. Double track over the length of the bazaar with a service
    // trough and suspended cable lines. Columns sit on the back of the kerb.
    for(int j=0;j<20;j++){
      float x=-156+32*j;
      if(!owns({x,0,312}))continue;
      m.st=grey;m.box({x,11.8f,312},{16,.62f,4.9f});
      for(float s:{-1.f,1.f}){
        m.st=steel;m.box({x,12,312+4.8f*s},{16,1.11f,.34f});
        m.box({x,12.76f,312+2.35f*s},{16,.4f,.55f});
        m.st=j%4==0?amber:light;m.box({x,11.37f,312+5.17f*s},{15.8f,.056f,.042f});
        if(nr){
          m.st=steel;
          for(float z:{1.f,2.f})m.cyl({x-16,11.2f,312+s*z},{x+16,11.2f,312+s*z},.13f,.13f,7,false);
          m.st=amber;m.box({x,10.99f,312+s*3.1f},{3.74f,.068f,.19f});
          // Match the broad amber fixtures above the market with directed pools.
          lights.push_back({{x,10.68f,312+s*3.1f},rgb(j%4==0?0xffdb94:0xffae56)*11.8f,
                            20,{.08f,-1,s*.22f},.63f,{1.42f,0,0},false,.86f});
        }
      }
      bool clear=true;
      for(int i=0;i<AV_N;i++)if(fabsf(x-avX(i))<avHW(i)+6)clear=false;
      if(!clear)continue;
      for(float s:{-1.f,1.f}){
        vec3 p{x,CURB,312+s*8.15f};
        if(!halJobClear(p.x,p.z,2.3f)||fabsf(x-79)<14)continue;
        if(nr)streetTag(solid(SOL_CYL,p,{.55f,0,.55f},0,0,7.5f,7.5f,SF_CONCRETE),p,ST_COLUMN);
        if(streetDown(p,ST_COLUMN)){
          streetRemnant(p,{1,0,0},.45f,true);
          m.st=grey;
          m.cyl(p+vec3{0,10.48f,-s*4.44f},p+vec3{0,11.45f,-s*5.7f},.66f,.93f,8);
          m.cyl(p,p+vec3{0,.168f,.054f},.48f,.33f,8);
          continue;
        }
        m.st=grey;m.cyl(p,p+vec3{0,7.3f,0},.49f,.65f,10);
        m.cyl(p+vec3{0,7.15f,0},p+vec3{0,11.45f,-s*5.7f},.72f,.93f,8);
        m.st=amber;m.cyl(p+vec3{0,1.04f,0},p+vec3{0,1.12f,0},.56f,.56f,10);

      }
    }
    // District connectors pass well above road, foot and stunt clearances.
    for(auto at:{vec3{320,54,-58},vec3{320,79,61},vec3{460,47,63},vec3{690,36,-266},vec3{1110,39,-605},vec3{1110,57,62}}){
      if(!owns(at))continue;
      auto c=hFill[districtAt(at)];
      m.st=steel;m.box(at,{32,2.8f,3.3f});
      m.st=S(c,M_GLOW,.4f,.23f);
      m.box(at,{32,1.28f,3.34f});
      if(nr)for(int j=-8;j<9;j++){m.st=steel;m.box(at+vec3{j*3.4f,0,0},{.072f,2.77f,3.38f});}
    }
    // The customs gantries are carried by the existing bridge pylons. They
    // span the full width of the causeway with no new columns on the road.
    for(float x:{-1220.f,-916.f}){
      if(!owns({x,0,0}))continue;
      streetInspection(m,x,nr);
      m.st=steel;
      m.box({x,15.14f,0},{1.37f,1.31f,23.2f});
      for(float t:{-1.f,1.f}){
        m.st=grey;wBeam(m,{x,16.3f,14.f*t},{x,23.2f,23.2f*t},.56f,.68f);
        m.st=S(0xff3d3d,M_GLOW,.31f,.62f);
        m.box({x,14.14f,15.65f*t},{1.39f,.075f,6.42f});
        m.st=steel;
        m.box({x,16.9f,0},{1.42f,2.01f,9.95f});
        decal(m,{x+1.448f*t,15.09f,t*9.64f},{0,0,-t*19.28f},{0,3.55f,0},hZone[9],.41f);
        if(nr)for(int j=-4;j<=4;j++){
          float z=j*4.68f;
          m.st=grey;m.box({x+t*1.14f,13.55f,z},{.17f,.37f,.33f});
          m.st=S(j%3==0?0xff5541:0x4effcb,M_GLOW,.28f,.56f);
          m.box({x+t*1.32f,13.57f,z},{.042f,.142f,.22f});
        }
      }
      if(nr)for(float t:{-1.f,1.f})
        lights.push_back({{x,12.95f,t*8},rgb(t<0?0xffcdaa:0xcfedff)*13.2f,
                          22,{0,-1,0},.69f,{0,0,1.4f},false,.93f});
    }
    // Lantern chains hanging from the overhead double track above Lowmarket.
    // The ropes follow the underside of the deck, never the driving lanes.
    if(nr)for(int i=0;i<20;i++){
      float x=-156+32*i;
      if(!owns({x,0,312}))continue;
      for(float side:{-1.f,1.f}){
        auto point=[&](float t){return vec3{x-16+32*t,11.02f-1.06f*sinf(t*PI),312+side*4.73f};};
        for(int j=0;j<12;j++){
          m.st=steel;m.cyl(point(j/12.f),point((j+1)/12.f),.032f,.032f,4,false);
          if(!(j%2))continue;
          auto p=point(j/12.f)-vec3{0,.39f,0};
          m.st=steel;m.cyl(p-vec3{0,.34f,0},p+vec3{0,.41f,0},.128f,.128f,6);
          m.st=S((j+i)%3?0xff4b2d:0xffbb4e,M_GLOW,.44f,.53f);
          m.ball(p,{.24f,.32f,.24f},8,5);
        }
      }
    }
    // The Harp. Bright stays outline the crossing even in sea fog.
    for(float x:{-1220.f,-916.f})for(float s:{-1.f,1.f}){
      vec3 p{x,0,s*23.2f};if(!owns(p))continue;
      m.st=grey;m.cyl(p-vec3{0,5,0},p+vec3{0,107,0},2.4f,1.07f,8);
      m.st=steel;m.cyl(p+vec3{0,68,0},p+vec3{0,79,-s*23.2f},1.6f,1.6f,8);
      m.st=S(0xff3527,M_GLOW,.38f,.78f);
      m.cyl(p+vec3{0,98,0},p+vec3{0,110,0},1.12f,.61f,8);
      for(int j=-6;j<=6;j++)if(j){
        float spread=17*j;
        vec3 a=p+vec3{0,76+abs(j)*4.f,0},b=p+vec3{spread,0,0};
        m.st=S(abs(j)%3?0xff392b:0xffe6d9,M_GLOW,.41f,.39f);
        m.cyl(a,b,.115f,.115f,5,false);
        if(nr)lights.push_back({b+vec3{0,3,-s*3},rgb(0xff4728)*5,14,{},0});
      }
    }
    int seq=0;
    for(float x:{-695.f,-547.f,-320.f,-100.f,41.f,900.f,1050.f,1210.f,1380.f,1510.f}){
      vec3 p{x,WATER_Y,x<200?-271.f:459.f};
      if(owns(p))hWatercraft(p,seq,nr);
      seq++;
    }
    // Lock plant above the north inlet. The roadway remains open.
    if(owns({-381,0,-276})){
      for(float z:{-302.f,-250.f}){
        m.st=steel;m.box({-381,13,z},{15,1.25f,1.12f});
        for(float s:{-1.f,1.f}){
          vec3 a{-381+s*14.5f,0,z};
          m.st=steel;m.box(a+vec3{0,8,0},{.78f,9,.78f});
          m.st=light;m.box(a+vec3{0,9,0},{.81f,5,.81f});
          if(nr)lights.push_back({a+vec3{-s*1.12f,7,0},rgb(s<0?0x56fbd9:0x90d6ff)*6.8f,
                                  14,{},0,{0,.92f,0},false,.69f});
          if(nr&&halJobClear(a.x,a.z,1.3f))solidBox(a-vec3{.78f,0,.78f},a+vec3{.78f,17,.78f},SF_METAL);
        }
        for(float s:{-1.f,1.f})decal(m,{-381-s*6,11.84f,z+s*1.14f},{s*12,0,0},{0,2.26f,0},hPlace[8],.54f);
      }
    }
    // Roadside furniture shares instanced meshes. Don't decorate a host,
    // a mission landing, a rail entry, an actual intersection or a crossing.
    if(!nr)return;
    for(int k=0;k<(int)gMap.road.size();k++){
      auto&r=gMap.road[k]; vec3 a=r.p.front(),b=r.p.back(),mid=(a+b)*.5f;
      if(!owns(mid))continue;
      float L=len(b-a);
      vec3 u=norm(b-a),v{-u.z,0,u.x};
      if(fabsf(u.x*u.z)>.02f)continue;
      for(float s:{-1.f,1.f}){
        float yaw=atan2f(-s*v.z,-s*v.x);
        int n=std::max(1,int((L-30)/31));
        for(int j=0;j<n;j++){
          float off=L*(j+.5f)/n;
          vec3 q=a+u*off+v*(s*(r.hw+.94f));q.y=CURB;
          if(!halJobClear(q.x,q.z,3.f)||halNearStop(q.x,q.z,3)||len(q-transitPoint())<7||len(q-hDoorstep)<20)continue;
          if(fabsf(q.z-312)<21&&q.x>-180&&q.x<479)continue;
          if(fabsf(q.z)<50&&q.x<-770&&q.x>-1300)continue;
          if(!halLand(q.x,q.z))continue;
          int d=districtAt(q),id=(j+k*17+(s>0?13:0))%19;
          if(d>DS_DROWNED_QUARTER)continue; // the quays have their own lanterns and street equipment
          put(PR_LAMP,q.x,q.z,yaw);
          vec3 t=q+u*4.8f;
          if(!halJobClear(t.x,t.z,2.3f)||!halLand(t.x,t.z))continue;
          if(d==6||id==0)put(PR_TREE_A+id%3,t.x,t.z);
          else if(id<9)put(id%3==0?PR_TRASH:id%3==1?PR_HYDRANT:PR_BENCH,t.x,t.z,yaw);
          else if(id==10||id==11){
            emit.push_back({2,t+vec3{0,.23f,0}});
            m.st=steel;m.box(t,{.47f,.025f,.52f});
          }
        }
      }
    }
  }
