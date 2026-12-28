// The race compass is pure geometry. It can be exercised on the entire
// board, including behind-camera projections, without an OpenGL context.
namespace Raceway {
struct Reading {
  bool valid=false,finish=false;
  vec3 aim,approach,exit,point;
  float metres=0,turn=0,bearing=0;
};
static Reading readGate(const Race &q,vec3 player,vec3 nose){
  Reading h;
  if(q.over||q.gate.size()<2||q.at<1||q.at>q.last())return h;
  h.valid=true;
  h.finish=q.at==q.last();
  h.point=q.g(q.at);
  h.approach=norm(flat(h.point-q.g(q.at-1)));
  h.exit=h.finish?h.approach:norm(flat(q.g(q.at+1)-h.point));
  h.metres=len(h.point-player);
  h.aim=len2(flat(h.point-player))<.04f?h.approach:norm(flat(h.point-player));
  h.turn=atan2f(-cross(h.approach,h.exit).y,dot(h.approach,h.exit));
  h.bearing=atan2f(-cross(nose,h.aim).y,dot(nose,h.aim));
  return h;
}
struct Edge {
  bool visible=false;
  vec2 heading,at;
};
// Project to the visible rectangle, using the real camera, its roll and
// vertical FOV. Behind the lens retain signed azimuth instead of dividing
// by negative depth. Keep lower arrows clear of radar, dials and captions.
static Edge edge(vec3 delta,vec3 f,vec3 up,float fov,float W,float H){
  vec3 right=norm(cross(f,up));up=cross(right,f);
  float x=dot(delta,right),y=-dot(delta,up),w=dot(delta,f);
  float ty=tanf(fov*.5f),tx=ty*W/H;
  if(w>.1f && fabsf(x)<w*tx*.97f && fabsf(y)<w*ty*.96f)return {};
  vec2 direction{x,y};
  if(w<=.1f){
    float side=fabsf(x)<.01f?0.f:x;
    direction={side,-std::min(w,-.2f)*.82f};
  }
  direction=norm(direction);
  const float hw=W*.5f,hh=H*.5f;
  float travel=std::min((hw-60)/std::max(.0001f,fabsf(direction.x)),
        (hh-(direction.y>0?141:40))/std::max(.0001f,fabsf(direction.y)));
  vec2 p=vec2{hw,hh}+direction*travel;
  // The upper corners contain the task and health stacks. The centre
  // columns contain the race clock above and subtitles/big messages below.
  if(p.y<182){
    if(fabsf(p.x-hw)<237)p.x=hw+(direction.x<0?-237:237);
    if(p.x<376||p.x>W-323)p.y=182;
  }
  if(p.y>H-239&&(p.x<255||p.x>W-327))p.y=H-239;
  return {true,direction,p};
}
}
