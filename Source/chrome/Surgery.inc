// PATCH treatment room. Its camera, armature and patient all run from a single
// wall clock while the street, missions and combat remain suspended. No changes
// to the gameplay skeleton, weapon selection, camera mode or simulation time.
namespace Chrome {
struct Operation {
  float t=panel.surgery;
  int k=panel.row,clinic=panel.site;
  unsigned light=ChromeArt::accent(clinic),col=stock[k].color;
  float attach=smooth(1.33f,2.12f,t),wake=smooth(2.17f,2.58f,t),release=smooth(2.42f,2.99f,t);
  float breathe=.007f*sinf(t*3.f),flinch=smooth(2.04f,2.14f,t)*smooth(2.47f,2.15f,t);
  float test=smooth(3.12f,3.93f,t)*smooth(4.88f,4.34f,t);
  vec3 up{0,1,0},f{1,0,0},r{0,0,1};
  Look dex=player.look,tech=ChromeArt::surgeon(clinic);
  Skel sk;
  vec3 anchor,normal,axis;
  Finish black=S(0x101822,M_METAL,.33f,0,.61f),alloy=S(0x8fa0a9,M_METAL,.245f,0,.72f),
    steel=S(0xcedfe4,M_METAL,.169f,0,.83f),brass=S(0xe4a769,M_METAL,.236f,0,.72f),
    shell=S(0x344653,M_METAL,.29f,0,.66f),rubber=S(0x202129,M_RUBBER,.64f),
    lamp=S(light,M_GLOW,.31f,1.08f),hot=S(col,M_GLOW,.23f,.25f+1.23f*wake),
    whiteLamp=S(0xe6f8ff,M_GLOW,.31f,1.93f);
  Operation(){
    dex.lcClock=tech.lcClock=t;dex.lcSeated=true;
    BodyIn b{};
    b.pelvis={0,.675f,0};
    b.hipR=r;b.shR=norm(r-f*(.09f*test));b.up=up;
    b.spine=norm(up+f*((k==SINK?.26f:-.114f)+breathe-.079f*flinch+.09f*test));
    b.look=norm(f+up*(-.215f+.19f*test+.062f*flinch)+r*(.11f+.24f*test));
    for(int q=0;q<2;q++){
      float side=q?1.f:-1.f;
      vec3 an={.535f+(k==TENDON&&q?.092f*test:0),.18f,side*.206f};
      (q?b.anR:b.anL)=an;
      (q?b.toeR:b.toeL)=an+vec3{.151f,q&&k==TENDON?.047f*test:-.023f,.015f*side};
      (q?b.kneeR:b.kneeL)=f+up*.86f+r*side*.18f;
      float raised=q&&k==EDGE?test:0;
      (q?b.haR:b.haL)={.288f+.152f*raised,.899f+.236f*raised+.016f*flinch,side*(.356f+.088f*raised)};
      (q?b.elbR:b.elbL)=-up-f*.8f+r*side*.49f;
      (q?b.pmR:b.pmL)=norm(r*side-up*.22f)*.109f;
    }
    sk=solveBody(b);auto j=sk.j;
    if(k==EDGE){
      axis=norm(j[J_HAR]-j[J_ELR]);
      normal=norm(projPlane(r+up*.31f,axis));anchor=j[J_HAR]-axis*.065f+normal*.072f;
    }else{
      const auto at=mountAt(j,k);
      anchor=at.anchor;normal=at.normal;axis=at.axis;
    }
    axis=norm(projPlane(axis,normal));
  }
  View camera()const{
    // The technician, patient, tool and socket sit on different focal planes.
    // Keep the entire work area readable throughout the dolly and release.
    View v;v.shot=9510+k*3;v.sat=1.04f;v.clearLens=true;
    if(t<1.17f){
      float a=t/1.17f;
      v.eye={1.21f-.21f*a,1.53f+.04f*a,1.22f-.13f*a};
      v.at={-.021f,1.353f-.045f*a,-.23f};
      v.fov=.608f;v.roll=.019f-.021f*a;
    }else if(t<3.12f){
      float a=(t-1.17f)/1.95f,dist=k==CLOCK?.414f:k==EDGE?.68f:k==WEAVE?.908f:.698f;
      vec3 along=(k==SINK||k==WEAVE)?r:f;
      v.eye=anchor+normal*(dist-.116f*a)+along*(.34f-.19f*a)+up*(.206f-.101f*a);
      v.at=anchor+normal*(.098f*(1-a))-up*(k==WEAVE?.050f:0.f);
      v.fov=.573f;v.roll=-.065f+.094f*a;
      v.shot++;
    }else{
      float a=(t-3.12f)/1.6f;
      if(k==EDGE){
        v.eye={.95f+.2f*a,1.34f+.14f*a,1.89f-.11f*a};
        v.at={.357f,1.226f,.13f};v.fov=.602f;
      }else if(k==WEAVE){
        // Finish on the assembled cuirass and the flex of the rib guards.
        v.eye={1.18f+.36f*a,1.228f+.225f*a,.7f-.44f*a};
        v.at={.06f,1.066f+.084f*a,0};v.fov=.611f;
      }else if(k==SINK){
        v.eye={-1.16f-.14f*a,1.38f+.14f*a,.38f+.39f*a};
        v.at={.018f,1.133f,0};v.fov=.58f;
      }else if(k==TENDON){
        v.eye={1.69f+.11f*a,.34f+.12f*a,1.73f};v.at={.15f,.763f,.04f};v.fov=.79f;
      }else{
        v.eye={1.34f-.23f*a,1.19f+.12f*a,1.03f+.08f*a};
        v.at={.04f,1.232f,.013f};v.fov=.493f;
      }
      v.shot+=2;
    }
    v.fade=smooth(0,.22f,t)*smooth(Session::finish,Session::finish-.21f,t);
    v.focus=len(v.eye-v.at);return v;
  }
  void backroom(MB m)const{
    m.st=black;m.box({0,-.045f,0},{3.1f,.044f,3.1f});m.box({0,3.02f,0},{3.1f,.04f,3.1f});
    for(int wall=0;wall<4;wall++){
      m.X=mYaw(wall*PI*.5f);
      m.st=black;m.box({0,1.5f,-3.04f},{3.2f,1.55f,.08f});
      for(int i=-4;i<=4;i++){
        float x=.66f*i;
        m.st=shell;m.roundBox({x,1.54f,-2.945f},{.32f,1.41f,.054f},.047f);
        if((i+wall)%3==0){
          m.st=lamp;m.box({x-.18f,1.71f,-2.857f},{.017f,1.05f,.012f});
          m.st=alloy;m.box({x-.137f,1.71f,-2.86f},{.008f,1.05f,.012f});
        }else for(int n=0;n<6;n++){
          m.st=black;m.roundBox({x,.37f+.409f*n,-2.86f},{.287f,.195f,.07f},.027f);
          m.st=alloy;m.box({x,.497f+.409f*n,-2.783f},{.096f,.008f,.009f});
          m.st=n%3?lamp:hot;m.box({x+.213f,.497f+.409f*n,-2.786f},{.019f,.007f,.005f});
        }
      }
      m.st=alloy;m.cyl({-2.8f,2.69f,-2.43f},{2.8f,2.69f,-2.43f},.031f,.031f,16);
      m.st=whiteLamp;m.box({0,2.85f,-1.92f},{1.91f,.013f,.059f});
    }
    m.X=mat4();
    // Gimballed chair and articulated wrist supports.
    m.st=black;m.cyl({0,0,0},{0,.09f,0},.49f,.376f,36);
    m.st=steel;m.cyl({0,.09f,0},{0,.512f,0},.105f,.105f,24);
    m.st=rubber;m.roundBox({.036f,.483f,0},{.353f,.086f,.331f},.067f);
    if(k!=SINK){
      m.roundBox({-.284f,.904f,0},{.083f,.422f,.298f},.063f);
      m.roundBox({-.222f,1.348f,0},{.063f,.115f,.174f},.051f);
    }else m.roundBox({-.28f,.638f,0},{.083f,.159f,.285f},.052f);
    for(float side:{-1.f,1.f}){
      float z=side*.344f;
      m.st=alloy;m.cyl({-.11f,.45f,z},{.173f,.749f,z},.022f,.027f,14);
      m.st=black;m.roundBox({.136f,.773f,z},{.262f,.035f,.077f},.027f);
      m.st=lamp;m.box({.196f,.767f,z+side*.078f},{.146f,.003f,.002f});
    }
    // Rear diagnostic display, moving plethysmogram and index tracks.
    m.st=black;m.roundBox({-1.31f,1.47f,-1.97f},{.77f,.43f,.064f},.058f);
    for(int i=0;i<60;i++){
      float h=.015f+.032f*(1+sinf(.7f*i+t*3))+.29f*powf(.5f+.5f*cosf(.24f*i-t*3),24);
      m.st=i%13?lamp:whiteLamp;m.box({-1.96f+.022f*i,1.29f+h*.5f,-1.9f},{.006f,h*.5f,.004f});
    }
  }
  void staff(MB &b)const{
    Mood face;face.shut=flinch*.96f;face.brow=-.12f-.35f*flinch;face.lcClock=t;
    drawPerson(b,sk,dex,0,face);
    vec3 pos{.087f,0,-.752f};
    Skel doc=walkSkel(pos,1.53f,0,0,0,0,false,tech,clinic+116);
    auto j=doc.j;
    float arm=smooth(.15f,.85f,t)*smooth(4.06f,3.17f,t);
    vec3 chart=pos+vec3{.074f,1.201f+.054f*arm+breathe,.325f};
    j[J_LOOK]=j[J_HEAD]+norm(lerpM(chart-j[J_HEAD],sk.j[J_HEAD]-j[J_HEAD],arm*.76f+.08f))*.2f;
    for(int q=0;q<2;q++){
      int h=q?J_HAR:J_HAL;
      j[h]=chart+(q?vec3{-.159f+arm*.15f,.108f-.065f*arm+.009f*sinf(t*11),-.04f}:vec3{.091f,-.044f,-.023f});
      j[h-1]=ik2(j[h-2],j[h],UARM*tech.scale,FARM*tech.scale,{q?-1.f:1.f,-1.f,-.62f});
      j[q?J_PMR:J_PML]=j[h]+vec3{.017f,q?.068f:-.058f,.005f};
    }
    drawPerson(b,doc,tech,0);
    MB m=b;m.X=mTrans(chart)*mQuat(qaxis(f,.64f));m.st=black;m.roundBox({},{.138f,.095f,.011f},.01f);
    m.st=lamp;m.box({.008f,.044f,.012f},{.105f,.0037f,.002f});
    m.X=mat4();m.st=alloy;
    vec3 tip=j[J_HAR]+vec3{.059f,-.061f,.037f};
    m.cyl(tip,j[J_HAR]*2.f-tip,.002f,.006f,9);m.st=hot;m.ball(tip,{.005f,.005f,.005f},8,5);
  }

