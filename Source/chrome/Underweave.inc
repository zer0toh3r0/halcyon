// Match the coat after its seams and the shoulder weld have been solved.
// x is arc length in turns from the zip, z is height above the waist.
// The prepared carrier stays on the coat while the press seats the scales.
namespace Chrome {
template<class Tailor>
static void cuirass(MB m,const Tailor &lay,const WearState &kit,vec3 front){
  const bool clinic=kit.installing&(1<<WEAVE), live=kit.power&(1<<WEAVE);
  const float time=kit.surgery;
  const float ready=clinic?smooth(1.33f,2.12f,time):1.f;
  const float opening=clinic?smooth(2.1f,2.6f,time):live?1.f:0.f;
  const float force=clinic?smooth(3.12f,3.54f,time)*smooth(4.38f,3.65f,time):smooth(0,.43f,kit.shield);
  const auto lining=S(0x11151e,M_RUBBER,.64f), seal=S(0x1d2732,M_METAL,.42f,0,.39f),
    shell=S(0x495767,M_METAL,.32f,0,.65f), crest=S(0x667685,M_METAL,.288f,0,.71f),
    brushed=S(0x9caab5,M_METAL,.25f,0,.8f), brass=S(0xe4ac73,M_METAL,.245f,0,.79f),
    dark=S(0x0a1018,M_METAL,.4f,0,.4f);
  // A coarse continuous pattern removes small folds from the hard outer
  // shell without losing the animated twist from shoulders to waist.
  constexpr int W=20,H=12;
  vec3 base[H+1][W+1],normal[H+1][W+1];
  for(int z=0;z<=H;z++)for(int x=0;x<=W;x++)
    base[z][x]=lay(.45f-.4f*x/W,.103f+.363f*z/H,0,false,&normal[z][x]);
  auto cloth=[&](float x,float z,float lift){
    float a=sat(.5f+x/.4f)*W,b=sat((z-.103f)/.363f)*H;
    int i=std::min(int(a),W-1),j=std::min(int(b),H-1);
    auto sample=[&](const vec3 (*p)[W+1]){
      return lerpM(lerpM(p[j][i],p[j][i+1],a-i),lerpM(p[j+1][i],p[j+1][i+1],a-i),b-j);
    };
    return sample(base)+norm(sample(normal))*lift;
  };
  auto light=[&](float phase){
    float v=smooth(phase,phase+.31f,opening);
    return v<.01f?dark:S(lerpM(rgb(0x352346),rgb(0xd0a6ff),v),M_GLOW,.22f,v*(.55f+force*.44f));
  };
  const vec3 travel=front*(.16f*(1.f-ready));
  // Each lamina has a rolled perimeter, a cut edge and a dark gasket.
  auto plate=[&](auto point,int rows,int cols,Finish face,float side,float h){
    auto skin=[&](float t,float u){
      float bevel=std::min(std::min(t,1-t)*rows,std::min(u,1-u)*cols);
      return point(t,u,h-.0036f*(1-smooth(0,.95f,bevel)));
    };
    lcPanel(m,rows,cols,skin,face,side,{.18f,.12f});
    for(int edge=0;edge<4;edge++){
      auto wall=[&](float s,float u){
        float x=edge==0?0:edge==1?1:u,y=edge==2?0:edge==3?1:u;
        return point(x,y,lerpM(-.004f,h-.0036f,s));
      };
      lcPanel(m,1,edge<2?cols:rows,wall,seal,side*((edge==0||edge==3)?1.f:-1.f),{.13f,.01f});
    }
  };
  for(float hand:{-1.f,1.f}){
    // Armour carrier under the floating ribs. It follows the opening of
    // the collar and stops at the armpit so the arm can cross the chest.
    auto carrier=[&](float t,float u){
      float width=.167f+.017f*sinf(t*PI)-.043f*smooth(.65f,1,t);
      return cloth(hand*u*width,lerpM(.112f+.057f*u,.442f+.011f*u-.082f*powf(u,4.f),t),.014f);
    };
    lcPanel(m,10,14,carrier,lining,hand,{.19f,.32f});
    lcCord(m,10,[&](float a){return carrier(a,1);},.0034f,seal);
    auto pec=[&](float t,float u,float h){
      float lower=.260f+.086f*u-.034f*u*u;
      float upper=.429f+.026f*smooth(.02f,.6f,u)-.050f*smooth(.67f,1,u);
      float inner=.007f+.009f*smooth(.63f,1,t);
      float outer=.165f-.014f*t-.028f*smooth(.55f,1,t);
      float x=lerpM(inner,outer,u);
      float y=lerpM(lower,upper,t);
      float dome=.011f*sinf(PI*u)*sinf(PI*t);
      return cloth(hand*x,y,.022f+h+dome)+travel;
    };
    plate(pec,10,16,shell,hand,.0125f);
    // Gold folded edge at the clavicle. Recessed chevron light under it.
    auto seam=[&](float u){return .715f+.045f*u+.066f*smooth(.5f,.83f,u);};
    lcPanel(m,2,16,[&](float a,float b){return pec(lerpM(seam(b),.984f,a),b,.0133f);},crest,hand,{.15f,.04f});
    lcCord(m,16,[&](float u){return pec(.955f,.03f+.94f*u,.0136f);},.0017f,brass);
    lcCord(m,16,[&](float u){float x=.018f+.964f*u;return pec(seam(x),x,.0137f);},.0031f,dark);
    lcCord(m,14,[&](float u){float x=.048f+.763f*u;return pec(seam(x),x,.0161f);},.00145f,light(.19f));
    // Three recessed gills on the outer edge, no box-shaped emitters.
    for(int i=0;i<3;i++){
      float v=.21f+.118f*i;
      lcPanel(m,2,6,[&](float r,float u){return pec(v+.047f*r+.081f*u,.64f-.04f*i+.291f*u,.0137f);},dark,hand,{.05f,.009f});
      lcCord(m,5,[&](float u){return pec(v+.081f*u,.64f-.04f*i+.291f*u,.0143f);},.0013f,brushed);
    }
    lcCord(m,14,[&](float u){return pec(.049f,.033f+.93f*u,.012f);},.002f,brushed);
    for(int j=0;j<3;j++){
      float seat=clinic?smooth(1.76f+.073f*j,2.13f+.073f*j,time):1.f;
      auto rib=[&](float t,float u,float h){
        float x=lerpM(.008f+.009f*smooth(.77f,1,t),.185f-.012f*j-.006f*t,u);
        float y=.214f-.049f*j+.074f*u-.022f*u*u+.049f*t+.003f*(1-t)*sinf(PI*u);
        return cloth(hand*x,y,.018f+h+.004f*t+.019f*(1-seat)+.002f*force)+travel;
      };
      plate(rib,5,14,j==1?seal:shell,hand,.009f);
      lcCord(m,13,[&](float u){return rib(.85f,.04f+.92f*u,.0096f);},.00155f,j==0?brass:brushed);
      lcCord(m,5,[&](float u){return rib(.34f,.05f+.25f*u,.0095f);},.0016f,light(.25f+.18f*j));
    }
  }
  // Slim forged sternum guard. The inset line travels up to the collar.
  auto keel=[&](float t,float u,float h){
    float w=.0075f+.011f*smooth(0,.44f,t)+.008f*smooth(.8f,1,t);
    float v=.115f+.308f*t+.011f*fabsf(2*u-1);
    return cloth((2*u-1)*w,v,.026f+h+.006f*(1-fabsf(2*u-1)))+travel;
  };
  plate(keel,18,6,seal,1,.014f);
  for(float sign:{-1.f,1.f})
    lcCord(m,14,[&](float u){return keel(.104f+.806f*u,.5f+sign*.347f,.0145f);},.0015f,crest);
  for(int i=0;i<3;i++)lcCord(m,3,[&](float u){return keel(.517f+.08f*i+.056f*u,.5f,.015f);},.0023f,light(.11f*i));
  for(float sign:{-1.f,1.f})lcCord(m,4,[&](float u){return keel(.825f+u*.026f,.5f+u*sign*.31f,.016f);},.002f,brass);
}
}
