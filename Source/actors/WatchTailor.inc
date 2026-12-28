// Inside Atelier::Tailor. Every fitted panel samples the same folded torso
// as its lining. Shoulder signs use the sleeve frame and move with the arm.
  bool watchPost() const { return watchLook(l); }
  int grade() const {
    switch(l.lcRole){
      case C_WREN:return 2;
      case C_MARLOW:return 7;
      case C_OSEI:return 5;
      case C_NAND:return 0;
      case C_TRASK:return 3;
      case C_RENN:return 8;
      case C_SOREL:return 9;
      default:return int(l.style)-166;
    }
  }
  Finish insignia() const {
    return l.lcRole==C_RENN||l.lcRole==C_TRASK?S(0xe4e8eb,M_METAL,.18f,0,.81f):
           l.lcRole==C_WREN?S(0xb99562,M_METAL,.459f,0,.62f):
           grade()>=7?S(0xffc970,M_METAL,.26f,0,.78f):S(0xacc9dc,M_METAL,.28f,0,.72f);
  }
  void seal(float size0,bool faded=false) {
    // Layered enamel shield. Convex flutes, rolling rim and a two-chevron
    // device based on the Vice and Nightlife door seal.
    const Finish gold=insignia(),navy=faded?fabric(rgb(0x36485b)):S(0x0b243a,M_PLAIN,.29f);
    const Finish lip=faded?fabric(rgb(0xb1a78b)):gold;
    for(int layer=0;layer<3;layer++){
      const float s=size0*(1.f-.11f*layer);
      auto point=[&](float h,float u){
        float z=u*2-1;
        float y=lerpM(-.036f+.019f*fabsf(z),.035f-.006f*fabsf(z),h);
        return vec3{.0019f*layer+.006f*(1.f-z*z)+.002f*sinf(h*PI),y,z*(.017f+.009f*h+.001f*sinf(h*PI))}*s;
      };
      lcPanel(m,expert?5:3,expert?10:5,point,layer==0?black:layer==1?lip:navy,1,{.05f,.07f});
    }
    if(!closeUp)return;
    for(float side:{-1.f,1.f})for(float h:{-.008f,.004f}){
      lcCord(m,5,[&](float u){return vec3{.0098f-.004f*u*u,h-.0085f+.009f*u,side*.014f*u}*size0;},
          .0023f*size0,faded?lip:h>0?gold:led,6);
    }
    band({.009f*size0,.014f*size0,0},{.011f*size0,.014f*size0,0},.0054f*size0,.0048f*size0,lip);
    if(faded&&expert)for(int j0=-6;j0<7;j0++){
      float z=j0*.003f;
      band(vec3{.008f-12*z*z,.020f,z}*size0,vec3{.008f-12*z*z,.022f,z+.001f}*size0,.0007f,.0006f,j0%4?lip:navy,4,false);
    }
  }
  void watchTorso() {
    const int role=l.lcRole,r=grade();
    const bool worn=role==C_WREN,ced=role==C_TRASK||role==C_RENN;
    const bool street=r>0&&r<=6&&r!=4;
    const Finish metal0=insignia(),navy=S(0x192139,M_PLAIN,.46f);
    const Finish plating=S(worn?0x46525b:ced?0x34363e:r==3?0x242930:0x233555,M_METAL,worn?.52f:.34f,0,.45f);
    if(vest||r==3||r==6||role==C_MARLOW||role==C_RENN){
      // Rib shells taper to the sternum. Their thick outer edge dissolves
      // towards the shoulder so the arms can fold over the vest.
      for(float o:{-1.f,1.f}){
        auto half=[&](float h,float u) {
          float h0=lerpM(vest?.182f:.136f,.41f,h);
          float x=o*(.013f+u*(.138f-.029f*h)-.008f*sinf(PI*h));
          float offset=(vest?.050f:.021f)+.008f*sinf(h*PI)-u*u*(vest?.015f:.007f);
          return at(x,h0+u*(.045f-.057f*h)-.017f*(1-u)*h,offset);
        };
        // Keep the body camera and shield proud of the rigid breast.
        const int rows0=vest?2:r==3?3:1;
        for(int k=0;k<rows0;k++){
          auto pane=[&](float h,float u){return half((k+.031f+h*.936f)/rows0,u);};
          lcPanel(m,closeUp?6:3,closeUp?11:5,pane,plating,o,{.16f,.12f},&black);
          if(closeUp) {
            lcCord(m,11,[&](float u){return pane(.04f,u)+sf*.001f;},.0031f,black,5);
            // The top edge returns smoothly onto the backing. Enamel
            // fasteners share the actual curved plate and the same pose.
            lcCord(m,10,[&](float u){return pane(.98f,u)+sf*.0011f;},.0022f,worn?edge:navy,5);
            if(expert){
              for(float u:{.104f,.878f}) {
                auto p0=pane(.204f,u);
                vec3 n=norm(cross(pane(.25f,u)-p0,pane(.204f,u+.04f)-p0))*o;
                band(p0,p0+n*.003f,.0041f,.0033f,metal0,7);
                band(p0+n*.003f,p0+n*.0035f,.0018f,.0018f,black,6);
              }
            }
            if(k==0||r==3)lcCord(m,11,[&](float u){return pane(.12f,.09f+u*.82f)+sf*.001f;},
                        ced?.0021f:.0018f,ced?metal0:r==3?fibre:edge,4);
          }
        }
        if(!distant) {
          lcCord(m,9,[&](float h){return half(h,.988f)+sf*.002f;},.004f,black,6);
          if(worn || (role==C_TRASK&&kit.assignment>=5)) {
            for(int i=0;i<11;i++){
              float u=.49f+.032f*i;
              vec3 a0=half(.11f+.085f*i,u)+sf*.0012f;
              band(a0,a0+sr*(o*(i%3+1)*.003f)+nu*.004f,.00095f,.00031f,i%3?edge:black,4,false);
            }
          }
        }
      }
    }
    if(distant)return;
    if(street||r==8){
      auto back=[&](float y,float u){
        float z=u*2-1;
        float width=lerpM(.12f,.16f,smooth(0.f,.67f,y))-.058f*smooth(.76f,1.f,y);
        return at(.5f+width*z,.125f+.327f*y+(.042f-.055f*y)*fabsf(z),.010f+.012f*(1-z*z));
      };
      lcPanel(m,closeUp?12:5,closeUp?16:6,back,plating,1,{.32f,.31f},&black);
      for(int k=0;k<3;k++){
        auto rib=[&](float u){return back(.113f+k*.14f+.064f*fabsf(2*u-1),.072f+.856f*u)-sf*.003f;};
        lcCord(m,closeUp?14:7,rib,.005f,black,5);
      }
      stripe(.5f,.5f,.31f,.387f,.239f,.221f,.032f,navy);
      stripe(.5f,.5f,.301f,.307f,.23f,.23f,.036f,fibre);
      // Vector lettering on the fitted carrier, with radiused corners
      // and the same kerning on both the street and portrait rigs.
      Finish paint=S(0xdce9ec,M_PLAIN,.39f,.033f);
      auto type=[&](int letter,std::initializer_list<vec2> path){
        vec2 a0=*path.begin();
        for(auto b0=path.begin()+1;b0!=path.end();++b0){
          auto point=[&](float u){
            float x=(letter-1.5f)*.054f+(a0.x+(b0->x-a0.x)*u)*.018f;
            float y=.349f+(a0.y+(b0->y-a0.y)*u)*.024f;
            return at(.5f-x,y,.037f);
          };
          lcCord(m,closeUp?3:1,point,.0041f,paint,closeUp?6:4);
          a0=*b0;
        }
      };
      type(0,{{-1,1},{-1,-1}});type(0,{{-1,0},{1,0}});type(0,{{1,-1},{1,1}});
      type(1,{{1,1},{-.66f,1},{-1,.71f},{-1,-.71f},{-.66f,-1},{1,-1}});
      type(2,{{-1,-1},{-1,1},{.69f,1},{1,.76f},{1,.19f},{.69f,0},{-1,0}});
      type(3,{{-1,-1},{-1,1},{.49f,1},{1,.62f},{1,-.62f},{.49f,-1},{-1,-1}});
      if(closeUp){
        for(float o:{-1.f,1.f}){
          // Sewn bound edges fold into the paired side release buckles.
          auto tapeAt=[&](float h){return back(.125f+.798f*h,.5f+o*.459f)-sf*.002f;};
          lcCord(m,14,tapeAt,.0032f,fabric(tape,4),5);
          for(int k=0;k<2;k++){
            float x=.5f+o*.094f,y=.183f+.041f*k;
            stripe(x,x,y,y+.029f,.08f,.075f,.024f,fabric(shell));
            stripe(x,x,y+.006f,y+.023f,.047f,.047f,.027f,edge);
            stripe(x,x,y+.009f,y+.019f,.035f,.035f,.03f,black);
          }
          pin(.5f+.109f*o,.289f,.0047f,metal0,.027f);
        }
        // Perforated panel under the radio cable, clear of the service belt.
        stripe(.5f,.5f,.178f,.264f,.079f,.084f,.028f,enamel);
        for(int i=0;i<5;i++){
          float h=.189f+i*.014f;
          stripe(.5f,.5f,h,h+.006f,.058f,.058f,.032f,i?black:led);
        }
        if(!l.lcSeated){
          vec3 n,p=at(.327f,.159f,.029f,&n),y=perpendicular(nu,n);
          m.X=frame(n,y,cross(n,y),p);
          rect({0,0,0},{.023f,.069f,.038f},black,.011f);
          rect({.021f,.005f,0},{.005f,.053f,.032f},enamel,.003f);
          for(int i=0;i<6;i++)rect({.027f,.037f-i*.009f,0},{.0016f,.002f,.025f},i?edge:led,0);
          band({0,.067f,.018f},{0,.09f,.018f},.011f,.008f,steel);
          band({0,.09f,.018f},{-.003f,.184f,.021f},.007f,.004f,black);
          band({0,.068f,-.015f},{0,.086f,-.015f},.011f,.010f,edge);
          m.X=mat4();
          lcCord(m,18,[&](float u){return at(.341f+.045f*sinf(u*PI),.226f+.191f*u,.028f+.014f*sinf(u*PI));},.0037f,black,6);
        }
      }
    }
    if(r>0){
      vec3 n,p=at(vest?.060f:.080f,.355f,vest?.063f:r==3||r==6||role==C_RENN||role==C_MARLOW?.036f:.028f,&n);
      const vec3 y=perpendicular(nu,n);
      m.X=frame(n,y,cross(n,y),p);
      seal(r==9?1.13f:1.f,worn);
      if(closeUp&&r!=4){
        rect({0,-.045f,0},{.003f,.006f,.029f},navy,.002f);
        for(int i=0;i<r;i++)rect({.0034f,-.044f,.005f*(i-(r-1)*.5f)},{.00085f,.0025f,.0015f},metal0,0);
      }
      m.X=mat4();
    }
    if(worn){
      // A fat near-black notebook, curled cover, elastic, gilt spine,
      // irregular paper edges and a pen clipped into the belt on her left.
      vec3 n,p=at(-.18f,.13f,.051f,&n),y=perpendicular(up-sr*.18f,n);
      m.X=frame(n,y,cross(n,y),p);
      rect({},{.014f,.072f,.051f},S(0xdac994,M_PLAIN),.004f);
      for(float side:{-1.f,1.f})rect({side*.015f,0,0},{.0029f,.074f,.052f},S(0x4c3227,M_PLAIN,.6f),.002f);
      band({0,-.074f,-.049f},{0,.074f,-.049f},.018f,.018f,S(0x321f19,M_PLAIN));
      rect({.019f,0,.033f},{.0018f,.075f,.005f},black,.001f);
      if(closeUp){
        for(int i=-3;i<=3;i++)
          rect({.003f*i,.072f,0},{.00037f,.0004f,.047f},S(0x987558,M_CLOTH),0);
        for(int i=0;i<3;i++)rect({.018f,.043f-.008f*i,-.005f},{.0009f,.0011f,.016f-.002f*i},metal0,0);
        band({.017f,-.026f,-.044f},{.017f,.080f,-.044f},.0047f,.0047f,edge);
        band({.017f,.075f,-.044f},{.017f,.08f,-.044f},.005f,.005f,metal0);
      }
      m.X=mat4();
    }
    if(closeUp&&r>=7){
      // Embroidered coat back. The two sides of the vent and raised
      // storm yoke catch light when Dex turns in third person.
      for(float o:{-1.f,1.f}){
        auto yoke=[&](float u){return at(.5f+o*(.006f+.174f*u),.359f+.058f*u-.009f*sinf(u*PI),.008f);};
        lcCord(m,11,yoke,.0032f,edge,5);
        lcCord(m,11,[&](float u){return yoke(u)+nu*.008f;},.00173f,metal0,5);
        if(r!=8)stripe(.5f+o*.117f,.5f+o*.139f,.045f,.397f,.008f,.009f,.006f,fabric(shell,4));
        for(int i=0;i<3;i++){
          float u=.052f+.051f*i;
          band(yoke(u),yoke(u)+nu*.021f,.0021f,.0022f,metal0,5);
        }
      }
    }
    if(r>=7 || r==4){
      // Woven lapel edge. Senior grades get a double chain and medal ribbons.
      for(float side:{-1.f,1.f}){
        stripe(.024f*side,.125f*side,.138f,.453f,.007f,.004f,.028f,metal0);
        if(r>=7)for(int k=0;k<4;k++)
          pin(side*.054f,.09f+k*.042f,.007f,metal0,.027f);
      }
      if(r>=7){
        int loops=r==9?3:r==8?2:1;
        for(int k=0;k<loops;k++)lcCord(m,closeUp?21:10,[&](float u){
          return at(-.137f+u*.095f,.433f-.057f*u-(.102f+.014f*k)*sinf(PI*u),role==C_RENN||role==C_MARLOW?.042f:r==9?.057f:.036f);
        },.0028f,k==0?metal0:steel,6);
        for(int i=0;i<6;i++) {
          float x=-.085f+i%3*.022f,h=.351f-(i/3)*.016f;
          stripe(x,x,h,h+.012f,.02f,.02f,r==9?.062f:.045f,S(i%3==0?0xc1463d:i%3==1?0xe9c579:0x417cb0,M_CLOTH));
        }
      }
    }
    if(r==5){
      // Three silver chevrons over the lower plate and a service tab.
      for(float o:{-1.f,1.f})for(int k=0;k<3;k++){
        auto trim=[&](float h,float u){
          float z=.021f+.075f*u;
          return at(o*z,.214f+.014f*k+.029f*u+.006f*h,.062f-.008f*u);
        };
        lcPanel(m,2,8,trim,k==2?metal0:edge,o,{.080f,.006f},&black);
      }
      for(float o:{-1.f,1.f})for(int j=0;j<3;j++)
        stripe(.5f+o*.045f,.5f+o*.045f,.193f+j*.018f,.201f+j*.018f,.089f,.089f,.033f,metal0,.023f*o);
    }
    if(r==9){
      // The Chief's watered silk baldric wraps over the left shoulder,
      // returns down the back and tucks under a brass plate on the right.
      auto sash=[&](float h,float u,bool rear0){
        float centre=lerpM(.169f,-.159f,h),x=centre+(u-.5f)*.062f;
        float height=.047f+.415f*h+(u-.5f)*.036f;
        float lift=rear0?.014f:.037f+.008f*sinf(PI*h);
        return at(rear0?.50f-x:x,height,lift+.002f*sinf(PI*u));
      };
      for(bool rear0:{false,true}){
        auto panel=[&](float h,float u){return sash(h,u,rear0);};
        lcPanel(m,closeUp?28:12,closeUp?9:4,panel,fabric(rgb(0x224972),5),rear0?-1:1,{.46f,.077f},&navy);
        for(float line0:{.061f,.901f,.955f}){
          lcCord(m,closeUp?25:12,[&](float h){return panel(h,line0);},line0>.95f?.0013f:.0025f,metal0,5);
        }
      }
      auto turn=[&](float t,float u){
        float x=lerpM(-.159f,-.341f,t)+(u-.5f)*.062f*cosf(t*PI);
        return at(x,.462f+(u-.5f)*.036f+.012f*sinf(t*PI),lerpM(.037f,.014f,t)+.002f*sinf(PI*u));
      };
      lcPanel(m,closeUp?12:6,5,turn,fabric(rgb(0x224972),5),1,{.22f,.077f},&navy);
      for(float o:{.061f,.901f})lcCord(m,closeUp?13:7,[&](float t){return turn(t,o);},.0025f,metal0,5);
      vec3 n,p=at(.154f,.068f,.047f,&n),y=perpendicular(nu,n);
      m.X=frame(n,y,cross(n,y),p);seal(.97f);m.X=mat4();
    }
    if(r==0||r==4){
      float x=r==0?-.086f:-.071f;
      stripe(x,x,.245f,.337f,.069f,.069f,.029f,S(0xacc1c6,M_PLAIN));
      stripe(x,x,.31f,.337f,.069f,.069f,.032f,S(0x23496e,M_PLAIN));
      stripe(x+.017f,x+.017f,.265f,.301f,.024f,.024f,.032f,navy);
      for(int i=0;i<4;i++)stripe(x-.013f,x-.013f,.298f-.009f*i,.301f-.009f*i,.022f,.022f,.033f,black);
      pin(x,.34f,.008f,steel,.033f);
    }
    if(role==C_TRASK||role==C_RENN) {
      // Split, white-glass diamond for CED.
      vec3 n,p=at(.076f,.421f,.042f,&n),y=perpendicular(nu,n);
      m.X=frame(n,y,cross(n,y),p);
      for(float side:{-1.f,1.f}){
        band({0,.014f,0},{0,0,.011f*side},.0028f,.0028f,metal0);
        band({0,-.014f,0},{0,0,.011f*side},.0028f,.0028f,metal0);
      }
      m.X=mat4();
    }
  }

  void watchSleeve(int q,vec3 shoulder,vec3 elbow,vec3 wrist,vec3 outer,vec3 outside,
                   vec3 high,vec3 lower,float width,bool padArm) {
    if(distant)return;
    const int role=l.lcRole,r=grade();
    const Finish bullion=insignia();
    if(r>0) {
      // Braided shoulder boards and rank pins, graded by authority.
      // Shoulder boards are stitched to the yoke. The upper arm can swing
      // underneath without lifting a board off its seam.
      const vec3 away=sr*(q?1.f:-1.f),normal=kit.loose?high:norm(nu+away*.148f);
      vec3 y=perpendicular(sf,normal),z=cross(normal,y);
      const vec3 p=shoulder+normal*(.048f*width+(padArm?.004f:0.f))-away*.040f;
      m.X=frame(normal,y,z,p);
      rect({-.014f,0,0},{.013f,.027f,.051f},fabric(base,5),.008f);
      rect({},{.006f,.029f,.055f},S(0x121e36,M_CLOTH),.005f);
      rect({.006f,0,0},{.0024f,.025f,.051f},S(0x243757,M_CLOTH),.002f);
      if(r>=7)for(float sign:{-1.f,1.f})
        rect({.009f,.023f*sign,0},{.0018f,.002f,.053f},bullion,.001f);
      for(int k=0;k<(r<=3?r:r<=6?r-3:r-6);k++){
        float f0=(k-1)*.025f;
        if(r<=3)rect({.010f,0,f0},{.002f,.017f,.0047f},bullion,.0016f);
        else if(r<=6)for(float side:{-1.f,1.f})
          band({.010f,.018f*side,f0-.008f},{.010f,0,f0+.005f},.0037f,.0033f,bullion);
        else {
          band({.009f,0,f0},{.013f,0,f0},.011f,.0095f,bullion);
          band({.013f,0,f0},{.014f,0,f0},.006f,.006f,enamel);
          band({.014f,0,f0},{.015f,0,f0},.002f,.002f,led);
        }
      }
      m.X=mat4();
      if(closeUp){
        // Arc follows the sleeve rather than the shoulder joint.
        vec3 axis=lerpM(shoulder,elbow,.53f)+outer*(.054f*width+.001f);
        m.X=frame(outer,high,cross(outer,high),axis);
        m.st=fabric(base,5);m.ball({-.011f,0,0},{.0125f,.031f,.022f},12,8);
        seal(.80f,role==C_WREN);
        if(r==5)for(int k=0;k<3;k++)for(float s:{-1.f,1.f})
          band({.002f,-.039f-.010f*k,0},{.002f,-.046f-.010f*k,.022f*s},.0025f,.0025f,bullion);
        m.X=mat4();
      }
      if(r>=7)for(int k=0;k<r-6;k++){
        vec3 a0=lerpM(wrist,elbow,.253f+.057f*k);
        float radius=(.047f+.0017f*k)*width;
        band(a0,a0+lower*.008f,radius,radius+.001f,bullion,expert?21:10,false);
      }
    }
    // Open-strap dispatch terminal on the arresting officer's left arm.
    if(!q&&role==C_DEX&&r<=6&&closeUp){
      vec3 z=cross(outside,lower);
      auto at0=lerpM(wrist,elbow,.365f);
      float rad=.049f*width;
      for(float d:{-.026f,.024f}){
        vec3 p=at0+lower*d;
        band(p-lower*.006f,p+lower*.008f,rad,rad+.001f,black,expert?21:13,false);
      }
      m.X=frame(outside,lower,z,at0+outside*rad);
      rect({0,0,0},{.009f,.039f,.028f},edge,.007f);
      rect({.009f,0,0},{.003f,.036f,.026f},enamel,.002f);
      rect({.012f,.004f,0},{.001f,.028f,.021f},S(0x0b2533,M_PLAIN,.142f),.0008f);
      for(int k=0;k<5;k++)rect({.0135f,.025f-k*.01f,0},{.0006f,.0017f,k?.009f+.002f*(k%3):.016f},k?led:steel,0);
      m.X=mat4();
    }
    if(!q&&role==C_WREN){
      // Serviceable elbow. Blue split cuffs, independent pistons, copper
      // return lines and a serial plate ride on the telescoping metal core.
      const Finish blue=S(0x21639a,M_METAL,.34f,0,.61f);
      const vec3 z=cross(outside,lower);
      auto fore=[&](float h,float x,float side) { return lerpM(wrist,elbow,h)+outside*x+z*side; };
      for(int k=0;k<3;k++){
        float h=.15f+.276f*k,r0=.035f+.007f*k;
        vec3 a0=fore(h,0,0);
        band(a0-lower*.005f,a0+lower*.033f,r0+.0007f,r0+.0017f,black);
        band(a0,a0+lower*.028f,r0+.0016f,r0+.0026f,blue);
        if(closeUp)band(a0+lower*.020f,a0+lower*.024f,r0+.0028f,r0+.0029f,k==0?steel:led);
      }
      crossPin(elbow+outside*.046f,outside,.031f,true);
      if(closeUp){
        for(float o:{-1.f,1.f}){
          band(fore(.21f,.015f,.033f*o),fore(.39f,.016f,.040f*o),.0042f,.0045f,steel);
          band(fore(.38f,.016f,.040f*o),fore(.735f,.021f,.043f*o),.007f,.0077f,blue);
          lcCord(m,12,[&](float u){
            return fore(.18f+.54f*u,-.018f-.015f*u-.009f*sinf(u*PI),(.030f+.007f*u)*o);
          },.0035f,o>0?bullion:black,5);
        }
        m.X=frame(outside,lower,z,fore(.58f,.051f,0));
        rect({},{.004f,.035f,.022f},enamel);
        for(int i=0;i<5;i++)rect({.004f,.018f-i*.008f,0},{.0015f,.0015f,.013f-(i%3)*.002f},i==0?led:steel,0);
        m.X=mat4();
      }
    }
    if(!q&&role==C_NAND){
      band(lerpM(wrist,elbow,.11f),lerpM(wrist,elbow,.43f),.032f,.042f,enamel);
      m.X=frame(outside,lower,cross(outside,lower),lerpM(wrist,elbow,.28f)+outside*.037f);
      rect({},{.007f,.041f,.029f},steel);
      rect({.007f,0,0},{.003f,.037f,.025f},enamel);
      for(int i=0;i<7;i++)rect({.011f,.025f-.008f*i,-.005f},{.001f,.0023f,.011f+.003f*(i%3)},i<4?led:fibre,0);
      m.X=mat4();
    }
  }
  void watchHead() {
    if(distant||!kit.face)return;
    const int role=l.lcRole;
    const vec3 hd=j[J_HEAD],f=norm(j[J_LOOK]-hd),y=perpendicular(hd-j[J_NECK],f);
    m.X=frame(f,y,cross(f,y),hd,l.fem?.95f:1.f);
    const Finish gold=insignia(),lens=S(0x10233c,M_METAL,.105f,0,.82f);
    if(role==C_RENN||role==C_MARLOW){
      const bool cold=role==C_RENN;
      vec3 p=kit.face->eye[cold?1:0];
      auto disk=[&](float x,float a0,float rr,Finish fin){
        band(p+vec3{x,0,0},p+vec3{a0,0,0},rr,rr*.974f,fin,expert?28:14);
      };
      disk(.006f,.015f,.0175f,black);disk(.015f,.017f,.0159f,gold);
      disk(.017f,.018f,.0139f,edge);disk(.018f,.019f,.0123f,lens);
      disk(.019f,.020f,.0072f,cold?S(0xff431d,M_GLOW,.21f,.119f):S(0x42dfff,M_GLOW,.21f,.165f));
      disk(.020f,.021f,.0048f,lens);
      if(closeUp){
        // Recessed iris with a polished cap, interrupted by the aperture
        // housing and three external fasteners.
        m.st=lens;m.ball(p+vec3{.0206f,0,0},{.0028f,.0047f,.0047f},16,8);
        for(int i=0;i<3;i++){
          float a0=i*TAU/3+.12f;
          vec3 pivot=p+vec3{.0167f,.0151f*cosf(a0),.0151f*sinf(a0)};
          band(pivot,pivot+vec3{.0012f,0,0},.00143f,.00112f,edge,7);
        }
        band(p+vec3{.0229f,.0015f,.0014f},p+vec3{.0236f,.0015f,.0014f},.00084f,.00084f,led,7);
      }
      if(closeUp)for(int k=0;k<10;k++){
        float a0=k*TAU/10;
        vec3 z{0,cosf(a0),sinf(a0)};
        band(p+vec3{.0183f,0,0}+z*.0128f,p+vec3{.0183f,0,0}+z*.0156f,.00065f,.00065f,k?black:led,5);
      }
    } else if(role==C_NAND) {
      for(float o:{-1.f,1.f}){
        // Separate open optical frames retain visible eyelids and gaze.
        vec3 e=kit.face->eye[o>0?1:0]+vec3{.031f,0,o*.004f};
        auto oval=[&](float u){
          float a0=TAU*u;
          return e+vec3{-.011f*cosf(a0)*o,.019f*sinf(a0),.029f*cosf(a0)};
        };
        lcCord(m,expert?32:16,oval,.0019f,enamel,6);
        lcCord(m,10,[&](float u){return oval(.66f+.18f*u);},.0021f,led,5);
        band(e+vec3{-.012f,0,.029f*o},{-.016f,.020f,.079f*o},.0031f,.0045f,black);
        band({-.009f,.002f,.061f*o},{-.009f,.002f,.096f*o},.035f,.033f,black);
        band({-.009f,.002f,.094f*o},{-.009f,.002f,.102f*o},.029f,.026f,edge);
        band({-.009f,.002f,.102f*o},{-.009f,.002f,.104f*o},.021f,.021f,led);
        band({-.009f,.002f,.104f*o},{-.009f,.002f,.105f*o},.019f,.019f,enamel);
      }
      band({.104f,.019f,-.012f},{.104f,.019f,.012f},.002f,.002f,edge);
      lcCord(m,14,[&](float u){return vec3{-.017f,.012f+.128f*sinf(u*PI),.094f*cosf(u*PI)};},.0057f,black);
      lcCord(m,12,[&](float u){return vec3{.119f*u,-.011f-.049f*u,-.096f+.074f*u*u};},.0029f,edge);
      band({.112f,-.060f,-.032f},{.112f,-.060f,-.014f},.0064f,.0062f,black);
    } else if(role==C_OSEI || role==C_TRASK || role==C_SOREL || role==C_WREN || role==C_DEX) {
      float o=role==C_OSEI||role==C_WREN?1.f:-1.f;
      vec3 p=role==C_OSEI?vec3{.019f,.032f,o*.060f}:vec3{-.010f,-.009f,o*.067f};
      float r=role==C_SOREL?.009f:role==C_WREN?.013f:.018f;
      auto plug=[&](float a0,float b,float x,Finish fin){
        band(p+vec3{0,0,o*a0},p+vec3{0,0,o*b},r*x,r*x,fin,expert?18:9);
      };
      plug(0,.022f,1.08f,black);plug(.022f,.024f,1.f,gold);
      plug(.024f,.025f,.84f,lens);plug(.025f,.026f,.61f,led);
      plug(.026f,.027f,.48f,black);
      if(closeUp)for(int i=-1;i<=1;i++)rect(p+vec3{.003f*i,0,o*.028f},{.00086f,r*.25f,.00074f},gold,0);
      if(role==C_SOREL)for(float a0:{-1.f,1.f}){
        band({-.004f,-.019f,a0*.077f},{-.005f,-.049f,a0*.078f},.0015f,.0012f,gold);
        m.st=gold;m.ball({-.005f,-.049f,a0*.078f},{.005f,.010f,.005f},10,6);
      }
    }
    m.X=mat4();
  }
