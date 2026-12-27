#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::chipClips(){
  // A compact commuter with banked rectangular optics and a wraparound inset grille.
  fascia(o.body,false,0,sh.uOf(1.57f),sh.d.yF+.006f,{},paint);
  fascia(o.body,true,.485f,sh.L-sh.uOf(-1.58f),sh.d.yR+.006f,{},paint);
  const Finish silver=S(0x899095,M_METAL,.26f,0,.52f);
  both(o.body,[&](Pen &b){
    band(b,graphite,false,0,.99f,.532f,.536f,.17f,.015f,-.015f,.034f);
    band(b,obsidian,false,0,.814f,.548f,.551f,.136f,.022f,0,.02f);
    band(b,obsidian,true,.488f,1.044f,.664f,.697f,.164f,.018f,-.012f,.026f);
    for(int j=0;j<4;j++)band(b,graphite,false,.016f,.359f,.551f+.032f*j,.551f+.032f*j,.012f,.031f,0,.014f);
    for(int j=0;j<3;j++){
      float t=.519f+.119f*j;
      band(b,S(0x91151f,M_METAL,.125f),true,t,t+.105f,.684f,.691f,.117f,.029f,.017f,.012f);
    }
    band(b,silver,true,.923f,1.00f,.71f,.72f,.079f,.024f);
    // A slotted sheet continues the rear pillar through the quarter window.
    auto pillar=[&](float t,float h,float z){vec3 p=sh.G(t,h);p.z+=z;return p;};
    b.m.st=graphite;
    b.grid(lin(.845f,.989f,6),lin(.01f,.953f,6),[&](float t,float h){return pillar(t,h,.016f);},15,nullptr,.021f);
    for(int j=0;j<6;j++){
      b.m.st=j==0?silver:obsidian;
      b.grid(lin(.854f,.969f,4),{0,1},[&](float t,float v){return pillar(t,.086f+j*.124f+.068f*v,.034f-v*.015f);},13,nullptr,.018f);
    }
    shoulder(b,graphite,-.817f,-.429f,.346f,.346f,.072f,.011f,0,.016f);
  });
  pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &b){
    for(int j=0;j<2;j++){
      float t=.379f+j*.174f;
      band(b,silver,false,t,t+.164f,.555f,.556f,.119f,.035f,.008f,.021f);
      band(b,smoke,false,t+.011f,t+.153f,.566f,.567f,.096f,.041f,.008f);
      if(hi)for(int z=0;z<6;z++)band(b,alu,false,t+.026f+.018f*z,t+.036f+.018f*z,.575f,.575f,.076f,.043f);
    }
    band(b,tracer,false,.755f,.895f,.575f,.596f,.067f,.028f);
  });
  pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &b){
    for(int j=0;j<2;j++)for(float y:{.578f,.614f})
      band(b,S(j?0xfff1c2:0xdeeeff,M_GLOW,.16f,.48f),false,.405f+j*.174f,.52f+j*.174f,y,y+.003f,.025f,.047f,.005f);
  });
  pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[&](Pen &b){
    band(b,S(0xff9a0a,M_GLOW,.14f,.6f),false,.75f,.91f,.574f,.593f,.07f,.035f);
    band(b,S(0xff9a0a,M_GLOW,.14f,.57f),true,.876f,.977f,.71f,.73f,.075f,.036f);
  });
  for(int j=0;j<2;j++)both(o.lit[j?LT_BRAKE:LT_TAIL],[&](Pen &b){
    for(int n=0;n<3;n++)for(float y:{.692f,.762f})band(b,S(0xff2117,M_GLOW,.13f,j?.58f:.21f),true,.531f+.119f*n,.615f+.119f*n,y,y+.006f,j?.036f:.018f,j?.036f:.033f);
  });
  both(o.lit[LT_REV],[&](Pen &b){band(b,ice,true,.919f,.99f,.707f,.717f,.081f,.032f);});
  o.head=F(.535f,.615f,-.043f);o.tail=B(.689f,.739f,-.03f);
  both(o.part[VP_TRUNK],[&](Pen &b){
    band(b,graphite,true,0,.481f,.666f,.665f,.155f,.014f,0,.019f);
    for(int j=0;j<4;j++) band(b,j==3?silver:trim,true,0,.471f,.675f+.028f*j,.675f+.028f*j,.01f,.025f);
  });
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &b){
    shoulder(b,graphite,-.40f,.819f,.346f,.346f,.072f,.011f,0,.016f);
    shoulder(b,trim,-.377f,.792f,.364f,.364f,.008f,.016f);
    shoulder(b,silver,-.382f,.807f,.407f,.407f,.007f,.018f);
    for(int j=0;j<4;j++)shoulder(b,tracer,.644f+.033f*j,.661f+.033f*j,.362f,.362f,.032f,.018f,.015f);
  });
  ventLid(1.211f,.382f,.357f,.063f,4);
  // Protective screen on the left lamp of the salvage build.
  Pen mesh(&o.club[VP_LAMP_L]);
  for(int j=0;j<7;j++){
    float t=.405f+j*.049f;
    vec3 a=F(t,.553f,-.053f),b=F(t+.018f,.674f,-.056f);
    a.z*=-1;b.z*=-1;mesh.m.st=graphite;mesh.m.cyl(a,b,.006f,.006f,6);
  }
  for(float y:{.562f,.612f,.665f}){
    vec3 a=F(.386f,y,-.061f),b=F(.723f,y,-.055f);
    a.z*=-1;b.z*=-1;mesh.m.cyl(a,b,.006f,.006f,6);
  }
}

