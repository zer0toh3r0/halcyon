// Measurements are at the real wall plane of a single retail or quay bay.
// The street renderer, map and interaction all use the same seven leases.
namespace Bay {
struct Lease {float x,z,width;unsigned colour;const char *name,*sign;};
static constexpr Lease sites[]={
  {361.812f,831,8.325f,0x4dedd7,"The Pit","PARK 09"},
  {88,296,8,0x61d0ff,"Home garage","HOME"},
  {257,-21,12,0xffcb71,"Crown Motor House","CROWN"},
  {484.825f,912.35f,6.783f,0xff6742,"Cut's Yard","CUT"},
  {-569.667f,197,15.733f,0xffaf32,"Kiln Salvage","KILN"},
  {655.025f,-229,12.65f,0xff4489,"Lantern meet","PRISM LOT"},
  {371.75f,104,12.30f,0x9b93ff,"Spire meet","LIFT 08"}
};
static constexpr int count=int(std::size(sites));
static const char* title(int i){return i>=0&&i<count?sites[i].name:"";}
static vec3 wall(int i){return {sites[i].x,CURB,sites[i].z};}
static vec3 door(int i){return wall(i)+vec3{0,0,2.2f};}
static int lease(vec3 p,vec3 n,float width){
  if(n.z<.999f)return -1;
  for(int i=0;i<count;i++)if(len2(wall(i)-p)<.0001f&&fabsf(width-sites[i].width)<.01f)return i;
  return -1;
}
// Custom stencil for the garage fascia, bay numbers and marquee. Space in
// a stroke breaks the path. Metric quads preserve clean lines at any zoom.
static void lettering(MB &m,const char *label,vec3 c,float h,Finish f,float tilt=.085f){
  static constexpr const char *forms[]={
    "000718485750 0353","00084857554404 4453514000","581807011050","00083856523000",
    "58080050 0343","000858 0343","5818070110505333","0008 5058 0454",
    "0858 2820 0050","585140100102","0008 580350","080050",
    "0008245850","00085058","100107184857514010","00084857544303",
    "100107184857514010 3250","00084857544303 2350","581807051453514000",
    "0858 2820","080110405158","082058","0800225058","0850 0058",
    "082458 2420","08580050"
  };
  static constexpr const char *numbers[]={
    "100107184857514010 0256","062820 0050","0718485755010050",
    "084857554413 4453514000","380353 4048","5808044453514000",
    "48180701104051534404","085820","100103144453514010 1444574818070514",
    "1010405157481807051444"
  };
  int size=int(strlen(label));
  Finish prev=m.st;m.st=f;
  for(int i=0;i<size;i++){
    char k=label[i];
    const char* path=k>='A'&&k<='Z'?forms[k-'A']:k>='0'&&k<='9'?numbers[k-'0']:k=='/'?"0058":k=='-'?"0454":"";
    auto point=[&](const char *p){
      float y=(p[1]-'0')*.125f-.5f;
      return c+vec3{((i-.5f*(size-1))*.86f+(p[0]-'0'-2.5f)*.114f+y*tilt)*h,y*h,0};
    };
    vec3 last;bool move=true;
    while(*path){
      if(*path==' '){move=true;path++;continue;}
      vec3 v=point(path);path+=2;
      if(!move&&len2(v-last)>1.e-10f){
        vec3 along=norm(v-last)*(.063f*h),side={-along.y,along.x,0};
        vec3 a=last-along*.9f,b=v+along*.9f;
        m.quad(a-side,b-side,b+side,a+side);
      }
      last=v;move=false;
    }
  }
  m.st=prev;
}
}
