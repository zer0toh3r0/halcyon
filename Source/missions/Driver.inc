bool Driver::loaded(vec3 p) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(p) <= 0) return true;
  return false;
}

void Driver::drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt) {
  if (c.wrecked) {
    c.in = VehCtl();
    return;
  }
  float d = len(c.p - hero.p);
  if (tick++ % 20 == 0) land = loaded(c.p) && loaded(c.p + c.fwd() * 12);
  if (c.health < .15f) c.health = .15f;
  if (!ghost) {
    if (c.mode != VM_SIM) c.mode = VM_SIM;
    c.engine = true;
    c.in = ai.drive(c, goal, goalV, top, rude, dt);
    still = fabsf(c.speed()) < 1.2f && top > 3 ? still + dt : 0;
    bool flipped = c.up().y < .3f;
    if (d > 175 || !land || (still > 5 && d > 40) || (flipped && d > 30 && still > 2)) {
      ghost = true;
      ghostT = still > 2 ? 2.5f : 0;
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
      v = std::max(6.f, std::min(top, len(c.v)));
      still = 0;
    }
    return;
  }
  ghostT -= dt;
  c.mode = VM_PARKED;
  c.in = VehCtl();
  if (way.size() < 2 || k + 1 >= way.size()) {
    if (len(flat(goal - c.p)) > 25 && tick % 60 == 0) {
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
    }
    if (way.size() < 2) {
      ghost = false;
      return;
    }
  }
  v = damp(v, std::min(top, 17.f) * .85f, 1, dt);
  float go_ = v * dt;
  while (k + 1 < way.size()) {
    vec3 e = way[k + 1] - c.p;
    float L = len(e);
    if (L > go_) {
      c.p += e * (go_ / L);
      c.q = qlerp(c.q, qbasis(norm(e), {0, 1, 0}), 1 - expf(-8 * dt));
      c.v = norm(e) * v;
      break;
    }
    c.p = way[k + 1];
    go_ -= L;
    k++;
  }
  c.w = {0, 0, 0};
  if (tick % 20 == 0 && d < 160 && ghostT <= 0 && land) {
    bool room = true;
    for (auto &o : cars.v)
      if (o.on && o.id != c.id && len(o.p - c.p) < 5.5f) room = false;
    if (room) {
      ghost = false;
      c.p.y = W.ground(c.p.x, c.p.z, c.p.y + 1).y + .05f;
      c.mode = VM_SIM;
      ai.reset();
    }
  }
  if (tick % 400 == 0) {
    way = gMap.route(c.p, goal, c.fwd());
    k = 0;
  }
}