void CarBuild::velocityChannels(){
  both(o.body,[&](Pen &b){
    // A rolled, pinched oval with inner satin fins and a painted return.
    auto profile=[&](float a,float r,float stand){
      float x=cosf(a),y=sinf(a);
      float px=-.664f+r*(.126f*x-.022f*y);
      float py=.471f+r*(.077f*y-.012f*x-.013f*x*y);
      auto p=sh.side(px,py);
      p.z+=stand;
      return p;
    };
    auto contour=[&](float a,float i,float c,float j,Finish f){
      b.m.st=f;
      b.grid(lin(0,TAU,hi?48:24),{0,.5f,1},[&](float angle,float v){return profile(angle,lerpM(a,c,v),lerpM(i,j,v));});
    };
    float extra=hi?0.f:.012f;
    contour(.001f,.014f+extra,.89f,.014f+extra,S(0x1e252b,M_PLAIN,.54f));
    contour(.89f,.014f+extra,.937f,.025f+extra,graphite);
    contour(.937f,.025f+extra,.996f,.029f+extra,paint);
    contour(.996f,.029f+extra,1.30f,-.009f,paint);
    for(int j:{-1,0,1}){
      float y=.435f+.036f*(1+j);
      float span=j?.081f:.108f,cx=-.664f-j*.010f;
      b.m.st=S(0x626e74,M_METAL,.32f,0,.54f);
      b.grid(lin(-1,1,hi?12:5),{0,.55f,1},[&](float x,float v){
        vec3 p=sh.side(cx+span*x,y-.010f*x+.009f*(v-.5f));
        p.z+=.021f+.004f*sinf(v*PI)+extra;return p;
      },15,nullptr,.009f);
    }
    // Bridge from roof to rear wing, leaving a separate opening on either side of the engine.
    b.hy=.47f;
    auto rail=[&](float t,float v){
      vec3 a=sh.G(.965f-.025f*v,.987f),e=sh.top(-1.861f,.803f-.154f*v);
      vec3 p=lerpM(a,e,t);
      p.y+=.087f*sinf(t*PI)+.028f;p.z+=.02f-.113f*v*(1-t);
      return p;
    };
    b.m.st=paint;b.grid(lin(0,1,16),{0,.2f,.81f,1},rail,15,nullptr,.06f);
    b.m.st=smoke;b.grid(lin(.02f,.986f,13),{0,1},[&](float t,float v){return rail(t,0)+vec3{0,-.05f-.085f*v*sinf(t*PI),.003f};});
    b.m.st=alu;for(int j=0;j<10;j++)b.m.cyl(rail(.1f*j,1),rail(.1f*(j+1),1),.006f,.006f,6);
  });
  // Outboard, two-level exhaust collectors with oxidized liners.
  both(o.part[VP_BUMP_R],[&](Pen &b){
    for(int j=0;j<3;j++){
      float z=.176f+.127f*j;
      vec3 c{-2.223f+.05f*z,.279f+.019f*(1-j),z},axis=norm(vec3{-1,.027f,.073f});
      b.m.st=graphite;b.turn(c,axis,{{.05f,-.277f},{.062f,-.091f},{.066f,-.012f},{.064f,.028f}},hi?22:9);
      b.m.st=alu;b.turn(c,axis,{{.066f,.021f},{.065f,.052f},{.059f,.056f},{.052f,.054f}},hi?22:9);
      b.m.st=dark;b.turn(c,axis,{{.052f,.055f},{.049f,.035f},{.045f,-.023f},{.0001f,-.061f}},hi?20:9);
    }
  });
  both(o.part[VP_TRUNK],[&](Pen &b){
    b.m.st=graphite;
    b.bar({-1.785f,.893f,.542f},{-1.91f,1.064f,.584f},.018f,.045f);
    b.hy=.35f;
    b.grid(lin(0,.923f,12),{0,1,2,3},[&](float z,float u){
      float w=z*z;
      return vec3{-1.779f-.021f*w-(u<1?0:u<2?.13f:u<3?.21f:.055f),1.042f+.027f*w+(u<1?0:u<2?.027f:u<3?.019f:-.012f),z};
    },3,nullptr,.018f);
    b.m.st=alu;b.m.roundBox({-1.885f,1.083f,.926f},{.116f,.023f,.006f},.005f);
  });
}

void CarBuild::interceptorShoulders(){
  // High sweep wrapping into a vented sail panel and a low, broad induction nose.
  both(o.body,[&](Pen &b){
    auto blade=[&](float t,float v){
      vec3 p=sh.G(.672f+.317f*t,v);
      p.z+=.025f+.073f*sinf(PI*t)*(1-v);return p;
    };
    b.m.st=paint;b.grid(lin(0,1,11),lin(0,.98f,6),blade,15,nullptr,.031f);
    b.m.st=graphite;
    b.grid(lin(.056f,.67f,8),lin(.19f,.744f,5),[&](float u,float v){return blade(u,v)+vec3{0,0,.009f};});
    for(int j=0;j<4;j++) {
      float v=.23f+.128f*j;
      b.m.st=j?smoke:alu;
      b.grid(lin(.065f,.67f,7),{0,1},[&](float u,float t){return blade(u,v+.077f*t)+vec3{0,0,.031f-.019f*t};},15,nullptr,.012f);
    }


    band(b,graphite,false,.388f,.852f,.694f,.699f,.04f,.031f,.016f,.042f);
    band(b,graphite,false,.407f,.885f,.552f,.553f,.054f,.029f,.021f,.046f);
    for(int j=0;j<5;j++)band(b,j==0?copper:graphite,false,.864f+.039f*j,.884f+.039f*j,.626f,.626f,.081f,.021f,-.021f,.027f);
  });
  both(o.part[VP_BUMP_F],[&](Pen &b){
    band(b,obsidian,false,0,1.127f,.166f,.222f,.043f,.088f,.024f,.102f);
    band(b,alu,false,.336f,1.047f,.179f,.228f,.009f,.095f);
    b.m.st=alu; b.m.cyl(F(.742f,.226f,-.075f),F(.768f,.388f,-.018f),.008f,.008f,8);
  });
  both(o.part[VP_BUMP_R],[&](Pen &b){
    band(b,graphite,true,0,.92f,.236f,.301f,.055f,.034f,.009f,.042f);
    for(int j=0;j<3;j++)band(b,obsidian,true,.145f+.073f*j,.17f+.073f*j,.229f,.229f,.129f,.053f,.013f,.074f);
  });
  both(o.part[VP_HOOD],[&](Pen &b){
    b.hy=.45f;b.m.st=graphite;
    b.grid(lin(.932f,1.81f,19),{0,.22f,.67f,.889f,1},[&](float x,float u){
      float z=.242f*u, t=smooth(.932f,1.53f,x);
      return sh.top(x,z)+vec3{0,.007f+t*(.113f-.016f*u-.088f*powf(u,7)),0};
    },10,nullptr,.031f);
    b.m.st=dark;
    b.grid(lin(0,.24f,10),{0,1},[&](float z,float v){return sh.top(1.807f,z)+vec3{.005f, .002f+(.115f-.016f*z/.24f-.087f*powf(z/.24f,7))*v,0};});
    b.m.st=copper;
    for(int j=0;j<5;j++){
      vec3 a=sh.top(1.81f,.029f+.036f*j);
      b.bar(a+vec3{.007f,.018f,0},a+vec3{.007f,.081f,0},.005f,.006f,{1,0,0});
    }
  });
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &b){


  });
}

