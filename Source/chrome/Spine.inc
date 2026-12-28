  void spine(MB m,const mat4 &frame) const {
    // Cold Loop. Dimensions in millimetres. The black saddle and the floating
    // ribs stay on the patient while the driver seats the twin pump cartridge.
    const mat4 basis=frame*mScale(.001f);
    const float spin=powered?wake:0.f,load=spin*test;
    const Finish titanium=S(0x9caab2,M_METAL,.268f,0,.79f),
      graphite=S(0x384553,M_METAL,.28f,0,.67f),satin=S(0xd5a363,M_METAL,.29f,0,.78f),
      carbon=S(0x0d151c,M_RUBBER,.65f),flow=spin>.01f?hot:S(0x223634,M_METAL,.26f,0,.44f);
    auto camber=[](float x){return -.00056f*x*x;};

    // Sweep rounded sections along each centreline. Use both surface
    // derivatives for normals so tapered tips and swept roots catch light.
    auto sweep=[&](Finish paint,int steps,int sides,auto point){
      m.st=paint;
      const auto base=uint32_t(m.out->v.size());
      // Reuse every station for adjacent derivatives. Only three rows of
      // points are needed even for the full-length coolant lines.
      vec3 path[3][16];
      auto station=[&](int row){
        for(int j=0;j<sides;j++)path[row%3][j]=point(float(row)/steps,j*(TAU/sides));
      };
      station(0);
      for(int row=0;row<=steps;row++){
        if(row<steps)station(row+1);
        const auto *here=path[row%3],*prev=path[std::max(row-1,0)%3],*next=path[std::min(row+1,steps)%3];
        for(int j=0;j<=sides;j++){
          int n=j%sides;
          vec3 d=next[n]-prev[n],tangent=here[(j+1)%sides]-here[(j+sides-1)%sides];
          m.vert(here[n],norm(cross(d,tangent)),{float(row)/steps,float(j)/sides});
        }
      }
      m.grid(base,steps,sides);
    };
    auto fairing=[&](Finish paint,float x0,float length,float level,float height,float width,int steps){
      sweep(paint,steps,16,[&](float u,float a){
        float f=-cosf(u*PI),x=x0+length*f;
        float taper=sqrtf(std::max(.0001f,1-f*f*f*f*f*f));
        float c=cosf(a),s=sinf(a);
        float waist=.93f+.07f*sinf(.031f*x+1.15f);
        return vec3{x,camber(x)+level+height*c*(1+.36f*s*s)*taper,
                    -width*waist*s*(1+.36f*c*c)*taper};
      });
    };
    m.X=basis;
    fairing(carbon,0,144,-19,30,56,20);
    fairing(graphite,0,141,-4,18,53,18);
    for(float side:{-1.f,1.f}){
      // Separate overlapping vanes with swept noses. The test cycle opens
      // the side vents, limited by the left shoulder's deck cradle.
      for(int j=-5;j<=5;j++){
        float x0=24.f*j;
        float length=65.f-1.08f*j*j+3.1f*spin+3.4f*load;
        sweep(j%3==0?titanium:alloy,6,8,[&](float u,float a){
          float f=.5f-.5f*cosf(PI*u);
          float x=x0-8.f*f*f;
          float w=2*f-1,scale=sqrtf(std::max(.0001f,1-w*w*w*w));
          float c=cosf(a),s=sinf(a);
          return vec3{x+9.9f*c*(1+.36f*s*s)*scale,
                      camber(x)+4-13*f*f+(2*spin+4*load)*f-side*s*13.4f*scale,
                      side*lerpM(19.f,length,f)};
        });
      }
      // Braided return under each bank of ribs, with small brass ferrules.
      for(int j=-4;j<=4;j++){
        float x=24.f*j+8.f,z=side*(54.f-.53f*j*j);
        m.st=graphite;m.cyl({x-8,camber(x)-2,z},{x+9,camber(x)-2,z},6,6,6,false);
        m.st=satin;m.cyl({x-2,camber(x)-2,z},{x+1,camber(x)-2,z},6.6f,6.6f,6,false);
      }
    }

    // The pair of volutes and their common feed line travel as one unit.
    const mat4 pump=basis*mTrans({0,160.f*(1-attach),0});
    m.X=pump;
    fairing(black,0,108,13,12,48,18);
    for(float side:{-1.f,1.f}){
      m.X=pump;
      // Silver channels carry the coolant around both fan wells.
      auto conduit=[&](Finish finish,float y0,float radius){
        sweep(finish,20,8,[&](float u,float a){
          float x=214.f*(u-.5f),q=x*.033f;
          float edge=x/107.f;
          float z=33.f+10.7f*sinf(q)*sinf(q)-8.f*edge*edge*edge*edge*edge*edge;
          return vec3{x,camber(x)+y0+radius*cosf(a),side*z-radius*sinf(a)};
        });
      };
      conduit(titanium,17,5.3f);
      conduit(flow,21.2f,2.25f);
      for(int j:{-1,1}){
        float x=102.f*j;
        m.st=satin;m.cyl({x-3,camber(x)+17,side*27},{x+3,camber(x)+17,side*27},6.6f,6.6f,10);
      }
      // The driver grips the raised inner pair. The outer pair of end
      // plates is fixed to the spine, visibly indexing the cartridge.
      for(int j=0;j<2;j++){
        m.X=j?basis:pump;
        float x=side*(102+20*j),top=camber(x)+(j?20:32);
        fairing(j?graphite:titanium,x,9,j?10:18,j?10:14,35-j*7,6);
        m.st=black;m.cyl({x,top-4,0},{x,top+1,0},6,5,10);
        m.st=j?flow:satin;m.cyl({x,top,0},{x,top+1.6f,0},3.5f,3.2f,6);
      }
    }

    // Concentric turned lips. Each profile is traced from the outer wall,
    // over the crown and into the recessed impeller well.
    struct Section { float r,y,nr,ny; };
    for(float side:{-1.f,1.f}){
      m.X=pump*mTrans({side*45,0,0});
      auto turn=[&](Finish paint,std::initializer_list<Section> profile){
        constexpr int edges=32;
        m.st=paint;
        const auto start=uint32_t(m.out->v.size());
        int row=0;
        for(auto ring:profile){
          for(int j=0;j<=edges;j++){
            float a=(j%edges)*(TAU/edges),c=cosf(a),s=sinf(a);
            m.vert({ring.r*c,ring.y,ring.r*s},{ring.nr*c,ring.ny,ring.nr*s},
                   {float(j)/edges,float(row)});
          }
          ++row;
        }
        m.grid(start,row-1,edges);
      };
      turn(graphite,{{41,10,1,0},{41,26,1,0},{40,31,.94f,.35f},{38,34,.5f,.87f},{36,34,0,1}});
      turn(titanium,{{40,31,.92f,.38f},{39,35,.76f,.65f},{37,37,.19f,.98f},{35,37,0,1}});
      turn(satin,{{36,36,1,0},{36,38,.85f,.54f},{35,39,0,1},{32,39,0,1},{31,38,-.88f,.47f}});
      turn(black,{{31,38,-1,0},{31,34,-1,0},{29,31,-.8f,.6f},{28,25,-1,0}});
      turn(flow,{{30,33,-.77f,.64f},{29,31.5f,-.87f,.49f}});
      m.st=carbon;m.cyl({0,21,0},{0,26,0},29,29,24);

      // Nine pitched, swept vanes. Counter-rotation cancels reaction torque.
      // Keep time continuous during the diagnostic burst and after release.
      float phase=side*((t-2)*spin*7.7f+1.12f*load);
      for(int j=0;j<9;j++){
        float start=phase+j*(TAU/9);
        m.st=j%3==0?titanium:alloy;
        const auto first=uint32_t(m.out->v.size());
        for(int row=0;row<=4;row++){
          float v=row*.25f,r=7.6f+20.f*v;
          for(int edge=0;edge<=2;edge++){
            float e=.5f*edge,a=start+side*(.57f*v*v-.10f*v)-e*(.47f-.13f*v);
            float c=cosf(a),s=sinf(a),pitch=side*(.35f+.16f*v);
            m.vert({r*c,31+side*(e-.5f)*4.8f+1.55f*v,r*s},
                   {-.12f*c-s*pitch,1,-.12f*s+c*pitch},{v,e});
          }
        }
        m.grid(first,4,2);
      }
      m.st=graphite;m.cyl({0,26,0},{0,36,0},11,9,18);
      m.st=satin;m.cyl({0,36,0},{0,38,0},9,7.8f,18);
      m.st=black;m.cyl({0,38,0},{0,39,0},6,5.5f,14);
      m.st=flow;m.cyl({0,39,0},{0,39.6f,0},3.6f,3.3f,12);
    }
  }
