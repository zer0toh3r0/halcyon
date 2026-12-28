  // Numbered patches follow the same fabric surface as the jacket. The two
  // seams meet on the shoulder blade, with the number clear of the collar.
  void clubwear(){
    const int driver=l.style-128;
    const bool marshal=driver>=15, champion=driver==3||driver==4;
    const Finish thread=fabric(lerpM(chalk,accent,.19f),1);
    const Finish binding=fabric(lerpM(ink,base,.12f),4);
    const Finish dyed=fabric(lerpM(ink,accent,.38f),2);
    // Fitted kidney panels, contrasting shoulder yoke, welt and piping.
    for(float side:{-1.f,1.f}){
      stripe(.5f+side*.145f,.5f+side*.156f,.06f,.395f,.093f,.046f,.008f,binding);
      stripe(.5f+side*.106f,.5f+side*.134f,.067f,.399f,.009f,.009f,.012f,dyed);
      stripe(.5f+side*.081f,.5f+side*.071f,.357f,.436f,.16f,.144f,.011f,binding,-side*.065f);
      stripe(.5f+side*.081f,.5f+side*.081f,.354f,.361f,.16f,.16f,.016f,champion?metal:thread,-side*.065f);
      if(!suit&&!marshal){
        stripe(side*.128f,side*.138f,.061f,.186f,.043f,.074f,.013f,binding,side*.034f);
        stripe(side*.138f,side*.138f,.181f,.189f,.077f,.077f,.017f,metal,side*.034f);
        if(closeUp)pin(side*.107f,.172f,.005f,steel,.021f);
      }
    }
    if(!distant){
      // Embroider a slanted two-digit bib over the back panel.
      constexpr int digits[]={63,6,91,79,102,109,125,7,127,111};
      float lean=driver==4?0:.013f;
      for(int digit=0;digit<2;digit++){
        unsigned mask=digits[digit?(driver+1)%10:(driver+1)/10];
        float mid=.5f+(digit?-.041f:.041f);
        for(int k=0;k<7;k++)if(mask&(1<<k)){
          bool bar=k==0||k==3||k==6;
          float y=k==0?.312f:k==3?.176f:k==6?.244f:(k==1||k==5)?.278f:.21f;
          float h=bar?.007f:.029f,w=bar?.051f:.013f;
          float x=mid+(bar?0:k<3?-.026f:.026f)-(y-.244f)*lean*7;
          stripe(x+h*lean*7,x-h*lean*7,y-h,y+h,w,w,.014f,thread);
        }
      }
      for(int k=0;k<4;k++)
        stripe(.549f-k*.032f,.543f-k*.032f,.119f,.139f,.024f,.024f,.01f,k==3?led:dyed);
    }
    // Sponsor tabs are stitched through the chest yoke. Leave room for
    // lapels and the tool harness on coats worn by the technicians.
    if(!suit&&!work){
      float z=driver%3==1?1.f:-1.f;
      stripe(z*.094f,z*.094f,.319f,.39f,.104f,.105f,.014f,binding,-z*.007f);
      stripe(z*.094f,z*.094f,.321f,.329f,.099f,.099f,.017f,dyed,-z*.007f);
      for(int k=0;k<4;k++){
        float x=z*.094f-.03f+.018f*k;
        stripe(x,x+.009f,.343f,.375f,.011f,.011f,.018f,k==3?led:thread);
      }
      if(closeUp){
        for(int k=0;k<5;k++)stripe(z*.093f-.036f+.018f*k,z*.093f-.036f+.018f*k,.384f,.386f,.012f,.012f,.018f,edge);
        // Double-layer waist adjuster with a short alloy slider.
        for(float o:{-1.f,1.f}){
          stripe(o*.144f,o*.144f,.008f,.041f,.162f,.162f,.015f,binding);
          stripe(o*.12f,o*.12f,.006f,.043f,.038f,.038f,.017f,metal);
          stripe(o*.12f,o*.12f,.012f,.037f,.026f,.026f,.019f,black);
        }
      }
    }
  }