void CarBuild::pressTrim(Pen &b,Finish f,int end_,float a,float z,float y,float end,float height,float lift,float rake,float depth){
  const float span=z-a;
  const bool led=f.mat==M_GLOW;
  float r=std::min({(end_==0?.016f:.012f),height*.33f,fabsf(span)*.29f});
  if(end_!=0 && a<.0005f) r=std::min(r,.009f);
  const int ny=hi?(height>.06f?std::max(6,int(height*52)):height>.018f?4:2):height>.07f?3:1;
  const int nx=std::max(3,int(fabsf(span)*(hi?(end_==0?37:49):16)));
  Cuts U=lin(0,1,nx);
  if(hi&&r>.002f&&nx>3){
    U.insert(U.begin()+1,.28f/nx);U.insert(U.end()-1,1-.28f/nx);
  }
  b.m.st=f;
  b.grid(U,lin(0,1,ny),[&](float u,float v){
    float yEdge=height*std::min(v,1-v), d=std::max(0.f,r-yEdge);
    float inset=r-sqrtf(std::max(0.f,r*r-d*d));
    float t=lerpM(end_!=0&&a<.0005f ? 0.f:inset/std::max(.0001f,span),1-inset/std::max(.0001f,span),u);
    float x=a+t*span+rake*v, w=lerpM(y,end,end_?t*t:t)+height*v;
    float edge=std::min(yEdge,span*std::min(end_!=0&&a<.0005f?1.f:u,1-u));
    float o=lift+(led?.0006f:std::min(.0035f,height*.07f))*smooth(0,.014f,edge);
    if(end_==0)return sh.side(x,w,o);
    return end_<0?B(x,w,-o):F(x,w,-o);
  },depth>0?15:0,nullptr,depth);
}

void CarBuild::ventLid(float x,float z,float length,float width,int blades){
  both(o.part[VP_HOOD],[&](Pen &b){
    b.hy=0;
    auto panel=[&](Finish f,float u,float v,float span,float a,float c){
      b.m.st=f;
      b.grid(lin(u,v,hi?12:4),lin(-span,span,hi?8:3),[&](float t,float w){
        return sh.top(x+t*length,z+width*w-.038f*t)+vec3{0,lerpM(a,c,(t-u)/(v-u)),0};
      },15,nullptr,.009f);
    };
    panel(graphite,0,1,1,.008f,.009f);
    panel(obsidian,.028f,.98f,.90f,.011f,.012f);
    for(int j=0;j<blades;j++){
      float t=.05f+.90f*j/blades;
      panel(j?smoke:alu,t,t+.61f/blades,.858f,.026f,.014f);
    }
  });
}

void CarBuild::decals(float cx,float y,float W,float bx,float by,float scale){
  for(int s_:{-1,1}){
    int d=s_>0?VP_DOOR_FR:VP_DOOR_FL;
    decal(o.club[d],sh.uOf(cx),y,W,W*.344f,CarSigns::crewVinyl[kind-2],s_,.026f,{1,1,1},hi?.016f:.028f,hi?20:12);
    if(hi)decal(o.body,sh.uOf(bx),by,scale,scale*.21f,CarSigns::streetBadge[kind-2],s_,.01f,{1,1,1},.011f,9);
  }
}

void CarBuild::chipWorks(){
  decals(.292f,.608f,.807f,-.653f,.862f,.247f);
  rolledArch(o.body,true,.024f,graphite,false);rolledArch(o.body,false,.024f,graphite,false);
  both(o.body,[&](Pen &k){
    band(k,obsidian,false,0,.85f,.705f,.706f,.026f,.008f);
    band(k,ice,false,0,.811f,.711f,.714f,.01f,.011f);
    for(int i=0;i<3;i++)shoulder(k,i==2?alu:graphite,-1.574f+i*.046f,-1.546f+i*.046f,.854f,.854f,.093f,.01f,.041f);
  });
  both(o.part[VP_BUMP_F],[&](Pen &k){
    band(k,graphite,false,.56f,1.08f,.28f,.297f,.13f,.017f,-.028f,.026f);
    for(int i=0;i<3;i++)band(k,i==2?tracer:trim,false,.62f,.785f,.305f+i*.032f,.30f+i*.032f,.017f,.024f);
  });
  both(o.part[VP_TRUNK],[&](Pen &k){
    band(k,smoke,true,0,.47f,.825f,.825f,.039f,.016f,0,.019f);
    for(int j=0;j<3;j++)band(k,S(0xf63013,M_GLOW,.25f,.21f),true,.252f+.069f*j,.306f+.069f*j,.836f,.836f,.013f,.02f);
    k.m.st=graphite;k.hy=0;
    k.grid(lin(0,.64f,12),{0,1,2,3},[&](float z,float t){
      vec3 p=sh.screen(true,z/.68f,.96f);
      return p+vec3{t<1?-.012f:t<2?-.119f:t<3?-.132f:-.018f,t<1?.028f:t<2?.04f:t<3?.021f:-.009f,0};
    });
  });
  // Scrappers. A removable pipe guard, auxiliary lamps, basket on raised feet and a tied-down spare.
  both(o.club[VP_BUMP_F],[&](Pen &b){
    b.m.st=graphite;
    auto tube=[&](vec3 p,vec3 q,float r){b.m.cyl(p,q,r,r,hi?12:7);b.m.ball(p,{r,r,r},8,5);};
    tube({2.013f,.234f,.384f},{2.024f,.578f,.347f},.027f);
    tube({2.024f,.578f,.347f},{2.024f,.59f,0},.027f);
    tube({2.013f,.255f,.384f},{1.923f,.278f,.692f},.022f);
    tube({1.923f,.278f,.692f},{1.884f,.305f,.754f},.022f);
    tube({2.013f,.255f,.384f},{1.91f,.266f,.38f},.027f);
    b.m.st=alu; b.turn({2.02f,.461f,.247f},{1,0,0},{{.049f,-.095f},{.073f,0},{.071f,.024f},{.062f,.031f}},16);
    b.m.st=tracer;b.turn({2.02f,.461f,.247f},{1,0,0},{{.062f,.029f},{.049f,.035f},{.001f,.04f}},16);
  });
  both(o.club[VP_N],[&](Pen &b){
    b.m.st=graphite;
    for(float x:{-1.304f,-.341f}) {
      b.bar({x,1.515f,0},{x,1.515f,.585f},.019f,.017f);
      b.bar({x,1.435f,.536f},{x,1.535f,.486f},.031f,.022f,{1,0,0});
    }
    for(float y:{1.529f,1.641f}){
      b.m.cyl({-1.41f,y,.564f},{-.218f,y,.564f},.019f,.019f,9);
      for(float x:{-1.41f,-.218f})b.m.cyl({x,y,0},{x,y,.57f},.016f,.016f,9);
    }
    for(float x:{-1.397f,-1.11f,-.808f,-.517f,-.235f})b.bar({x,1.52f,.564f},{x,1.641f,.564f},.013f,.012f,{1,0,0});
    for(float z:{.075f,.265f,.43f})b.m.cyl({-1.41f,1.533f,z},{-.218f,1.533f,z},.014f,.014f,8);
    for(float z:{.117f,.356f}){
      b.m.st=obsidian;b.m.roundBox({-.213f,1.59f,z},{.045f,.045f,.1f},.019f);
      b.m.st=tracer;b.m.roundBox({-.168f,1.592f,z},{.006f,.029f,.083f},.006f);
    }
    b.m.st=S(0xbc5825,M_RUBBER,.78f);
    b.bar({-1.39f,1.734f,.441f},{-.762f,1.74f,.154f},.024f,.006f);
    b.bar({-.762f,1.74f,.154f},{-.225f,1.638f,.453f},.024f,.006f);
  });
  Pen b(&o.club[VP_N]);
  vec3 hub{-.92f,1.632f,0};
  b.m.st=rubber;b.turn(hub,{0,1,0},{{.208f,-.072f},{.268f,-.09f},{.29f,-.071f},{.29f,.062f},{.266f,.088f},{.2f,.095f}},hi?36:18);
  b.m.st=alu;b.turn(hub,{0,1,0},{{.21f,.094f},{.19f,.094f},{.16f,.028f},{.09f,.062f},{.04f,.072f},{.031f,.03f}},20);
  b.m.st=S(0x645a40,M_METAL,.53f,0,.27f);
  b.m.roundBox({-.427f,1.622f,0},{.131f,.086f,.454f},.034f);
  for(float z:{-.39f,-.29f,-.19f,.19f,.29f,.39f}){b.m.st=graphite;b.m.roundBox({-.427f,1.704f,z},{.124f,.009f,.011f},.007f);}
}

