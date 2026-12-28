  void relay(MB m,const mat4 &frame) const {
    // Right temple. Work in millimetres, X toward the eye, Y out, Z down.
    // The saddle and its three buried leads stay on the patient. The
    // optical movement slides into the bearing at the end of the fitting.
    const mat4 base=frame*mScale(.001f);
    m.X=base;
    const vec3 N{0,1,0};
    const Finish gun=S(0x36404b,M_METAL,.24f,0,.79f),
        smoked=S(0x10111a,M_METAL,.112f,0,.63f),
        bronze=S(0x925429,M_METAL,.32f,0,.80f);
    const float on=powered?wake:0;
    const Finish signal=on>.01f?hot:smoked;
    auto radial=[](float a){return vec3{cosf(a),0,-sinf(a)};};
    // A turned profile with separate normals at the polished lands.
    auto land=[&](float x,float a,float y,float b,Finish finish,
                  float start=0.f,float arc=TAU,int steps=36){
      uint32_t first=(uint32_t)m.out->v.size();
      m.st=finish;
      for(int edge=0;edge<2;edge++)for(int i=0;i<=steps;i++){
        float u=float(i)/steps;
        vec3 d=radial(start+u*arc);
        m.vert(d*(edge?y:x)+N*(edge?b:a),N*(y-x)-d*(b-a),{u*.1f,edge*.004f});
      }
      m.grid(first,1,steps);
    };
    // Swept dovetails. The dark lower flange disappears under the skin,
    // leaving a bevel, a brass conductor and a narrow ceramic separator.
    auto trace=[&](std::initializer_list<vec3> run,float width,Finish core){
      const vec3 *p=run.begin();
      const int last=(int)run.size()-1;
      const float rail[]={-1,-1,-.77f,-.5f,-.32f,.32f,.50f,.77f,1,1};
      const float rise[]={-7,-.6f,.37f,.37f,.52f,.52f,.37f,.37f,-.6f,-7};
      const Finish material[]={black,alloy,gun,bronze,core,bronze,gun,steel,black};
      // Share vertices along each uninterrupted face, keep the folds hard.
      for(int j=0;j<9;++j){
        uint32_t first=(uint32_t)m.out->v.size();
        m.st=material[j];
        for(int i=0;i<=last;++i){
          vec3 line=norm(p[std::min(last,i+1)]-p[std::max(0,i-1)]);
          vec3 right=norm(cross(N,line)),out=cross(line,right);
          float w=width*(1-.55f*smooth(.56f,1.f,float(i)/last));
          vec3 n=out*(w*(rail[j+1]-rail[j]))-right*(rise[j+1]-rise[j]);
          for(int q=j;q<=j+1;++q)
            m.vert(p[i]+right*(w*rail[q])+N*rise[q],n,{i*.006f,rail[q]*.003f});
        }
        m.grid(first,last,1);
      }
      vec3 tip=p[last];
      m.st=brass;m.cyl(tip-N*4,tip+N*.72f,width*.72f,width*.61f,10);
      m.st=core;m.cyl(tip+N*.72f,tip+N*.94f,width*.38f,width*.32f,8);
    };
    trace({{12,-7,-9},{18,-12,-12},{24,-18,-13},{31,-22,-13},
           {38,-24,-14},{42,-25,-17},{47,-28,-21},{54,-30,-22},{61,-34,-22}},
           3.15f,brass);
    trace({{15,-8,2},{20,-15,3},{25,-19,5},{29,-22,11},{32,-24,17},
           {37,-26,20},{45,-29,21},{51,-31,22},{57,-33,26},{62,-36,31}},
           2.64f,signal);
    trace({{-13,-8,9},{-16,-11,15},{-16,-13,22},{-14,-15,29},
           {-9,-17,35},{-5,-19,38},{1,-21,39},{5,-24,39}},
           2.23f,brass);
    // Recessed cup, dark isolation gasket and a split retaining collar.
    land(21,-7,15,-32,rubber);
    land(20,-4,21,-7,gun);
    land(18.9f,-3.3f,20,-4,alloy);
    land(15,-3.3f,18.9f,-3.3f,black);
    m.st=gun;m.cyl({0,-14,0},{0,-5,0},16,16,32);
    for(int i=0;i<3;i++){
      float a=TAU*i/3+.26f;
      land(18.9f,-3,20,-3.8f,i?steel:brass,a,1.42f,10);
    }

    // Bayonet cartridge. Its undercut can be seen as the tool approaches.
    m.X=base*mTrans({0,160*(1-attach),0});
    m.st=black;m.cyl({0,-7,0},{0,-2.36f,0},14.8f,16.9f,32);
    land(17.9f,-1,16.9f,-3,gun);
    land(17.9f,1.04f,17.9f,-1,brass);
    land(16.6f,2.4f,17.9f,1.04f,alloy);
    land(13.6f,2.4f,16.6f,2.4f,gun);
    land(12.9f,2.73f,13.6f,2.4f,steel);
    land(12.2f,2.73f,12.9f,2.73f,brass);
    land(12.2f,1.1f,12.2f,2.73f,bronze);
    land(10.9f,1.1f,12.2f,1.1f,signal);
    land(10.5f,1.54f,10.9f,1.1f,alloy);
    land(10.5f,.2f,10.5f,1.54f,black);
    // Index marks and a stepped sweep of the thirty-second hand.
    for(int i=0;i<30;i++){
      float a=i*TAU/30;
      bool major=i%5==0;
      land(major?13.77f:14.81f,2.63f,16.41f,2.63f,
           major?brass:alloy,a,major?.09f:.039f,1);
    }
    float sweep=on*(1.81f+.45f*test);
    land(13.68f,2.84f,14.48f,2.84f,signal,sweep,1.31f,8);
    land(13.68f,2.84f,14.48f,2.84f,brass,sweep+1.48f,.44f,4);

    // Seven swept titanium leaves over a smoked optical well. The throat
    // opens at link-up and briefly stops down for the reflex self-test.
    m.st=smoked;m.cyl({0,-2.58f,0},{0,.21f,0},10.8f,10.8f,32);
    land(1.42f,.5f,4.84f,.5f,signal,0,TAU,24);
    land(.86f,.69f,1.42f,.5f,brass,0,TAU,16);
    const float aperture=1.77f+on*(2.68f-1.6f*test+.7f*sinf(PI*on));
    for(int j=0;j<7;j++){
      float a=j*TAU/7+on*(.68f-.29f*test);
      auto edge=[&](float u,float offset){
        float angle=a+.78f*u+offset;
        return radial(angle)*lerpM(aperture,10.56f,u)+N*(1.06f-.26f*u+.28f*offset);
      };
      for(int q=0;q<4;q++){
        float u=q*.25f,v=u+.25f;
        m.st=j%2?gun:shell;
        m.quad(edge(u,0),edge(v,0),edge(v,.80f),edge(u,.80f));
        m.st=steel;
        m.quad(edge(u,.80f),edge(v,.80f),edge(v,.86f),edge(u,.86f));
      }
    }
  }
