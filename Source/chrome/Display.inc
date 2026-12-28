namespace Chrome {
static constexpr unsigned mint=0x65f7dd, sun=0xffbd66, white=0xeff9ff, dim=0x9db6c3, navy=0x07121e;
static vec4 color(unsigned rgb,float a=1){return Ink::C(rgb,a);}
static void glyph(int k,float x,float y,float s,unsigned c){
  auto stroke=[&](float a,float b,float d,float e,float w=1.5f){ink.line({x+a*s,y+b*s},{x+d*s,y+e*s},w*s,color(c));};
  auto ring=[&](float r){ink.ring(x,y,r*s,1.35f*s,color(c));};
  if(k==LENS){
    for(int j:{-1,1}){stroke(-12,0,-5,6*j);stroke(-5,6*j,5,6*j);stroke(5,6*j,12,0);}
    ring(3.2f);ink.disc(x,y,1*s,color(c));
  }else if(k==CLOCK){
    ink.arc(x,y,s*10,s*1.6f,-2.8f,1.32f,color(c));stroke(0,-6,0,0);stroke(0,0,4,2);
    for(int j=0;j<3;j++)stroke(-13+j*2,-1+j*4,-5+j,-1+j*4);
  }else if(k==EDGE){
    for(int j:{-1,1}){stroke(3*j,-11,3*j,6);stroke(3*j,-11,8*j,-3);stroke(8*j,-3,8*j,4);stroke(8*j,4,3*j,10);}
  }else if(k==TENDON){
    for(int j:{-5,1,7}){stroke(-9,j+2,0,j-3);stroke(0,j-3,9,j+2);}
  }else if(k==WEAVE){
    for(int j:{-1,1}){stroke(0,-10,9*j,-7);stroke(9*j,-7,7*j,5);stroke(7*j,5,0,11);stroke(0,-5,5*j,-3);stroke(5*j,-3,0,5);}
  }else{
    ring(3);for(int i=0;i<6;i++){float a=i*PI/3,b=a+.46f;stroke(4*cosf(a),4*sinf(a),11*cosf(b),11*sinf(b));}
  }
}
static const char* responseName(int k){
  return k==Responders::MED?"TRAUMA":k==Responders::FIRE?"FIRE":"RECOVERY";
}
static void terminal(GLuint fb,int pw,int ph){
  ink.begin(fb,pw,ph);
  auto money=[](long n){return "$"+commas(n);};
  auto &s=panel;
  int i=s.tab?LENS:s.row;
  const auto &m=stock[i];
  unsigned accent=s.tab?mint:m.color;
  float x=(ink.W-964)*.5f,y=(ink.H-572)*.5f;
  bool pad=Gamepad::connected;
  auto text=[&](float a,float b,const std::string &str,float z,unsigned c=white,int align=-1,Face font=FN_CAPS){
    ink.text(font,z,x+a,y+b,color(c),str,align);
  };
  auto box=[&](float a,float b,float w,float h,unsigned c,float alpha=1){
    ink.box(x+a,y+b,w,h,2,color(c,alpha));
  };
  auto fit=[&](float a,float b,const std::string& str,float z,float w,unsigned c,Face f=FN_CAPS){
    ink.fit(f,z,x+a,y+b,color(c),str,w);
  };
  ink.box(0,0,ink.W,ink.H,0,color(0x020914,.60f));
  ink.shade(x-2,y-2,968,576,10,26,color(0,.70f));
  ink.box(x,y,964,572,7,color(0x091725,.99f),color(0x050e19,.98f),1,color(0x31505f));
  box(0,0,212,3,accent);
  ink.stripes(x+217,y,53,3,1,5,color(accent),color(navy));
  for(int j=0;j<5;j++) box(31+j*6,28-(j%3)*4,3,14+(j%3)*8,accent);
  text(73,35,"LIVEWIRE",26,white,-1,FN_STEN);
  text(231,35,s.site<0?"PERSONAL LINK":"PATCH  /  "+std::string(ChromeArt::name(s.site)),15,accent);
  text(932,36,money(hero.cash),24,white,1,FN_DIN);
  box(32,68,900,42,0x102336);
  for(int j=0;j<2;j++){
    float a=32+208*j;
    if(j==s.tab){box(a,68,206,42,accent,.13f);box(a,108,206,2,accent);}
    text(a+103,89,j?"02    CITY WIRE":"01    CHROME",16,j==s.tab?accent:dim,0);
  }
  text(915,89,pad?"D-PAD LEFT / RIGHT     SWITCH TAB":"A  /  D      SWITCH TAB",13,dim,1);
  box(555,132,1,350,0x284152);
  if(!s.tab){
    for(int j=0;j<PARTS;++j){
      float a=132+j*59;
      auto &d=stock[j];
      bool installed=rig.owned&(1<<j),on=rig.enabled&(1<<j);
      if(i==j){box(32,a,496,52,d.color,.125f);box(32,a,3,52,d.color);}
      else box(32,a+51,496,1,0x132937);
      glyph(j,x+65,y+a+26,1,d.color);
      text(95,a+16,d.socket,11,dim);
      text(95,a+35,d.name,20,i==j?d.color:white,-1,FN_BODY);
      text(510,a+26,installed?(on?"LINKED":"OFF"):money(d.price),16,installed?(on?d.color:dim):white,1);
    }
    for(int j=0;j<11;++j)box(587+j*34,130,1,108,0x183142,.64f);
    for(int j=0;j<4;++j)box(587,130+j*34,341,1,0x183142,.64f);
    float a=s.menuT*.45f;
    ink.ring(x+757,y+182,48,1,color(accent,.3f));
    for(int j=0;j<3;j++)ink.arc(x+757,y+182,49,2,a+j*TAU/3,a+j*TAU/3+.78f,color(accent));
    if(s.pulse>0){
      ink.ring(x+757,y+182,49+32*(1-s.pulse),2,color(accent,.72f*s.pulse));
      box(32,132+i*59,496,52,accent,.19f*s.pulse);
    }
    glyph(i,x+757,y+182,2.38f+.25f*s.pulse,accent);
    if(i>0&&s.site>=0&&(rig.owned&(1<<i))){
      box(583,131,112,23,0x0e2131);
      text(639,142,pad?"Y    REPLAY":"SPACE    REPLAY",12,accent,0);
    }
    text(587,269,m.name,31,white,-1,FN_STEN);
    text(588,300,m.effect,15,accent);
    int line=0;for(auto &ln:ink.wrap(FN_BODY,18,m.detail,340))text(588,333+23*line++,ln,18,white,-1,FN_BODY);
    bool owned=rig.owned&(1<<i);
    std::string action=owned?((rig.enabled&(1<<i))?"Disable module":"Enable module"):
      s.site<0?"Route to nearest clinic":(s.buying?"Confirm   ":"Install   ")+money(m.price);
    box(588,421,342,43,s.buying?sun:accent);
    text(759,442,(pad?"A    /    ":"ENTER    /    ")+action,16,navy,0);
    if(!s.feedback.empty())text(759,482,s.feedback,14,white,0);
    else if(LC::mission)text(759,482,"Changes save after this story mission",14,dim,0);
  }else{
    auto pin=[&](int row,float a,const std::string& name,vec3 p,unsigned c){
      const bool active=row==s.row;
      if(active){box(32,a,499,38,c,.14f);box(32,a,3,38,c);}
      else box(32,a+37,499,1,0x1b2b39);
      fit(49,a+20,name,17,388,active?c:white,row<3?FN_CAPS:FN_BODY);
      if(row!=2 || len2(p-hero.p)>.001f)text(515,a+20,fmt("%.0f m",len(flat(hero.p-p))),14,active?c:dim,1,FN_DIN);
    };
    int k=s.nearest();vec3 cart=NightMarket::nearest(hero.p);
    pin(0,129,"Clinic   /   "+std::string(ChromeArt::name(k)),ChromeArt::point(k),mint);
    pin(1,169,"Vendor   /   Night set   $3",cart,sun);
    int show=LightWalk::closest(false);
    const auto *spot=show<0?nullptr:&LightWalk::atlas[show];
    auto walk=fmt("Light Walk   %02d / %02d    /    %s",LightWalk::count(),DS_COUNT,spot?LightWalk::programs[spot->district].name:"OFFLINE");
    pin(2,209,walk,spot?spot->p:hero.p,0xeb93ff);
    for(int j=0;j<int(Wire::feed.size());++j)pin(j+3,249+40*j,Wire::feed[j].headline,Wire::feed[j].at,0x8acaff);
    if(Wire::feed.empty()){
      text(50,279,"No new calls. Listening to dispatch.",17,dim,-1,FN_BODY);
      for(int j=0;j<68;++j){
        float q=std::max(0.f,1.f-fabsf(j-std::fmod(s.menuT*21,88.f)+10)*.10f);
        float v=2.f+q*(14.f+12.f*sinf(j*3.4f+s.menuT*4));
        box(51+j*6.6f,314-v,3,2*v,mint,.28f+q*.5f);
      }
      text(50,384,"LIGHT WALK",14,0xeb93ff);
      text(50,412,"Scan street art on foot to collect district stamps.",17,white,-1,FN_BODY);
      text(50,438,"One per district. Earn $120 for the last stamp.",16,dim,-1,FN_BODY);
    }
    text(587,148,"WEATHER   /   "+std::string(Wire::skyName()),15,mint);
    if(!front.sky)text(587,176,"Next   /   "+std::string(Wire::weather[(rig.phase+1)%6].name),16,dim,-1,FN_BODY);
    box(587,199,342,1,0x29414e);
    text(587,226,"FIELD REPORTS",23,white,-1,FN_STEN);
    text(928,226,fmt("%03d",rig.cases),23,mint,1,FN_DIN);
    text(587,263,pad?"VIEW + LB    /    SCAN ON FOOT":"I    /    SCAN ON FOOT",15,mint);
    text(587,292,"Scan within 32 m of an active call.",17,white,-1,FN_BODY);
    text(587,314,"Earn $60 per report, $150 every fifth.",17,white,-1,FN_BODY);
    int line=0;for(auto &call:responders.calls)if(call.active()){
      float b=344+line++*23;
      text(588,b,responseName(call.kind),14,dim);
      text(928,b,call.flagged?"FILED":fmt("%.0f m   /   LIVE",len(hero.p-call.site)),14,call.flagged?dim:sun,1);
    }
    if(!line)text(588,347,"No local units on call",16,dim,-1,FN_BODY);
    box(588,421,342,43,mint);
    text(759,443,pad?"A    /    SET MAP PIN":"ENTER    /    SET MAP PIN",16,navy,0);
    if(s.row>=3&&s.row-3<int(Wire::feed.size())){auto &q=Wire::feed[s.row-3];text(759,482,fmt("%s    /    %ds ago",DS_NAME[districtAt(q.at)],int(gTime-q.stamp)),13,dim,0);}
    else if(!s.feedback.empty())text(759,482,s.feedback,14,dim,0);
    else if(s.row==2)text(759,482,spot?(spot->seen()?"District archived. Explore another district.":"Face the art and scan within 14 m   /   $20+"):"Check near a district station",14,dim,0);
    else text(759,482,s.row==1?"Heal 40% and cool your implants for 45s":"Walk up to the PATCH counter to install",14,dim,0);
  }
  box(32,503,900,1,0x263e50);
  text(32,536,rig.crash?"OVERLOAD":"NEURAL LOAD",14,rig.crash?sun:dim);
  for(int j=0;j<20;j++)box(164+j*8,530,6,12,j<rig.strain*.2f?(j>14?sun:mint):0x243b4c);
  if(s.tab)text(352,536,pad?"D-PAD    Select":"W  /  S    Select",14,dim);
  else text(352,536,pad?"VIEW + LB   Scan      VIEW + RB   Reflex      Fists   Blades":"I   Scan       U   Reflex       1   Blades",14,dim);
  text(930,536,pad?"B   Back":"ESC   Back",14,white,1);
  ink.flush();
}

#include "chrome/Optics.inc"
}