void CarBuild::vectorLights(){
  // Recessed, full-width tail with twin running rails and a stack of brake vanes.
  both(o.body,[&](Pen &b){
    band(b,obsidian,true,0,1.083f,.543f,.566f,.209f,.013f,-.044f,.017f);
    band(b,graphite,true,0,1.075f,.54f,.56f,.018f,.018f,0,.017f);
    band(b,alu,true,.17f,.954f,.741f,.747f,.006f,.019f);
    for(float y:{.603f,.679f})band(b,S(0x71131c,M_METAL,.16f),true,0,.92f,y,y+.016f,.026f,.019f);
    if(hi)for(int j=0;j<10;j++)band(b,smoke,true,.37f+.05f*j,.401f+.05f*j,.635f,.638f,.033f,.021f,.017f);
  });
  both(o.lit[LT_TAIL],[&](Pen &b){
    for(float y:{.606f,.682f})band(b,S(0xff2117,M_GLOW,.15f,.27f),true,0,.919f,y,y+.016f,.018f,.023f);
    band(b,S(0xff4a16,M_GLOW,.22f,.33f),true,.928f,.962f,.618f,.619f,.094f,.022f,-.02f);
  });
  both(o.lit[LT_BRAKE],[&](Pen &b){
    for(int j=0;j<10;j++)band(b,S(0xff1a0d,M_GLOW,.15f,.71f),true,.37f+.05f*j,.399f+.05f*j,.633f,.636f,.036f,.026f,.017f);
  });
  both(o.lit[LT_REV],[&](Pen &b){band(b,ice,true,.216f,.321f,.641f,.641f,.024f,.024f);});
  pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[&](Pen &b){band(b,S(0xff8e15,M_GLOW,.15f,.76f),true,.892f,1.051f,.617f,.622f,.085f,.029f,-.034f);});
  o.tail=B(.647f,.657f,-.025f);
}

