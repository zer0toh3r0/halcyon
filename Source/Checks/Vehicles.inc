// Exercise the exact builders used by the renderer without an OpenGL context.
#ifdef far
#undef far
#endif
static int checkCars() {
  using namespace HAL;
  for (int kind=VK_CAB; kind<VK_N; ++kind) {
    if(!roadCar(kind))continue;
    CarArt::Out car;
    CarArt::make(kind,car);
    if (car.m[0].body.v.empty() || car.m[1].body.v.empty() || car.far.v.empty()
        || car.w[0][0].v.empty()) return 80;
    size_t vertices=0, indices=0;
    uint64_t hash=14695981039346656037ull;
    auto digest=[&](const void *ptr,size_t bytes) {
      auto p=static_cast<const unsigned char *>(ptr);
      for(size_t j=0;j<bytes;j++) { hash ^= p[j]; hash *= 1099511628211ull; }
    };
    auto scan=[&](const Mesh &mesh) {
      vertices+=mesh.v.size(); indices+=mesh.i.size();
      for (const auto &v : mesh.v) {
        for(float x:{v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z,v.uv.x,v.uv.y})
          if(!std::isfinite(x)) std::exit(81);
        digest(&v.p,sizeof v.p);
        digest(&v.n,sizeof v.n);
        digest(&v.uv,sizeof v.uv);
        digest(v.c,sizeof v.c);
        digest(v.m,sizeof v.m);
      }
      for(auto i:mesh.i) if(i>=mesh.v.size()) std::exit(82);
      digest(mesh.i.data(),mesh.i.size()*sizeof(uint32_t));
    };
    auto group=[&](const auto &a) { for(const auto &m:a) scan(m); };
    scan(car.far);
    for(const auto &m:car.m) {
      scan(m.body); scan(m.guts);
      group(m.part); group(m.pane); group(m.dpane);
      group(m.lit); group(m.livery); group(m.club);
    }
    for(const auto &w:car.w) group(w);
    group(car.stop);
    fprintf(stdout,"%2d  %9zu vertices  %9zu indices  %016llx\n",
            kind,vertices,indices,static_cast<unsigned long long>(hash));
  }
  return 0;
}
