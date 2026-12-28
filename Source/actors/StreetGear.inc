// An accessory belongs to the walking skeleton. A camera replay can draw it
// without asking the simulation if a person still exists or what time it is.
namespace StreetCast {
static bool carrying(const NpcS &n) {
  return n.pose==PK_NONE && (n.hold==HD_NONE || n.hold==HD_POINT || n.hold==HD_STIR || n.hold==HD_CHECK)
      && !(n.kit&(KT_UMBRELLA|KT_DOG|KT_PRAM)) && !n.gone;
}
static void props(MB &b,const NpcS &n,const Look &l,const Skel &k,const Snap &s,bool fine) {
  const Gear g=gear(l.streetRole);
  if(g==None || n.gone || n.pose==PK_RAGDOLL || n.pose==PK_FALLEN || n.hold==HD_DIVE)return;
  const vec3 *j=k.j;
  const mat4 was=b.X;
  const Finish old=b.st;
  const Finish steel=S(0x9ca3a6,M_METAL,.34f,0,.70f), black=S(0x212329,M_RUBBER,.64f),
    tape=S(l.trim,M_CLOTH,.65f), lit=S(l.trim,M_GLOW,.31f,.42f), brass=S(0xba8645,M_METAL,.32f,0,.62f);
  const int N=fine?18:7;
  auto shell=[&](vec3 at,vec3 half,float r) {
    if(fine)b.roundBox(at,half,r);else b.box(at,half);
  };
  if(g<=Tray && carrying(n)) {
    const vec3 fw=yawDir(n.yaw),up{0,1,0},right{-fw.z,0,fw.x};
    vec3 hand=j[J_HAR]+norm(j[J_HAR]-j[J_ELR])*.052f;
    if(g==Case || g==Jug)hand+=right*.018f;
    b.X=mAt(hand,n.yaw);
    if(g==Case || g==Jug || g==Lantern) {
      b.st=g==Lantern?brass:black;
      b.cyl({-.068f,0,0},{.068f,0,0},.011f,.011f,6);
      for(float x:{-.063f,.063f})b.cyl({x,0,0},{x,-.078f,0},.009f,.009f,5,false);
    }
    if(g==Jug) {
      // Moulded can with two strengthening ribs, offset cap and waterproof label.
      b.st=S(0x507ba0,M_PLAIN,.29f);
      if(fine){
        HAL::Ring profile[8];int ix=0;
        for(vec3 slice:{vec3{-.366f,.104f,.064f},vec3{-.36f,.118f,.078f},vec3{-.349f,.122f,.082f},vec3{-.298f,.122f,.082f},
                        vec3{-.143f,.122f,.082f},vec3{-.101f,.117f,.077f},vec3{-.071f,.098f,.061f},vec3{-.065f,.084f,.052f}})
          profile[ix++]={{0,slice.x,0},{slice.y,0,0},{0,0,slice.z},b.st.col,M_PLAIN,.31f};
        b.loft(profile,8,24,true,.47f);
        for(float y:{-.148f,-.292f}){
          int n0=0;
          for(float k:{-1.f,-.62f,.62f,1.f}){
            float w=fabsf(k)>.8f?.996f:1.034f;
            profile[n0++]={{0,y+.009f*k,0},{.122f*w,0,0},{0,0,.082f*w},rgb(0x86b9cc),M_PLAIN,.38f};
          }
          b.loft(profile,4,24,false,.47f);
        }
      }else{
        shell({0,-.214f,0},{.122f,.153f,.082f},.027f);
        b.st=S(0x86b9cc,M_PLAIN,.38f);
        for(float y:{-.148f,-.292f})shell({0,y,0},{.126f,.009f,.086f},.007f);
      }
      b.st=black;b.cyl({.093f,-.086f,0},{.093f,-.043f,0},.024f,.024f,N);
      if(fine){
        // Recessed liquid sight gauge and a seal over the cap.
        for(float o:{-1.f,1.f}){
          b.st=black;shell({-.065f,-.218f,o*.082f},{.016f,.059f,.004f},.003f);
          b.st=lit;b.box({-.065f,-.239f,o*.087f},{.011f,.034f,.002f});
          b.st=steel;
          for(int k=0;k<5;k++)b.box({-.043f,-.260f+k*.021f,o*.084f},{.006f,.002f,.002f});
          b.st=S(0xd7d9bb,M_PLAIN,.54f);
          shell({.032f,-.215f,o*.082f},{.054f,.037f,.002f},.001f);
          b.st=black;
          for(int k=0;k<7;k++)b.box({-.003f+k*.006f,-.22f,o*.085f},{k%2?.001f:.002f,.018f,.001f});
          b.st=S(0x356894,M_PLAIN,.36f);
          b.cyl({.058f,-.218f,o*.084f},{.058f,-.218f,o*.086f},.018f,.018f,14);
        }
        b.st=steel;b.cyl({.093f,-.048f,0},{.093f,-.042f,0},.025f,.025f,N);
      }else{b.st=lit;b.box({.035f,-.221f,.082f},{.039f,.021f,.003f});}
    } else if(g==Case) {
      b.st=S(l.trim*.72f,M_METAL,.53f,0,.35f);
      shell({0,-.162f,0},{.184f,.098f,.082f},.015f);
      b.st=black;b.box({0,-.122f,0},{.185f,.008f,.083f});
      b.st=steel;
      for(float x:{-.106f,.106f}){
        b.box({x,-.126f,.082f},{.019f,.031f,.005f});
        if(fine){
          b.st=black;b.box({x,-.119f,.088f},{.012f,.018f,.002f});
          b.st=steel;b.cyl({x-.019f,-.116f,.091f},{x+.019f,-.116f,.091f},.004f,.004f,7);
        }
      }
      if(fine){
        for(float o:{-1.f,1.f}){
          b.st=black;
          shell({o*.147f,-.161f,0},{.014f,.102f,.085f},.009f);
          b.st=steel;
          for(float y:{-.087f,-.217f})b.cyl({o*.147f,y,.084f},{o*.147f,y,.088f},.006f,.005f,7);
        }
        b.st=black;
        for(int k=0;k<4;k++)shell({-.061f+.017f*k,-.20f,.082f},{.005f,.023f,.002f},.001f);
        b.st=lit;shell({.044f,-.198f,.082f},{.024f,.008f,.002f},.0018f);
      }
    } else if(g==Lantern) {
      b.st=brass;
      b.cyl({0,-.065f,0},{0,-.11f,0},.055f,.092f,N);
      b.cyl({0,-.255f,0},{0,-.227f,0},.083f,.076f,N);
      b.st=S(0xffbc55,M_GLOW,.29f,1.08f);
      b.cyl({0,-.231f,0},{0,-.104f,0},.055f,.069f,N,false);
      b.st=black;
      for(float z:{-.05f,.05f})for(float x:{-.05f,.05f})b.cyl({x,-.24f,z},{x,-.105f,z},.006f,.006f,6,false);
      if(fine){
        b.st=brass;
        for(float y:{-.125f,-.205f})b.cyl({0,y,0},{0,y+.006f,0},.071f,.072f,N,false);
        b.cyl({0,-.254f,0},{0,-.277f,0},.066f,.032f,N);
        b.st=black;b.cyl({0,-.079f,0},{0,-.083f,0},.069f,.073f,N,false);
      }
    } else if(g==Pennant) {
      b.st=brass;b.cyl({0,-.16f,0},{0,.81f,0},.009f,.007f,7);
      b.st=lit;b.ball({0,.825f,0},{.018f,.021f,.018f},6,4);
      // A rippling, double-sided tour pennant with an illuminated hem.
      const float phase=s.t*3.1f+n.id;
      auto flap=[&](float t,float h){return vec3{-.30f*t,.79f-.15f*h-.045f*t*t,t*(.11f+.045f*sinf(phase-t*5.f))};};
      for(int q=0;q<4;q++){
        float a=q*.25f,d=a+.25f;
        vec3 u=flap(a,0),v=flap(d,0),w=flap(d,1),p=flap(a,1);
        b.st=S(q==2?0x2a5a58:0xb76a26,M_CLOTH,.78f);
        b.quad(u,v,w,p);b.quad(p,w,v,u);
        b.st=lit;b.cyl(p,w,.005f,.005f,4,false);
      }
    } else if(g==Tray) {
      b.st=steel;
      b.cyl({0,.009f,0},{0,.033f,0},.133f,.146f,N);
      b.st=S(0xe0cfa6,M_PLAIN,.32f);
      b.cyl({0,.033f,0},{0,.108f,0},.056f,.109f,N);
      b.st=S(0xa4421c,M_PLAIN,.52f);
      b.cyl({0,.108f,0},{0,.11f,0},.097f,.097f,N);
      if(fine){
        b.st=tape;b.cyl({0,.087f,0},{0,.096f,0},.096f,.102f,N,false);
        b.st=brass;b.cyl({0,.106f,0},{0,.112f,0},.109f,.109f,N,false);
        for(int i=0;i<11;i++){
          float a=i*2.39f, r=.019f+.0053f*i;
          b.st=S(i%3?0x90a652:0xfbc45d,M_PLAIN,.62f);
          b.ball({r*cosf(a),.11f,r*sinf(a)},{.014f,.007f,.009f},6,4);
        }
        b.st=S(0xe4c278,M_WOOD,.65f);
        for(float z:{-.01f,.01f})b.cyl({.014f,.11f,.038f+z},{.127f,.228f,.082f+z*1.6f},.002f,.004f,6);
      }
      if(n.hold==HD_STIR) {
        b.X=was;b.st=steel;
        vec3 dip=hand+up*.118f+right*(.045f*sinf(s.t*3.f+n.id));
        b.cyl(dip,j[J_HAL]+norm(j[J_HAL]-dip)*.052f,.007f,.009f,6);
      }
    }
    if(n.hold==HD_CHECK && g==Case) {
      b.X=mAt(j[J_HAL]+fw*.045f,n.yaw);
      b.st=black;shell({0,0,0},{.045f,.084f,.018f},.008f);
      b.st=lit;b.box({0,.009f,.019f},{.034f,.048f,.002f});
      b.st=steel;b.cyl({.022f,.072f,0},{.022f,.159f,0},.005f,.003f,5);
    }
  }
  if(g>=Roll || g==Lantern) {
    vec3 u=norm(j[J_NECK]-j[J_CHEST]),r=norm(j[J_SHR]-j[J_SHL]),f=norm(cross(u,r));
    b.X=frame(f,u,cross(f,u),j[J_CHEST]);
    const float x=-.16f-l.bulk*.11f;
    if(g==Roll) {
      b.st=S(l.streetRole==Roofer?0x33639b:0x426e68,M_CLOTH,.66f);
      b.cyl({x,.078f,-.224f},{x,.078f,.224f},.084f,.084f,N);
      b.st=black;
      for(float z:{-.122f,.122f})b.cyl({x,.078f,z-.013f},{x,.078f,z+.013f},.088f,.088f,N,false);
      b.st=tape;b.cyl({x,.078f,-.225f},{x,.078f,.225f},.047f,.047f,N);
      if(fine){
        for(float o:{-1.f,1.f}){
          b.st=black;
          for(int k=0;k<3;k++){
            const float size=.067f-.019f*k;
            b.cyl({x,.078f,o*(.2255f+.0007f*k)},{x,.078f,o*(.2259f+.0007f*k)},size,size,18);
            b.st=tape;
          }
          b.st=black;b.cyl({x,.078f,o*.226f},{x,.078f,o*.228f},.017f,.017f,12);
          b.st=steel;shell({x-.086f,.08f,o*.122f},{.008f,.022f,.017f},.003f);
        }
      }
    } else if(g==Air) {
      for(float z:{-.074f,.074f}) {
        b.st=steel;b.cyl({x,-.275f,z},{x,.045f,z},.062f,.062f,N);
        b.cyl({x,.045f,z},{x,.085f,z},.062f,.022f,N);
        b.st=black;b.cyl({x,.085f,z},{x,.114f,z},.017f,.017f,6);
        b.st=tape;
        for(float y:{-.23f,-.015f})b.cyl({x,y,z},{x,y+.032f,z},.064f,.064f,N,false);
        if(fine){
          b.st=brass;b.cyl({x,.092f,z},{x,.102f,z},.022f,.022f,12);
          b.st=black;
          vec3 prev{x,.114f,z};
          for(int i=1;i<=9;i++){
            float a=i/9.f;
            vec3 tip{x+.154f*a,.116f+.044f*sinf(PI*a)-.097f*a,z*(1.f+.69f*a)};
            b.cyl(prev,tip,.008f,.008f,6,false);prev=tip;
          }
          b.st=lit;b.cyl({x,-.183f,z},{x,-.178f,z},.063f,.063f,N,false);
        }
      }
    } else if(g==Sprouts) {
      b.st=S(0x896344,M_WOOD,.65f);shell({x,.008f,0},{.076f,.058f,.144f},.009f);
      for(int i=0;i<8;i++){
        vec3 root{x,.059f,.086f*(i%3-1)},tip=root+vec3{-.10f+.058f*(i%4),.15f+.064f*(i%2),.083f*sinf(i*2.7f)};
        b.st=S(i&1?0x598545:0x8db748,M_CLOTH,.73f);
        b.cyl(root,lerpM(root,tip,.65f),.006f,.026f,4,false);
        b.cyl(lerpM(root,tip,.65f),tip,.026f,.001f,4,false);
      }
    } else if(g==Plans) {
      for(float z:{-.11f,.11f}) {
        b.st=S(l.streetRole==Books?0xc6aa76:0xc2cbcb,M_PLAIN,.84f);
        b.cyl({x,-.22f,z},{x,.18f,z},.039f,.039f,N);
        b.st=tape;b.cyl({x,.035f,z},{x,.071f,z},.041f,.041f,N,false);
      }
    } else if(g==Spool) {
      b.st=tape;b.cyl({x-.066f,-.08f,0},{x,-.08f,0},.116f,.116f,N);
      b.st=black;
      for(float d:{-.075f,-.004f})b.cyl({x+d,-.08f,0},{x+d+.012f,-.08f,0},.137f,.137f,N);
      b.st=steel;b.cyl({x-.087f,-.08f,0},{x,-.08f,0},.046f,.046f,N);
    } else if(g==Pack) {
      // External courier pod sits on the existing soft pack's mounting rails.
      HAL::Ring pod[6];int i=0;
      for(vec3 s0:{vec3{-1,.59f,.61f},vec3{-.90f,.93f,.93f},vec3{-.65f,1,1},
                    vec3{.55f,.99f,1},vec3{.87f,.85f,.94f},vec3{1,.44f,.67f}})
        pod[i++]={{x-.044f,-.08f+.144f*s0.x,0},{.047f*s0.y,0,0},{0,0,.139f*s0.z},l.bagC,M_PLAIN,.42f};
      b.st={};b.loft(pod,6,N,true,.62f);
      b.st=black;shell({x-.089f,-.08f,0},{.009f,.077f,.105f},.008f);
      b.st=lit;b.box({x-.099f,-.043f,0},{.002f,.005f,.078f});
      if(fine){
        b.st=steel;
        for(float z:{-.082f,.082f})for(float y:{-.02f,-.145f})b.cyl({x-.1f,y,z},{x-.096f,y,z},.004f,.004f,6);
        for(int k=0;k<4;k++)b.box({x-.1f,-.118f+k*.013f,.04f},{.001f,.003f,.027f});
        b.st=tape;
        for(float y:{-.112f,-.088f})for(float o:{-1.f,1.f})
          b.cyl({x-.101f,y,-.041f},{x-.101f,y+.014f,-.041f+.023f*o},.004f,.004f,6,false);
      }
    } else {
      b.st=black;shell({x,-.09f,0},{.045f,.144f,.104f},.013f);
      b.st=g==Lantern?brass:steel;
      for(float z:{-.074f,0.f,.074f})b.cyl({x-.04f,-.198f,z},{x-.04f,.04f,z},.032f,.032f,N);
      b.st=lit;b.box({x-.073f,-.117f,0},{.004f,.009f,.096f});
    }
  }
  b.X=was;b.st=old;
}
} // StreetCast