void CarBuild::vectorWorks(){
  ventLid(1.34f,.315f,.391f,.092f,5);
  decals(.248f,.542f,.699f,-.725f,.67f,.236f);
  both(o.part[VP_BUMP_F],[&](Pen &b){
    band(b,graphite,false,0,1.219f,.144f,.165f,.027f,.043f,-.009f,.051f);
    band(b,alu,false,.26f,1.167f,.148f,.169f,.008f,.048f);
    band(b,obsidian,false,.644f,1.051f,.192f,.219f,.102f,.011f,-.063f,.016f);
    for(int j=0;j<4;j++)band(b,j==3?ice:graphite,false,.659f-.012f*j,1.022f-.022f*j,.203f+.023f*j,.223f+.023f*j,.009f,.019f,-.005f,.013f);
    for(int j=0;j<7;j++)band(b,graphite,false,.129f+j*.059f,.145f+j*.059f,.176f,.176f,.11f,.018f,-.049f,.026f);
  });
  both(o.body,[&](Pen &b){
    band(b,smoke,false,0,.465f,.398f,.397f,.079f,.006f,.002f,.01f);
    band(b,obsidian,false,.0f,1.173f,.481f,.486f,.024f,.008f,-.008f,.009f);
    for(int j=0;j<3;j++)band(b,j==0?alu:graphite,false,.062f+j*.037f,.082f+j*.037f,.417f,.417f,.038f,.016f,.019f);
  });
  pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &b){band(b,ice,false,.205f,1.139f,.486f,.491f,.011f,.013f);});
  // A hollow airfoil runs along the rear haunches. Ends merge into the quarter panels.
  both(o.part[VP_TRUNK],[&](Pen &b){
    b.hy=.25f;
    b.m.st=graphite;
    b.grid(lin(0,.874f,hi?16:7),{0,1,2,3},[&](float z,float u){
      float t=z/.874f, q=t*t;
      float x=-1.935f+.073f*q;
      return vec3{x-(u<1?0.f:u<2?.176f:u<3?.204f:.023f),.88f+.042f-.021f*q+(u<1?.006f:u<2?.096f:u<3?.068f:-.028f),z};
    });
    b.m.st=paint;
    b.grid(lin(0,.879f,hi?14:7),{0,1},[&](float z,float t){return vec3{-2.117f+.096f*z*z+.067f*t,1.022f-.027f*z*z-.034f*t,z};},15,nullptr,.009f);
  });
  both(o.part[VP_BUMP_R],[&](Pen &b){
    band(b,graphite,true,.291f,1.04f,.201f,.238f,.063f,.026f,0,.036f);
    for(int j=0;j<5;j++)band(b,obsidian,true,.562f+.088f*j,.60f+.088f*j,.275f,.28f,.122f,.016f,.041f,.021f);
  });
  // Blue Shift aerodynamic package, blue accent and mirror-polished blade tips.
  const Finish blue=S(0x287eff,M_GLOW,.22f,.31f);
  both(o.club[VP_BUMP_F],[&](Pen &b){
    band(b,obsidian,false,0,1.14f,.117f,.128f,.017f,.103f,0,.108f);
    band(b,blue,false,.432f,1.131f,.126f,.136f,.007f,.107f);
    b.m.st=alu; b.m.cyl(F(.563f,.137f,-.086f),F(.683f,.318f,-.011f),.007f,.007f,7);
  });
  both(o.club[VP_TRUNK],[&](Pen &b){
    b.m.st=graphite;
    b.bar({-1.855f,.919f,.591f},{-2.084f,1.15f,.591f},.018f,.048f);
    b.m.st=obsidian;b.hy=0;
    b.grid(lin(0,.987f,hi?14:6),{0,1,2,3,4},[&](float z,float u){
      const float h=smooth(.68f,.99f,z);
      float x=u<1?0:u<2?.107f:u<3?.268f:u<4?.251f:0;
      float y=u<1?0:u<2?.038f:u<3?.072f:u<4?.037f:0;
      return vec3{-1.969f-x-.034f*h,1.122f+y+.039f*h,z};
    });
    b.m.st=paint;
    b.grid(lin(0,1,hi?21:8),{0,.12f,.72f,.93f,1},[&](float t,float v){
      float edge=.018f+.032f*sinf(PI*t),rake=.088f*t;
      return vec3{-1.969f-.334f*t,1.128f+rake+edge*(2*v-1),.991f+.005f*sinf(PI*v)};
    },15,nullptr,.019f);
    b.m.st=blue; b.m.cyl({-2.021f,1.143f,.996f},{-2.268f,1.208f,.996f},.004f,.003f,8);
    for(float y:{1.165f,1.183f})for(int j=0;j<7;j++){
      float z=j*.124f;
      auto at=[&](float z){float h=smooth(.68f,.99f,z);return vec3{-2.243f-.034f*h,y+.039f*h,z};};
      b.m.cyl(at(z),at(z+.122f),.006f,.006f,7);
    }
  });
  both(o.club[VP_N],[&](Pen &b){
    b.m.st=paint;
    auto dorsal=[&](float t,float v){
      vec3 p=sh.screen(true,.95f,t);
      return p+vec3{-.072f*v,.119f*v*sinf(PI*t),.021f+.038f*v};
    };
    b.grid(lin(0,1,11),{0,1},dorsal,15,nullptr,.027f);
    b.m.st=ice; for(int j=0;j<10;j++) b.m.cyl(dorsal(j*.1f,1),dorsal((j+1)*.1f,1),.005f,.005f,6);
    shoulder(b,blue,-.844f,.873f,.183f,.156f,.012f,.048f);
  });
}

void CarBuild::vandalLights(){
  // Six angled brake gills in an inset smoked tail panel.
  both(o.body,[&](Pen &b){
    band(b,graphite,true,0,.834f,.59f,.59f,.171f,.005f,0,.019f);
    band(b,obsidian,true,0,.818f,.602f,.603f,.145f,.009f,0,.013f);
    band(b,alu,true,.155f,.251f,.637f,.637f,.021f,.013f);
    for(int j=0;j<3;j++){
      float t=.318f+.157f*j;
      band(b,S(0x751121,M_METAL,.14f,0,.47f),true,t,t+.101f,.61f,.61f,.13f,.017f,.051f,.014f);
    }
  });
  for(int mode=0;mode<2;mode++)both(o.lit[mode?LT_BRAKE:LT_TAIL],[&](Pen &b){
    for(int j=0;j<3;j++){
      float u=.33f+.157f*j;
      const Finish led=S(mode?0xff341f:0xfe1b0b,M_GLOW,.16f,mode?.58f:.21f);
      band(b,led,true,u,u+(mode?.08f:.025f),.616f,.616f,.119f,.021f+.004f*mode,.047f);
      if(!mode){
        band(b,led,true,u+.064f,u+.079f,.616f,.616f,.119f,.021f,.047f);
        band(b,led,true,u,u+.078f,.616f,.616f,.014f,.021f,.005f);
      }
    }
  });
  both(o.lit[LT_REV],[&](Pen &b){band(b,ice,true,.155f,.251f,.637f,.637f,.021f,.019f);});
  pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[&](Pen &b){band(b,S(0xff9a0d,M_GLOW,.2f,.62f),true,.67f,.747f,.615f,.615f,.115f,.028f,.05f);});
  o.tail=B(.603f,.665f);
}

