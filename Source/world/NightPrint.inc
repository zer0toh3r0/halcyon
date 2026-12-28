  // Append a single set of cells after every existing material. The atlas
  // coordinates of vehicles, actors and story props remain unchanged. Set
  // widths allow four shop sheets and six bills per row on a 2048 page.
  inline static vec4 nightShop[2*DS_COUNT],nightBill[venueCount],rookBadge;
  static void nightPrint(){
    constexpr unsigned ink=0x09131f, paper=0xffedd4;
    for(int i=0;i<DS_COUNT*2;i++){
      nightShop[i]=gAtlas.add(496,140,[&](Paint &p){
        int d=i/2;
        unsigned key=i%2?hFill[d]:hKey[d],back=d==1?0x381127:d==12?0x44291d:0x152636;
        p.all(back);
        // A receding ceiling and tiled floor lead to the back counter.
        for(int j=0;j<15;j++){
          p.fill(key,0,8*j,496,8,.014f*j);
          float x=j*36.f;
          p.line(back,x,140,248+(x-248)*.58f,109,3);
          p.line(ink,x,0,248+(x-248)*.58f,38,2);
        }
        p.fill(ink,0,29,496,87);
        for(int j=0;j<4;j++)p.fill(paper,18+122*j,121,94,3);
        if(d==0||d==8||d==9){
          // Financial ticker, canal levels and customs manifests.
          for(int k=0;k<2;k++){
            float x=8+240*k;
            p.text(d==0?(k?"HLC     + 1.87%":"VNT     - 0.21%"):d==8?(k?"HIGH TIDE":"GATE  04"):(k?"02  /  EAST":"01  /  WEST"),
                   F_VCR,14,x+12,101,key,212,-1);
            for(int j=0;j<36;j++){
              float y=65+12*sinf(j*.24f+i)+7*cosf(j*(k?.79f:.42f));
              p.fill(key,x+6*j+10,46,3,y-40,.25f);
              p.fill((j+i)%7<2?0xff6859:0x60efcb,x+6*j+10,y,4,6);
            }
          }
        }else if(d==1||d==2||d==12||d==13){
          // Brass-lit back bar, tea counters, bookshop and co-op shelving.
          for(int j=0;j<3;j++){
            float y=40+j*24.f;
            p.fill(key,0,y,496,2,.56f);
            for(int k=0;k<42;k++){
              int q=(k*2143+j*7919+i*127)%53;
              if(q%13==0)continue;
              float x=k*11.7f,w=5+q%5,h=9+q%8;
              unsigned c=q%5==1?0xceb693:q%3==0?0xcf7750:q%3==1?0x588798:key;
              if(d==1||d==2){
                p.fill(c,x+w*.35f,y+h-1,w*.31f,6,.53f);
                p.fill(paper,x+w*.26f,y+h+4,w*.48f,1,.63f);
                p.poly(c,{{x,y+h-3},{x+w*.35f,y+h},{x+w*.65f,y+h},{x+w,y+h-3}},.53f);
                h-=5;
              }
              p.fill(c,x,y+2,w,h,.49f);
              p.fill(ink,x+w*.63f,y+2,w*.37f,h,.25f);
              p.fill(q%2?paper:ink,x+1,y+3,w-2,h*.46f,.49f);
              p.fill(paper,x+1,y+4,1,h-2,.37f);
              p.fill(paper,x+1,y+h,w-2,1,.31f);
            }
          }
        }else if(d==5||d==6||d==11){
          for(int j=0;j<6;j++){
            float x=41.f+82*j;
            for(int t=0;t<6;t++)p.disc(key,x,73,36-t*4,32-t*3,.062f);
            if(d==6){
              for(int k=0;k<9;k++){
                float a=k*2.39f+i,u=x+19*cosf(a),v=62+k*5.f;
                p.line(key,x,48,u,v,1.5f);
                p.disc(k==8?paper:0x8db664,u,v,7,4);
              }
              p.fill(back,x-13,41,26,12);
            }else{
              for(int k=0;k<5;k++)p.ring(k==2?paper:key,x,73,8+k*5,1.5f);
              p.line(key,x-35,73,x+35,73,1);
              p.disc(ink,x,73,6);p.disc(paper,x-3,76,2);
            }
          }
        }else{
          for(int j=0;j<18;j++)for(int k=0;k<3;k++){
            float x=5+27*j,y=39+24*k;
            p.fill((j+k)%3?back:key,x,y,25,22,.58f);
            p.fill(paper,x+3,y+14,11,3,.65f);
            p.disc(ink,x+20,y+6,2);
          }
        }
        // Reflected strip lights, side baffles and a fine dark falloff.
        p.fill(back,0,26,496,15);p.fill(key,0,39,496,2,.66f);
        for(float t:{0.f,1.f}){
          float x=t*496,z=1-2*t;
          for(int j=0;j<8;j++)p.fill(ink,t?448+j*6.f:0,0,48-j*6.f,140,.13f);
          p.line(key,x+17*z,13,x+17*z,124,3);
          p.poly(paper,{{x+42*z,0},{x+81*z,0},{x+165*z,140},{x+126*z,140}},.075f);
        }
      });
    }
    for(int i=0;i<venueCount;i++)nightBill[i]=gAtlas.add(320,448,[&](Paint &p){
      const auto &game=clubList[i];
      unsigned c=game.accent;
      p.all(ink);p.frame(c,10,2);
      p.text(game.house,F_COND,30,22,409,paper,274,-1);
      p.fill(c,22,383,276,4);
      for(int j=0;j<7;j++)p.disc(c,160,252,116-12*j,-1,.056f);
      auto ray=[&](float a,float r){return vec2{160+cosf(a)*r,252+sinf(a)*r};};
      if(i==0||i==11||i==5){
        // Phase traces and a sunrise seen through the lock gates.
        p.disc(i==5?paper:c,160,277,76);
        for(int j=0;j<13;j++){
          float y=170+9*j;
          p.fill(ink,30,y,260,5);
          for(int k=0;k<26;k++){
            auto h=[&](int n){return y+(i==5?3.f:9.f)*sinf(n*.39f+j*.52f);};
            p.line(j%4?c:paper,30+10*k,h(k),40+10*k,h(k+1),3);
          }
        }
      }else if(i==4||i==8||i==3){
        for(int j=0;j<7;j++){
          float y=150+j*28.f;
          for(float s:{-1.f,1.f})p.line(j%3?c:paper,160,y+30,160+s*(105-7*j),y,9);
        }
        p.fill(ink,119,212,82,82);p.frame(c,14,1);
        venueGlyph(p,i,c);
      }else{
        for(int j=0;j<32;j++){
          float a=j*TAU/32;
          vec2 b=ray(a,28),u=ray(a+.47f,106+12*sinf(i*a)),v=ray(a+.59f,110);
          p.poly(j%5==0?paper:c,{b,u,v});
        }
        p.ring(paper,160,252,29,4);
        p.disc(c,160,252,11);
      }
      p.text(game.name,F_IMPACT,53,160,100,paper,278);
      p.text(game.station,F_VCR,20,160,48,c,274);
      for(int k=0;k<448;k+=4)p.fill(ink,0,k,320,1,.18f);
    });
    // Narrow final row of the same sheet. A reservoir stencil, repeated
    // around the tank on two opposing arcs rather than a floating billboard.
    rookBadge=gAtlas.add(496,76,[&](Paint &p){
      p.all(0x0c2836);
      p.text("THE ROOK",F_IMPACT,73,11,39,0xffddb5,238,-1);
      p.text("WATER    /    04",F_VCR,21,266,52,0x71edff,155,-1);
      for(int k=0;k<15;k++)p.fill(k<9?0x71edff:0x436075,267+10*k,11,7,21);
      p.poly(0x71edff,{{456,66},{436,32},{476,32}});
      p.disc(0x71edff,456,32,20);
      p.ring(ink,456,32,12,3);
      for(int k=0;k<140;k++)p.fill(ink,(k*937)%496,(k*37)%76,3+k%14,1,.34f);
    });
  }
  static void venueGlyph(Paint &p,int i,unsigned c){
    if(i==4){
      p.fill(c,130,245,60,15);p.fill(c,153,222,15,60);
    }else if(i==8){
      for(int j=-1;j<=1;j++)p.line(c,149+j*17,230,171+j*17,275,8);
    }else{
      p.poly(c,{{132,251},{160,274},{188,251},{182,251},{182,231},{138,231},{138,251}});
    }
  }
  // Mounted handbills and a curved, cantilevered fan of downlights make
  // the entrance visible along a run of ordinary shops. Both variants of
  // Pulse and Night Owl advertise the activity at that exact address.
  void playbill(MB m,float half,int id,unsigned c){
    auto shell=S(0x171f2b,M_METAL,.24f,0,.81f),rim=S(0x989d9e,M_STEEL,.24f,0,.83f),
         lamp=S(c,M_GLOW,.31f,.60f),ivory=S(0xffe6be,M_GLOW,.38f,.44f);
    const int kind=venues[id].type;
    float r=std::min(.715f,(half-1.86f)*.39f);
    if(r>.32f)for(float s:{-1.f,1.f}){
      float x=s*(1.55f+half)*.5f;
      float y=1.54f,h=r*1.4f;
      m.st=shell;m.roundBox({x,y,.919f},{r+.089f,h+.105f,.126f},.057f);
      m.st=rim;m.box({x,y,1.05f},{r+.032f,h+.035f,.023f},16);
      decal(m,{x-r,y-h,1.079f},{2*r,0,0},{0,2*h,0},nightBill[id],.36f);
      m.st=lamp;m.box({x,y+h+.073f,1.05f},{r*.82f,.014f,.019f});
    }
    float reach=kind==1?1.13f:kind==2?.62f:.85f;
    auto pt=[&](int i,float y,float inset){
      float a=PI*i/24,u=-cosf(a),v=sinf(a);
      if(kind==7||kind==4||kind==8||kind==6){
        u=i/12.f-1;
        v=1-std::max(0.f,fabsf(u)-.76f)*3.9f;
        if(kind==7)v*=1-.36f*fabsf(u);
      }else if(kind==3||kind==9)v*=.79f+.21f*cosf(4*a);
      return vec3{(half-.14f)*u,y,2.24f+(reach-inset)*v};
    };
    for(int j=0;j<24;j++){
      auto a=pt(j,4.27f,0),b=pt(j+1,4.27f,0);
      vec3 rise{0,.32f,0};
      m.st=shell;m.quad(a,b,b+rise,a+rise);
      m.quad({a.x,a.y,2.16f},{b.x,b.y,2.16f},b,a);
      m.quad(a+rise,b+rise,{b.x,4.59f,2.16f},{a.x,4.59f,2.16f});
      m.st=lamp;m.cyl(a,b,.037f,.037f,6,false);
      m.st=kind==2?rim:lamp;m.cyl(a+rise,b+rise,.041f,.041f,6,false);
      if(kind==7||kind==4||kind==8||kind==6){
        m.st=j%4?lamp:ivory;
        vec3 off{0,.154f,.038f},slope{0,.089f,0};
        wBeam(m,a+off-slope+(b-a)*.22f,b+off+slope-(b-a)*.22f,.038f,.04f);
      }else if(j>0&&j<23){
        m.st=j%3?ivory:lamp;m.ball((a+b)*.5f+vec3{0,.164f,.027f},{.063f,.063f,.062f},7,4);
      }
    }
  }