  void draw(MB &b)const{
    backroom(b);staff(b);
    Fitting{k,t,attach,wake,release,test,anchor,normal,axis,true,light}.implant(b);
    if(k==TENDON){
      const Socket pair=mountAt(sk.j,k,false);
      Fitting{k,t,attach,wake,1,test,pair.anchor,pair.normal,pair.axis,true,light}.implant(b);
    }
    auto bulb=[](vec3 p,unsigned c,float intensity,float range,vec3 tube=vec3{}){
      auto &b=R.light(p,rgb(c)*intensity,range);b.air=.08f;b.tube=tube;
    };
    bulb({1.12f,2.04f,.69f},0xffdfca,2.71f,3.24f,{.18f,0,0});
    bulb({-.84f,1.81f,-.83f},light,4.2f,3.67f,{0,.19f,0});
    bulb({.69f,1.17f,-1.34f},0x9ebdff,1.77f,2.42f);
    bulb({-.64f,.83f,1.09f},0x4275ec,1.15f,2.61f);
    bulb(anchor+normal*.188f+up*.13f,col,.138f+.23f*flinch,.55f);
    bulb(anchor+normal*.4f+f*.165f+up*.12f,0xe3f6ff,.34f,.78f);
    bulb({.41f,2.19f,1.76f},light,1.58f,3.93f);
  }
  void titles(GLuint fb,int pw,int ph)const{
    ink.begin(fb,pw,ph);
    float h=ink.H*.078f,w=ink.W;
    ink.box(0,0,w,h,0,color(0x02060b));ink.box(0,ink.H-h,w,h,0,color(0x02060b));
    ink.text(FN_CAPS,15,37,h*.5f,color(light),(panel.preview?"REPLAY    /    ":"PATCH    /    ")+std::string(ChromeArt::name(clinic)));
    ink.text(FN_CAPS,13,w-37,h*.5f,color(dim),Gamepad::connected?"A     SKIP":"ENTER     SKIP",1);
    glyph(k,51,ink.H-h*.5f,1,col);
    ink.text(FN_CAPS,17,80,ink.H-h*.5f,color(white),stock[k].name);
    ink.text(FN_DIN,14,w-37,ink.H-h*.5f,color(col),t<1.17f?"CALIBRATING":t<2.71f?"FITTING":"LINK ESTABLISHED",1);
    ink.box(0,ink.H-h,w*sat(t/Session::finish),1.5f,0,color(col));
    ink.flush();
  }
};
}