void CarBuild::vandalWorks(){
  ventLid(1.229f,.56f,.706f,.089f,8);
  decals(-.039f,.552f,.885f,.863f,.753f,.244f);
  rolledArch(o.body,true,.04f,graphite,true);
  rolledArch(o.body,false,.03f,graphite,true);
  both(o.body,[&](Pen &b){
    band(b,obsidian,false,0,.922f,.736f,.731f,.024f,.012f,0,.016f);
    band(b,copper,false,0,.91f,.74f,.735f,.011f,.017f);
    band(b,graphite,false,.433f,.491f,.58f,.58f,.143f,.015f,-.027f,.032f);
    band(b,tracer,false,.822f,.969f,.604f,.615f,.019f,.014f);
    for(int j=0;j<3;j++){
      float x=.663f+.077f*j;
      auto fin=[&](float t,float v){
        float s=smooth(0,.24f,v)*smooth(1,.82f,v);
        return sh.side(x+.046f*v+(.030f+.021f*s)*t,.454f+.185f*v,.008f+s*(.006f+.013f*t));
      };
      b.m.st=graphite;
      b.grid({0,.17f,.83f,1},lin(0,1,hi?14:7),fin,15,nullptr,.017f);
      b.m.st=copper;
      b.grid(lin(.81f,.998f,2),lin(.047f,.98f,hi?14:6),[&](float t,float v){return fin(t,v)+vec3{0,0,.002f};});
    }
    if(hi)for(int j=0;j<4;j++)band(b,copper,false,.041f+.058f*j,.069f+.058f*j,.61f,.61f,.077f,.011f,.029f,.056f);
  });
  pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &b){
    band(b,tracer,false,.304f,.949f,.744f,.737f,.008f,.019f);
    for(float t:{.52f,.69f}){b.m.st=tracer;b.turn(F(t,.65f,-.018f),{1,0,0},{{.069f,0},{.061f,.003f}},22);}
  });
  both(o.part[VP_BUMP_F],[&](Pen &b){
    band(b,obsidian,false,0,.972f,.216f,.266f,.052f,.055f,-.012f,.064f);
    band(b,copper,false,0,.966f,.229f,.274f,.009f,.06f);
    band(b,obsidian,false,.309f,.91f,.39f,.394f,.109f,.034f,0,.036f);
    for(int j=0;j<5;j++)band(b,j==4?alu:graphite,false,.33f,.871f,.398f+.019f*j,.398f+.019f*j,.006f,.049f,0,.017f);
  });
  both(o.part[VP_BUMP_R],[&](Pen &b){
    band(b,obsidian,true,.325f,.878f,.406f,.426f,.079f,.03f,.031f,.033f);
    for(int j=0;j<9;j++)band(b,graphite,true,.35f+.052f*j,.371f+.052f*j,.412f,.412f,.065f,.045f,.031f,.021f);
  });
  both(o.part[VP_HOOD],[&](Pen &b){
    b.hy=.1f;
    b.m.st=graphite;
    b.grid(lin(.924f,2.29f,hi?22:10),{.285f,.31f,.388f},[&](float x,float z){return sh.top(x,z)+vec3{0,.006f,0};});
    b.m.st=copper;
    b.grid(lin(.928f,2.285f,hi?20:10),{.263f,.274f},[&](float x,float z){return sh.top(x,z)+vec3{0,.006f,0};});
  });
  // Redline. Ram-air trumpets, cast ribs, pulley, steel rocker exhausts and a trunk-mounted lip.
  Pen b(&o.club[VP_HOOD]);
  b.m.st=graphite;b.m.roundBox({1.406f,1.005f,0},{.338f,.091f,.246f},.046f);
  b.m.st=alu;b.m.roundBox({1.39f,1.086f,0},{.316f,.051f,.23f},.044f);
  b.m.st=obsidian;b.m.roundBox({1.436f,1.143f,0},{.282f,.061f,.241f},.053f);
  for(int j=-1;j<=1;j++){
    vec3 p{1.717f,1.144f,.141f*j};
    b.m.st=alu;b.turn(p,{1,0,0},{{.059f,-.152f},{.057f,-.034f},{.063f,.016f},{.069f,.039f},{.066f,.046f},{.058f,.044f}},hi?22:12);
    b.m.st=dark;b.turn(p,{1,0,0},{{.058f,.044f},{.051f,.025f},{.001f,.014f}},hi?18:10);
    b.m.st=S(0xf33917,M_METAL,.2f,0,.61f);b.turn(p,{1,0,0},{{.051f,.024f},{.047f,.025f}},16);
  }
  for(int j=0;j<8;j++){
    b.m.st=graphite;b.m.roundBox({1.16f+.065f*j,1.057f,0},{.011f,.046f,.238f},.009f);
  }
  b.m.st=graphite;
  b.turn({1.749f,1.008f,0},{1,0,0},{{.064f,-.064f},{.064f,.027f},{.057f,.032f},{.043f,.025f},{.013f,.026f},{.001f,.032f}},20);
  both(o.club[VP_N],[&](Pen &k){
    for(int j=0;j<2;j++){
      vec3 p{-.697f+.149f*j,.191f,.997f}, d=norm(vec3{-.71f,0,1});
      k.m.st=graphite;k.m.cyl(p-d*.294f,p,.057f,.062f,12);
      k.m.st=alu;k.turn(p,d,{{.058f,-.078f},{.063f,.017f},{.058f,.028f},{.049f,.03f}},16);
      k.m.st=dark;k.turn(p,d,{{.049f,.03f},{.044f,.017f},{.001f,.012f}},14);
    }
    shoulder(k,S(0xf11016,M_GLOW,.2f,.22f),-.699f,.873f,.254f,.216f,.014f,.081f);
  });
  both(o.club[VP_TRUNK],[&](Pen &k){
    k.hy=.1f;
    k.m.st=graphite;
    k.grid(lin(0,.92f,14),{0,1},[&](float z,float v){return vec3{-2.273f-.185f*v+.097f*z*z,1.00f+.148f*v-.009f*z*z,z};},15,nullptr,.015f);
    for(float z:{.324f,.776f}){k.m.st=alu;k.m.cyl({-2.196f,.97f,z},{-2.375f,1.09f,z},.008f,.008f,6);}
  });
}

void CarBuild::compact() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x3a4450, M_CLOTH, .85f);
  inner = S(0x5a5f66, M_CLOTH, .9f);
  setHelm(.44f, .30f);
  hood(1.74f, 1.03f, c.bowF * .8f);
  chipClips();









  Finish b = S(0x2a2c2f, M_PLAIN, .7f);
  bumper(false, .225f, c.yF, .50f, .25f, .33f, b);
  bumper(true, .235f, c.yR, 0, 0, 0, b);
  chin(false, .165f, .229f, trim);
  chin(true, .18f, .239f, trim);
  bumperStrip(false, .445f, .030f, .008f, b);
  bumperStrip(true, .465f, .030f, .008f, b);
  const Edge a = line(.865f, .875f), d = line(-.40f, -.42f);
  wing(o.body, .87f, 1.57f, a, false);
  wing(o.body, -1.58f, -.415f, d, true);
  arches(paint);
  door(0, d, a, inner, -.24f, .775f);
  o.pivot[VP_DOOR_FL] = {.87f, .6f, -.80f};
  o.pivot[VP_DOOR_FR] = {.87f, .6f, .80f};
  glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.476f, -.508f}, {1, .323f, .092f}, -1}}, .862f, .878f, trim, trim, false);
  tailgate(.485f, c.yR + .012f);
  seats({s.seat, {-.78f, .58f, 0}}, .54f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x26282c, M_CLOTH, .95f);
    m.bbox({-1.70f, .82f, -.68f}, {-1.08f, .835f, .68f});
    m.bbox({-1.12f, .25f, -.68f}, {-1.08f, .82f, .68f});
  }
  cockpit(.96f, -1.12f, .955f, .73f, inner, .24f);
  underside(.18f, 1.75f, -1.75f, .68f);
  exhaust(-1.92f, .21f, .40f, .024f);
  engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0x2a2c2e);
  plates(.382f, .412f, VP_BUMP_R);
  mirrors(.74f, .985f, trim, {.05f, .055f, .085f});


  antenna(sh.roof(.10f, 0), .205f, {-1.2f, 1, 0});
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .915f, .012f), .221f, .045f, CarSigns::streetBadge[0]);
    Pen k(&o.part[VP_TRUNK]);
    vec3 p = sh.screen(true, .05f, .02f), q_ = sh.screen(true, .55f, .14f);
    k.m.st = rubber;
    k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .005f, .006f);
  }
  chipWorks();
}

void CarBuild::sport() {
  const CarDef &c = sh.d;
  seatF = S(0xa8875c, M_PLAIN, .5f);
  inner = S(0x3a3430, M_PLAIN, .6f);
  handleF = S(0x101113, M_PLAIN, .4f);
  setHelm(.50f, .27f);
  o.helmTilt = .36f;
  o.helmR = .172f;
  hood(2.027f, 1.165f, c.bowF * .9f);
  float w0 = .396f, w1 = .479f, l0 = .46f, l1 = sh.uOf(1.931f);
  const float join = archX(sh.sh(0) - c.rs, false, false);  // let the wing follow the arch down to the last row of the nose
  fascia(o.body, false, 0, sh.uOf(join), c.yF + .005f, {{l0, l1, w0, w1}}, paint);
  headlamp(l0, l1, w0, w1, .055f, {{.549f, .436f, .033f}, {.653f, .437f, .032f}, {.750f, .438f, .028f}}, sh.uOf(2.046f), l1, S(0x1a1c1f, M_PLAIN, .3f));
  bumper(false, .125f, c.yF, .55f, .169f, .282f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_F], [&](Pen &k) {
      k.m.st = S(0x101113, M_PLAIN, .45f);
      k.grid(cuts(0, sh.uOf(1.80f), step), {0, 1, 2}, [&](float t, float v) {
        vec3 p = F(t, .13f, -.012f), n_ = F(t, .13f, -.05f) - p;
        return v < 1 ? p + n_ * v + vec3{0, -.012f, 0} : p + n_ * (2 - v) + vec3{0, -.022f, 0};
      });
    });
  const Edge a = line(.90f, .985f), d = line(-.52f, -.50f);
  wing(o.body, .96f, join, a, false);
  wing(o.body, -1.75f, -.505f, d, true);
  arches(S(0x141517, M_PLAIN, .5f));
  door(0, d, a, inner, -.36f, .625f);
  o.pivot[VP_DOOR_FL] = {.95f, .5f, -.87f};
  o.pivot[VP_DOOR_FR] = {.95f, .5f, .87f};
  glasshouse({{{0, .05f, 0}, {2, -.44f, -.40f}, 0}}, .84f, .90f, trim, trim);
  trunk(-1.92f, -1.62f, c.bowR * .9f, 0, 0);
  // black tail panel with round lamps, spoiler on posts, diffuser and four pipes
  fascia(o.body, true, 0, sh.L - sh.uOf(-1.75f), c.yR + .005f, {}, paint);
  vectorLights();





  bumper(true, .19f, c.yR, .56f, .22f, .36f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_R], [&](Pen &k) {
      k.m.st = trim;
      for (float t : {.12f, .30f, .48f}) k.m.bbox({-2.20f, .20f, t - .004f}, {-2.02f, .37f, t + .004f});
    });























  // louvres over the engine and the big side intakes
  {
    Pen k(&o.body);
    k.m.st = S(0x0d0e10, M_PLAIN, .4f);
    if (hi)
      for (int i = 0; i < 7; i++) {
        float h = .12f + i * .115f;
        k.grid(lin(-.86f, .86f, 6), {0, 1}, [&](float b, float v) {
          vec3 p = sh.screen(true, b, h + v * .085f), q_ = sh.screen(true, b, h + .1f);
          vec3 up = norm(vec3{-(q_.y - p.y), 0, 0} + vec3{0, .9f, 0});
          return p + up * (.012f + (1 - v) * .035f);
        });
      }
  }
  velocityChannels();





















  if (hi)
    for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {s.seat.x, s.seat.y - .10f, z}, .235f, seatF, .40f, .30f, true);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x1a1a1c, M_CLOTH, .9f);
    m.bbox({-.58f, .2f, -.74f}, {-.53f, .76f, .74f});
    m.bbox({-.60f, .76f, -.50f}, {-.55f, .96f, .50f});
    m.st = S(0x3a3c3e, M_METAL, .4f, 0, .5f);
    m.roundBox({-1.05f, .62f, 0}, {.36f, .16f, .30f}, .04f);
    m.st = S(0xb8201c, M_PLAIN, .35f);
    for (float z : {-.2f, .2f}) m.roundBox({-1.05f, .79f, z}, {.32f, .035f, .07f}, .02f);
  }
  cockpit(1.12f, -.55f, .735f, .74f, inner, .20f);
  underside(.135f, 1.95f, -1.95f, .74f);
  engineBay(1.05f, 1.80f, .52f, .22f, .52f, 0, 0x2a2c2e);
  plates(.304f, .45f, VP_BUMP_R, .016f, .016f);
  mirrors(.74f, .835f, trim, {.055f, .05f, .10f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .802f, .021f), .37f, .073f, CarSigns::streetBadge[1]);
  }
  vectorWorks();
}

void CarBuild::roundTail(float t, float w, float r, bool rev) {  // round lamp in a dark ring
  both(o.body, [&](Pen &k) {
    vec3 p = B(t, w, -.004f);
    if (!hi) {
      k.m.st = S(0x9a1016, M_PLAIN, .12f);
      k.turn(p, {-1, 0, 0}, {{r, 0}, {.001f, .012f}}, 8);
      return;
    }
    k.m.st = S(0x2a2c30, M_METAL, .3f, 0, .7f);
    k.turn(p, {-1, 0, 0}, {{r * 1.14f, -.004f}, {r * 1.12f, .010f}, {r, .010f}, {r, 0}}, 20);
    k.m.st = S(0x9a1016, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r, .003f}, {r * .7f, .014f}, {r * .42f, .018f}}, 20);
    k.m.st = rev ? S(0xc9ced0, M_PLAIN, .10f) : S(0xc46a12, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r * .42f, .018f}, {.001f, .022f}}, 14);
  });
  auto lit = [&](Mesh &a, Mesh &b, unsigned c, float e, float r0, float r1) {
    pair(a, b, [&](Pen &k) {
      k.m.st = S(c, M_GLOW, .5f, e);
      k.turn(B(t, w, -.024f), {-1, 0, 0}, {{r0, 0}, {r1, .004f}}, 16);
    });
  };
  lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0, r * .95f, r * .44f);
  lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, r * .95f, r * .44f);
  if (rev)
    lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, r * .42f, .001f);
  else
    lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f, r * .42f, .001f);
}

void CarBuild::muscle() {
  const CarDef &c = sh.d;
  seatF = S(0x17181a, M_PLAIN, .5f);
  inner = S(0x1c1d20, M_PLAIN, .6f);
  handleF = chrome;
  setHelm(.50f, .28f);
  // Narrow the return as the wing turns inward, keeping the bonnet edge straight up to the corner.
  const size_t wrapCount = c.over.size();
  sh.d.over.insert(sh.d.over.end(), {{1.91f, .10f}, {2.13f, .080f}, {2.28f, .048f}, {2.36f, .029f}});
  hood(2.31f, .74f, c.bowF * .8f);
  trunk(-2.36f, -2.12f, c.bowR * .5f, .0f, 0);
  float w0 = .575f, w1 = .725f;
  fascia(o.body, false, 0, sh.uOf(2.20f), c.yF + .004f, {{0, .80f, w0, w1}}, paint);
  if (hi)  // lower flange of the rain channel under the curved shut line
    both(o.body, [&](Pen &k) {
      k.hy = 0;
      k.m.st = S(paint.col * .16f, M_CARPAINT, .8f);
      k.grid(cuts(.67f, 1.09f, .024f), {-.004f, .028f}, [&](float u, float v) {
        vec3 p = sh.tub(u, sh.wTop(u) + v);
        p.y -= .016f;
        return p;
      });
    });
  grille(0, .80f, w0, w1, 0, 9, S(0x2c2e31, M_METAL, .4f, 0, .4f), .07f, .43f);
  surround(o.body, false, 0, .80f, w0, w1, .012f, alu);
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    for (float t : {.52f, .69f}) {
      vec3 p = F(t, .65f, .012f);
      k.m.st = chrome;
      k.turn(p, {1, 0, 0}, {{.078f, -.05f}, {.080f, .012f}, {.070f, .014f}, {.066f, .0f}}, 20);
      k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
      if (hi) {
        k.turn(p, {1, 0, 0}, {{.012f, -.06f}, {.045f, -.045f}, {.066f, .0f}}, 16);
        k.m.st = S(0xffffff, M_PLAIN, .1f);
        k.m.ball(p - vec3{.04f, 0, 0}, {.014f, .012f, .012f}, 8, 5);
      } else
        k.turn(p, {1, 0, 0}, {{.066f, 0}, {.001f, .004f}}, 10);
    }
  });
  if (hi)
    pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
      k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
      for (float t : {.52f, .69f}) k.turn(F(t, .65f, .012f), {1, 0, 0}, {{.066f, .004f}, {.045f, .013f}, {.001f, .018f}}, 16);
    });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
    k.m.st = S(0xffedcd, M_GLOW, .2f, .26f);
    for (float t : {.52f, .69f}) k.turn(F(t, .65f, .0f), {1, 0, 0}, {{.056f,.011f},{.047f,.013f},{.046f,.008f},{.034f,.009f},{.029f,.017f},{.001f,.02f}}, 22);
  });
  o.head = F(.60f, .65f);
  pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
    k.m.st = S(0xff9a1e, M_GLOW, .5f, .3f);
    k.grid({.50f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.014f); });
  });
  if (hi)
    both(o.body, [&](Pen &k) {
      k.m.st = S(0xb86a18, M_PLAIN, .15f);
      k.grid({.50f, .58f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.008f); });
      k.m.st = S(0xa02a1c, M_PLAIN, .15f);
      k.grid({-2.18f, -2.10f}, {.60f, .635f}, [&](float x, float w) { return sh.side(x, w, .006f); });
    });
  both(o.body, [&](Pen &k) {
    float te = sh.uOf(c.axF + c.ra);
    k.m.st = paint;
    k.grid(cuts(0, te, step), {.20f, .29f, .375f}, [&](float t, float w) { return F(t, w); });
    float tr = sh.L - sh.uOf(c.axR - c.ra);
    k.grid(cuts(0, tr, step), {.22f, .30f, .385f}, [&](float t, float w) { return B(t, w); });
  });
  bumper(false, .37f, c.yF, 0, 0, 0, S(0x282e31,M_METAL,.278f,0,.68f), .021f);
  bumper(true, .38f, c.yR, 0, 0, 0, S(0x282e31,M_METAL,.278f,0,.68f), .021f);
  fascia(o.body, true, 0, sh.L - sh.uOf(-2.20f), c.yR + .004f, {{0, .84f, .59f, .77f}}, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x111214, M_PLAIN, .4f);
    k.grid(cuts(0, .84f, step), {.59f, .77f}, [&](float t, float w) { return B(t, w, .012f); });
  });
  vandalLights();


  surround(o.body, true, 0, .84f, .59f, .77f, .010f, trim);
  const Edge a = line(.60f, .605f), d = line(-.70f, -.74f);
  wing(o.body, .60f, 2.20f, a, false);
  sh.d.over.resize(wrapCount);  // preserve the door's original spline tangent
  wing(o.body, -2.20f, -.735f, d, true);
  arches(paint);
  door(0, d, a, inner, -.55f, .735f);
  o.pivot[VP_DOOR_FL] = {.60f, .55f, -.90f};
  o.pivot[VP_DOOR_FR] = {.60f, .55f, .90f};
  glasshouse({{{0, .045f, 0}, {2, -.71f, -.68f}, 0}, {{2, -.75f, -.71f}, {2, -1.21f, -.895f}, -1}}, .87f, .92f, trim, trim);

















  {
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = .85f;
    k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3}, [&](float z, float v) {
      static const vec2 pr[] = {{.12f, .001f}, {.02f, .035f}, {-.05f, .060f}, {-.055f, .0f}};
      int i = std::min(2, (int)v);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
      vec3 q_ = sh.top(-2.33f + .02f * z * z + std::max(-.02f, p.x), z);
      return vec3{-2.33f + p.x + .10f * powf(fabsf(z), 3), q_.y + p.y, z};
    });
  }
  seats({s.seat, {-.95f, .54f, 0}}, .56f);
  shelf(-1.22f, .86f, .74f);
  cockpit(.66f, -1.24f, .895f, .80f, inner, .25f);
  underside(.195f, 2.2f, -2.25f, .78f);
  exhaust(-2.45f, .254f, .499f, .049f, .3f, true);
  engineBay(.72f, 2.22f, .70f, .32f, .80f, 8, 0xe06a1a);
  boot(-2.30f, -2.05f, .68f, .40f, .86f);
  plates(.455f, .465f, VP_BUMP_R, .036f, .036f);
  mirrors(.42f, .945f, chrome, {.045f, .045f, .07f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .85f, .016f), .349f, .072f, CarSigns::streetBadge[2]);
  }
  interceptorShoulders();
  vandalWorks();
}

} // namespace HAL
