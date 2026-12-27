// ---- rigid bodies: the space ---------------------------------------------------

namespace HAL {
// namespace phys, answered by Jolt. A Space is stepped by one thread, which may be the only one to talk to it; the solver spreads its work over a small pool that
// all spaces share. Body ids are Jolt's own (23 bits of place, 8 of sequence); a walker's have the top bit set.
namespace phys {
static inline JPH::Vec3 jv(vec3 a) { return JPH::Vec3(a.x, a.y, a.z); }
static inline JPH::Quat jq(quat q) { return JPH::Quat(q.x, q.y, q.z, q.w); }
static inline vec3 gv(JPH::Vec3Arg a) { return {a.GetX(), a.GetY(), a.GetZ()}; }
static inline quat gq(JPH::QuatArg q) { return {q.GetX(), q.GetY(), q.GetZ(), q.GetW()}; }
static inline bool fit(float a) { return a > -1e6f && a < 1e6f; }
static inline bool fit(vec3 a) { return fit(a.x) && fit(a.y) && fit(a.z); }
static inline quat unit(quat q) {
  const float k = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
  return k > 1e-8f && k < 1e8f ? qnorm(q) : quat();
}
static inline uint32_t bits(int l) { return 1u << l; }

// who meets whom. A walker looks for walls and other walkers by himself; his body here only shoves what is loose
static const uint32_t MEETS[LAYERS] = {ON_PROP | ON_DEBRIS | ON_LIMB, ON_ALL, ON_STATIC | ON_PROP | ON_MOVER, ON_STATIC | ON_PROP | ON_LIMB | ON_MOVER | ON_WALKER, ON_PROP | ON_DEBRIS | ON_LIMB,
                                       ON_PROP | ON_LIMB};
static const uint8_t TREE[LAYERS] = {0, 1, 2, 1, 1, 1};  // what stands still, what moves and the small stuff each have a tree of their own
struct Trees final : JPH::BroadPhaseLayerInterface {
  JPH::uint GetNumBroadPhaseLayers() const override { return 3; }
  JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer l) const override { return JPH::BroadPhaseLayer(TREE[l % LAYERS]); }
};
static inline uint32_t treesOf(uint32_t mask) {
  uint32_t t = 0;
  for (int l = 0; l < LAYERS; l++)
    if (mask >> l & 1) t |= bits(TREE[l]);
  return t;
}
struct PairOk final : JPH::ObjectLayerPairFilter {
  bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override { return MEETS[a] >> b & 1; }
};
struct TreeOk final : JPH::ObjectVsBroadPhaseLayerFilter {
  bool ShouldCollide(JPH::ObjectLayer a, JPH::BroadPhaseLayer t) const override { return treesOf(MEETS[a]) >> (JPH::BroadPhaseLayer::Type)t & 1; }
};
struct LayerMask final : JPH::ObjectLayerFilter {
  uint32_t mask;
  explicit LayerMask(uint32_t m) : mask(m) {}
  bool ShouldCollide(JPH::ObjectLayer l) const override { return mask >> l & 1; }
};
struct TreeMask final : JPH::BroadPhaseLayerFilter {
  uint32_t mask;
  explicit TreeMask(uint32_t m) : mask(treesOf(m)) {}
  bool ShouldCollide(JPH::BroadPhaseLayer t) const override { return mask >> (JPH::BroadPhaseLayer::Type)t & 1; }
};

static const float STEP = 1 / 60.f;
static const uint32_t WALKS = 0x80000000u;
static const int MATES = 12;

struct Space::Impl final : JPH::ContactListener {
  struct Rec {  // what the game knows about a body, by its place in Jolt's list
    uint32_t id = 0, serial = 0;  // id 0: nobody
    int user = 0, sub = 0;
    Layer layer = STATIC;
    uint8_t mates = 0, joints = 0;
    bool moved = false, carried = false;
    float calm = 0, goalT = 0;
    vec3 p0, p1, goalP;  // the last two placings, and where a mover is wanted
    quat q0, q1, goalQ;
    uint16_t mate[MATES] = {};  // bodies it passes through: what it hangs on, and what overlapped when that was made
  };
  struct Joint {
    JPH::Ref<JPH::TwoBodyConstraint> c;
    uint32_t a = 0, b = 0, gen = 1;
    float force = 0;
    uint8_t kind = 0;
    bool on = false;
  };
  struct Walker {
    JPH::Ref<JPH::CharacterVirtual> c;
    uint32_t id = 0, gen = 1, inner = JPH::BodyID::cInvalidBodyID;
    float r = .3f, height = 1.8f;
    vec3 was, now, ride, v;  // ride: the speed of what carries him, kept while he is in the air
    bool on = false;
  };
  struct Mates final : JPH::GroupFilter {
    const Impl *m = nullptr;
    bool CanCollide(const JPH::CollisionGroup &a, const JPH::CollisionGroup &b) const override {
      const uint32_t i = a.GetGroupID(), k = b.GetGroupID();
      if (i >= m->rec.size() || k >= m->rec.size()) return true;
      const Rec &r = m->rec[i];
      for (int n = 0; n < r.mates; n++)
        if (r.mate[n] == k) return false;
      return true;
    }
  };
  Trees trees;
  PairOk pairOk;
  TreeOk treeOk;
  JPH::PhysicsSystem sys;
  JPH::Ref<Mates> mates = new Mates;
  std::vector<Rec> rec;
  std::vector<Joint> joint;
  std::vector<uint32_t> freeJoint, moved, carried, found;
  std::vector<Walker> walker;
  std::vector<Knock> knock, rough;
  std::atomic<int> knocks{0};
  JPH::RefConst<JPH::Shape> shapes[512];
  vec3 shapeKey[512];
  int count[LAYERS] = {}, bodies = 0, joints = 0, room = 0, threads = 0, fresh = 0;
  uint32_t serial = 0;
  float ms = 0, owed = 0, lo = 0, hi = 1;

  // everything a Space shares with the others
  struct Shared {
    int users = 0;
    JPH::JobSystemThreadPool *pool = nullptr;
    JPH::JobSystemSingleThreaded *alone = nullptr;
    JPH::TempAllocatorImplWithMallocFallback *temp = nullptr;
  };
  static Shared &shared() {
    static Shared s;
    return s;
  }
  JPH::BodyInterface &bi() { return sys.GetBodyInterfaceNoLock(); }
  JPH::Body *body(uint32_t id) const { return sys.GetBodyLockInterfaceNoLock().TryGetBody(JPH::BodyID(id)); }

  Impl(int n, int th) {
    Shared &s = shared();
    if (!s.users++) {
      static bool once = false;
      if (!once) {
        once = true;
        JPH::CollisionDispatch::sInit();
        JPH::CompoundShape::sRegister();
        JPH::ConvexShape::sRegister();
        JPH::StaticCompoundShape::sRegister();
        JPH::SphereShape::sRegister();
        JPH::BoxShape::sRegister();
        JPH::CapsuleShape::sRegister();
        JPH::CylinderShape::sRegister();
        JPH::ConvexHullShape::sRegister();
        JPH::RotatedTranslatedShape::sRegister();
        JPH::OffsetCenterOfMassShape::sRegister();
        JPH::ScaledShape::sRegister();
        JPH::EmptyShape::sRegister();
      }
      s.temp = new JPH::TempAllocatorImplWithMallocFallback(16 << 20);
      s.alone = new JPH::JobSystemSingleThreaded(JPH::cMaxPhysicsJobs);
    }
    const int cores = (int)std::thread::hardware_concurrency();
    if (th > 1 && cores >= 8) th += cores >= 12 ? 2 : 1;
    threads = std::max(0, std::min(th, cores - 1));
    if (threads && !s.pool) s.pool = new JPH::JobSystemThreadPool(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::min(threads, 8));
    else if (cores >= 8 && s.pool && s.pool->GetMaxConcurrency() <= threads) s.pool->SetNumThreads(std::min(threads, 8));  // the street came first and asked for less
    room = std::max(256, std::min(n, 60000));
    sys.Init((JPH::uint)room + 65, 0, (JPH::uint)std::max(8192, room * 3), (JPH::uint)std::max(4096, room + room / 2), trees, treeOk, pairOk);
    sys.SetGravity(JPH::Vec3(0, -9.81f, 0));
    sys.SetContactListener(this);
    JPH::PhysicsSettings ps = sys.GetPhysicsSettings();
    ps.mPenetrationSlop = .005f;  // a shard is a centimetre thick: it must not sink in by two
    ps.mMinVelocityForRestitution = .6f;
    ps.mTimeBeforeSleep = .4f;
    ps.mPointVelocitySleepThreshold = .04f;
    sys.SetPhysicsSettings(ps);
    mates->m = this;
    rec.resize((size_t)room + 65);
    rough.resize(2048);
    knock.reserve(64);
    joint.reserve(1024);
    walker.resize(64);
    found.reserve(1024);
    moved.reserve(1024);
    // place 0 is taken by a body of no use, so that no id is 0
    JPH::BodyCreationSettings b(new JPH::SphereShape(.01f), JPH::Vec3(0, -900, 0), JPH::Quat::sIdentity(), JPH::EMotionType::Static, (JPH::ObjectLayer)STATIC);
    bi().CreateBody(b);
  }
  ~Impl() {
    empty();
    Shared &s = shared();
    if (!--s.users) {
      delete s.pool;
      delete s.alone;
      delete s.temp;
      s = Shared();
    }
  }
  void empty() {
    for (Joint &j : joint)
      if (j.on) sys.RemoveConstraint(j.c), j.c = nullptr, j.on = false;
    freeJoint.clear();
    for (int i = (int)joint.size() - 1; i >= 0; i--) joint[i].gen++, freeJoint.push_back((uint32_t)i);
    for (Walker &w : walker) w.c = nullptr, w.on = false;
    for (Rec &r : rec) {
      if (r.id && !(r.id & WALKS)) bi().RemoveBody(JPH::BodyID(r.id)), bi().DestroyBody(JPH::BodyID(r.id));
      r = Rec();
    }
    moved.clear(), carried.clear(), knock.clear();
    std::fill(count, count + LAYERS, 0);
    bodies = joints = fresh = 0, owed = 0, lo = 0, hi = 1;
  }

  Rec *of(uint32_t id) {
    const uint32_t i = id & JPH::BodyID::cMaxBodyIndex;
    return id && !(id & WALKS) && i < rec.size() && rec[i].id == id ? &rec[i] : nullptr;
  }
  Walker *foot(uint32_t id) {
    const uint32_t i = id & 0xffff;
    return (id & WALKS) && i < walker.size() && walker[i].on && walker[i].id == id ? &walker[i] : nullptr;
  }
  JPH::BodyID real(uint32_t id) {  // Jolt's name for whoever has this id
    if (Walker *w = foot(id)) return JPH::BodyID(w->inner);
    return of(id) ? JPH::BodyID(id) : JPH::BodyID();
  }
  Rec &at(JPH::BodyID b) { return rec[b.GetIndex()]; }
  // Hundreds of walls put in one by one make a poor tree: build it afresh before it is used
  void settle() {
    if (fresh > 300) sys.OptimizeBroadPhase(), fresh = 0;
  }

  // ---- making and removing
  const JPH::Shape *shape(int kind, vec3 k) {  // boxes, balls and capsules of the same size share one shape
    uint32_t h = (uint32_t)kind * 0x9E3779B1u;
    for (float f : {k.x, k.y, k.z}) {
      uint32_t u;
      memcpy(&u, &f, 4);
      h = (h ^ u) * 0x01000193u;
      h ^= h >> 15;
    }
    const int i = (int)(h % 128) + kind * 128;
    if (shapes[i] && shapeKey[i].x == k.x && shapeKey[i].y == k.y && shapeKey[i].z == k.z) return shapes[i];
    const JPH::Shape *s = nullptr;
    if (kind == 0) s = new JPH::BoxShape(jv(k), std::min(.02f, std::min(k.x, std::min(k.y, k.z)) * .5f));
    if (kind == 1) s = new JPH::SphereShape(k.x);
    if (kind == 2) s = new JPH::CapsuleShape(k.y, k.x);
    if (kind == 3) s = new JPH::CylinderShape(k.y, k.x, std::min(.02f, std::min(k.x, k.y) * .5f));
    shapes[i] = s, shapeKey[i] = k;
    return s;
  }
  uint32_t add(const JPH::Shape *sh, vec3 p, quat q, const Spec &s) {
    JPH::RefConst<JPH::Shape> keep(sh);
    if (!sh || !fit(p) || !fit(s.v) || !fit(s.w)) return 0;
    const Layer l = s.layer >= WALKER ? MOVER : s.layer;
    const bool still = l == STATIC;
    JPH::BodyCreationSettings b(sh, jv(p), jq(unit(q)), still ? JPH::EMotionType::Static : l == MOVER ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic, (JPH::ObjectLayer)l);
    b.mAllowDynamicOrKinematic = still;
    if (l != MOVER) {
      const float mass = s.mass > 0 && fit(s.mass) ? s.mass : sh->GetMassProperties().mMass * .6f;
      b.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
      b.mMassPropertiesOverride.mMass = clampf(mass, .02f, 50000);
      b.mInertiaMultiplier = l == LIMB ? 2.f : l == DEBRIS ? 1.5f : 1.f;  // thin, light things tremble with what they really have
      b.mLinearVelocity = jv(s.v), b.mAngularVelocity = jv(s.w);
    }
    b.mFriction = clampf(s.friction, 0, 2), b.mRestitution = clampf(s.bounce, 0, .95f);
    b.mLinearDamping = std::max(0.f, s.drag), b.mAngularDamping = std::max(0.f, s.spinDrag);
    b.mGravityFactor = s.gravity;
    b.mMaxAngularVelocity = 40, b.mMaxLinearVelocity = s.bullet ? 400.f : 90.f;
    b.mMotionQuality = JPH::EMotionQuality::LinearCast;  // only what moves more than 4 cm in a step is really swept
    b.mEnhancedInternalEdgeRemoval = l == PROP;  // floors are laid out of many boxes
    if (l == PROP || still) b.mNumVelocityStepsOverride = 20;  // else a stack of ten sways until it falls
    if (bodies >= room) shed();
    JPH::Body *o = bodies < room ? bi().CreateBody(b) : nullptr;
    if (!o) return 0;
    const uint32_t id = o->GetID().GetIndexAndSequenceNumber();
    Rec &r = at(o->GetID());
    r = Rec();
    r.id = id, r.serial = ++serial, r.user = s.user, r.sub = s.sub, r.layer = l;
    r.p0 = r.p1 = p, r.q0 = r.q1 = unit(q);
    bi().AddBody(o->GetID(), still || s.asleep ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
    count[l]++, bodies++, fresh += still;
    return id;
  }
  void shed() {  // full: the oldest piece of debris makes room
    Rec *old = nullptr;
    for (Rec &r : rec)
      if (r.id && !(r.id & WALKS) && r.layer == DEBRIS && (!old || r.serial < old->serial)) old = &r;
    if (old) drop(old->id);
  }
  void drop(uint32_t id) {
    Rec *r = of(id);
    if (!r) return;
    unhook(id);
    const JPH::BodyID b(id);
    if (r->layer != DEBRIS && r->layer != LIMB) rouse(b);
    count[r->layer]--, bodies--;
    bi().RemoveBody(b);
    bi().DestroyBody(b);
    *r = Rec();
  }
  void rouse(JPH::BodyID b) {  // whatever leans on it finds out
    const JPH::Body *o = sys.GetBodyLockInterfaceNoLock().TryGetBody(b);
    if (!o) return;
    JPH::AABox box = o->GetWorldSpaceBounds();
    box.ExpandBy(JPH::Vec3::sReplicate(.04f));
    bi().ActivateBodiesInAABox(box, TreeMask(ON_PROP | ON_DEBRIS | ON_LIMB), LayerMask(ON_PROP | ON_DEBRIS | ON_LIMB));
  }

  // ---- joints
  void mateUp(uint32_t a, uint32_t b) {
    const uint32_t i = a & JPH::BodyID::cMaxBodyIndex, k = b & JPH::BodyID::cMaxBodyIndex;
    auto put = [&](uint32_t x, uint32_t y) {
      Rec &r = rec[x];
      for (int n = 0; n < r.mates; n++)
        if (r.mate[n] == y) return;
      if (r.mates == MATES) memmove(r.mate, r.mate + 1, sizeof r.mate - sizeof r.mate[0]), r.mates--;
      r.mate[r.mates++] = (uint16_t)y;
      if (JPH::Body *o = body(r.id)) o->SetCollisionGroup(JPH::CollisionGroup(mates, x, 0));
    };
    put(i, k), put(k, i);
  }
  void unmate(uint32_t a, uint32_t b) {
    const uint32_t i = a & JPH::BodyID::cMaxBodyIndex, k = b & JPH::BodyID::cMaxBodyIndex;
    auto cut = [&](uint32_t x, uint32_t y) {
      Rec &r = rec[x];
      for (int n = 0; n < r.mates; n++)
        if (r.mate[n] == y) r.mate[n] = r.mate[--r.mates];
    };
    cut(i, k), cut(k, i);
  }
  bool overlap(const JPH::Body &a, const JPH::Body &b) const {
    if (!a.GetWorldSpaceBounds().Overlaps(b.GetWorldSpaceBounds())) return false;
    JPH::AnyHitCollisionCollector<JPH::CollideShapeCollector> hit;
    JPH::CollideShapeSettings cs;
    JPH::CollisionDispatch::sCollideShapeVsShape(a.GetShape(), b.GetShape(), JPH::Vec3::sOne(), JPH::Vec3::sOne(), a.GetCenterOfMassTransform(), b.GetCenterOfMassTransform(), JPH::SubShapeIDCreator(),
                                                 JPH::SubShapeIDCreator(), cs, hit);
    return hit.HadHit();
  }
  uint32_t hook(JPH::TwoBodyConstraint *c, uint32_t a, uint32_t b, float force, int kind) {
    uint32_t i;
    if (!freeJoint.empty()) i = freeJoint.back(), freeJoint.pop_back();
    else if (joint.size() < 0xfff0) i = (uint32_t)joint.size(), joint.emplace_back();
    else return 0;
    Joint &j = joint[i];
    j.c = c, j.a = a, j.b = b, j.force = force, j.kind = (uint8_t)kind, j.on = true;
    if (b) {
      if (kind == 5) {  // the shoulders sit inside the chest: what overlaps in the pose he goes limp in stays free to
        for (int side = 0; side < 2; side++) {
          const uint32_t x = side ? b : a, y = side ? a : b;
          const Rec q = *of(x);
          for (int n = 0; n < q.mates; n++) {
            const Rec &z = rec[q.mate[n]];
            const JPH::Body *m0 = z.id ? body(z.id) : nullptr, *m1 = body(y);
            if (m0 && m1 && z.id != y && overlap(*m0, *m1)) mateUp(z.id, y);
          }
        }
      }
      mateUp(a, b);
      of(b)->joints++;
    }
    of(a)->joints++;
    joints++;
    sys.AddConstraint(c);
    wakeUp(a), wakeUp(b);
    return j.gen % 0x7fff << 16 | (i + 1);
  }
  Joint *jointOf(uint32_t id) {
    const uint32_t i = (id & 0xffff) - 1;
    return id && i < joint.size() && joint[i].on && joint[i].gen % 0x7fff == id >> 16 ? &joint[i] : nullptr;
  }
  void cut(Joint &j) {
    if (!j.on) return;
    sys.RemoveConstraint(j.c);
    j.c = nullptr, j.on = false, j.gen++;
    if (Rec *r = of(j.a)) r->joints--;
    if (Rec *r = of(j.b)) r->joints--;
    if (j.b) unmate(j.a, j.b);
    joints--;
    wakeUp(j.a), wakeUp(j.b);
    freeJoint.push_back((uint32_t)(&j - joint.data()));
  }
  void unhook(uint32_t id) {  // it is about to go
    Rec &r = *of(id);
    if (r.joints)
      for (Joint &j : joint)
        if (j.on && (j.a == id || j.b == id)) cut(j);
    while (r.mates) unmate(id, r.mate[r.mates - 1]);
  }
  void wakeUp(uint32_t id) {
    if (Rec *r = of(id))
      if (r->layer != STATIC) r->calm = 0, bi().ActivateBody(JPH::BodyID(id));
  }
  bool pair(uint32_t &a, uint32_t &b, JPH::Body *&A, JPH::Body *&B) {
    if (!of(a)) std::swap(a, b);
    if (a == b || !of(a) || (b && !of(b))) return false;
    A = body(a), B = b ? body(b) : &JPH::Body::sFixedToWorld;
    return A && B;
  }

  // ---- what happens during a step; several threads at once
  JPH::ValidateResult OnContactValidate(const JPH::Body &a, const JPH::Body &b, JPH::RVec3Arg, const JPH::CollideShapeResult &c) override {
    const int la = a.GetObjectLayer(), lb = b.GetObjectLayer();
    if (la != WALKER && lb != WALKER) return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
    if (la == LIMB || lb == LIMB) {  // he wades through the fallen, but does not stamp them into the floor
      const JPH::Body &w = la == WALKER ? a : b;
      if (w.GetLinearVelocity().LengthSq() < .6f || std::fabs(c.mPenetrationAxis.Normalized().GetY()) > .75f) return JPH::ValidateResult::RejectAllContactsForThisBodyPair;
    }
    return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
  }
  void OnContactAdded(const JPH::Body &a, const JPH::Body &b, const JPH::ContactManifold &c, JPH::ContactSettings &s) override {
    if (a.GetObjectLayer() == WALKER) s.mCombinedFriction = .1f, s.mInvMassScale2 = .6f;
    if (b.GetObjectLayer() == WALKER) s.mCombinedFriction = .1f, s.mInvMassScale1 = .6f;
    const JPH::RVec3 p = c.GetWorldSpaceContactPointOn1(0);
    const float speed = (a.GetPointVelocity(p) - b.GetPointVelocity(p)).Dot(c.mWorldSpaceNormal);
    if (speed < .35f) return;
    const int i = knocks.fetch_add(1, std::memory_order_relaxed);
    if (i >= (int)rough.size()) return;
    Knock &k = rough[i];
    const Rec &ra = at(a.GetID()), &rb = at(b.GetID());
    const float ma = a.IsDynamic() ? a.GetMotionProperties()->GetInverseMassUnchecked() : 0, mb = b.IsDynamic() ? b.GetMotionProperties()->GetInverseMassUnchecked() : 0;
    k.a = ra.id, k.b = rb.id, k.userA = ra.user, k.userB = rb.user, k.subA = ra.sub, k.subB = rb.sub, k.layerA = ra.layer, k.layerB = rb.layer;
    k.p = gv(p), k.n = gv(c.mWorldSpaceNormal), k.speed = speed, k.impulse = speed / std::max(ma + mb, 1e-4f);
  }
  Rec &at(JPH::BodyID b) const { return const_cast<Rec &>(rec[b.GetIndex()]); }

  void run(float dt) {
    const auto t0 = std::chrono::steady_clock::now();
    settle();
    for (size_t i = 0; i < carried.size();) {
      Rec *r = of(carried[i]);
      if (r && r->goalT > 1e-5f) {
        const float k = std::min(1.f, dt / r->goalT);
        const vec3 p = r->p1 + (r->goalP - r->p1) * k;
        const quat q = k >= 1 ? r->goalQ : blend(r->q1, r->goalQ, k);
        bi().MoveKinematic(JPH::BodyID(r->id), jv(p), jq(q), dt);
        r->goalT -= dt;
        i++;
      } else {
        if (r) r->carried = false, bi().SetLinearAndAngularVelocity(JPH::BodyID(r->id), JPH::Vec3::sZero(), JPH::Vec3::sZero());
        carried[i] = carried.back(), carried.pop_back();
      }
    }
    for (Walker &w : walker)
      if (w.on) bi().SetLinearVelocity(JPH::BodyID(w.inner), jv(w.v)), w.v = w.v * .5f;  // kept a moment, in case walk() is not called each step
    for (uint32_t i : moved) rec[i].p0 = rec[i].p1, rec[i].q0 = rec[i].q1, rec[i].moved = false;
    moved.clear();
    auto note = [&] {
      const JPH::BodyID *b = sys.GetActiveBodiesUnsafe(JPH::EBodyType::RigidBody);
      for (uint32_t n = sys.GetNumActiveBodies(JPH::EBodyType::RigidBody), k = 0; k < n; k++) {
        Rec &r = at(b[k]);
        if (!r.moved && r.id && !(r.id & WALKS)) r.moved = true, moved.push_back(b[k].GetIndex());
      }
    };
    note();
    knocks = 0;
    Shared &s = shared();
    JPH::JobSystem *js = s.alone;
    if (threads && s.pool && sys.GetNumActiveBodies(JPH::EBodyType::RigidBody) > 40) js = s.pool;
    sys.Update(dt, 1, s.temp, js);
    note();
    for (size_t n = 0; n < moved.size(); n++) {
      const uint32_t i = moved[n];
      Rec &r = rec[i];
      const JPH::Body *o = body(r.id);
      if (!o) continue;
      const vec3 p = gv(o->GetPosition());
      const quat q = gq(o->GetRotation());
      if (!fit(p) || !fit(q.x + q.y + q.z + q.w) || (r.layer != MOVER && p.y < -150)) {
        const uint32_t id = r.id;
        moved[n] = moved.back(), moved.pop_back(), n--;
        drop(id);
        continue;
      }
      r.p1 = p, r.q1 = q;
      if (r.layer == DEBRIS && o->IsActive()) {  // small stuff goes to sleep early
        r.calm = o->GetLinearVelocity().LengthSq() < .02f && o->GetAngularVelocity().LengthSq() < .4f ? r.calm + dt : 0;
        if (r.calm > .25f) r.calm = 0, bi().DeactivateBody(JPH::BodyID(r.id));
      } else if (r.layer != MOVER && r.layer != DEBRIS && o->IsActive() && o->GetLinearVelocity().LengthSq() < .35f && o->GetAngularVelocity().LengthSq() < .6f) {
        // what hardly moves comes to rest, instead of swaying for ever
        bi().SetLinearAndAngularVelocity(JPH::BodyID(r.id), o->GetLinearVelocity() * .97f, o->GetAngularVelocity() * .95f);
      }
    }
    for (Walker &w : walker)
      if (w.on) bi().SetLinearVelocity(JPH::BodyID(w.inner), JPH::Vec3::sZero()), w.c->SetPosition(w.c->GetPosition());
    for (Joint &j : joint)
      if (j.on && j.force > 0 && (awake(j.a) || awake(j.b)) && strain(j) > j.force * dt) cut(j);
    // the hardest knocks first; they arrive in whatever order the threads found them, so equal ones need an order of their own
    const int n = std::min(knocks.load(), (int)rough.size()), top = std::min(n, 64);
    std::partial_sort(rough.begin(), rough.begin() + top, rough.begin() + n, [](const Knock &a, const Knock &b) {
      if (a.impulse != b.impulse) return a.impulse > b.impulse;
      if (a.a != b.a) return a.a < b.a;
      if (a.b != b.b) return a.b < b.b;
      return a.p.x != b.p.x ? a.p.x < b.p.x : a.p.z != b.p.z ? a.p.z < b.p.z : a.p.y < b.p.y;
    });
    knock.assign(rough.begin(), rough.begin() + top);
    ms += (std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms) * .1f;
  }
  bool awake(uint32_t id) const {
    const JPH::Body *b = id ? body(id) : nullptr;
    return b && b->IsActive();
  }
  static quat blend(quat a, quat b, float k) {
    const float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -k : k, o = 1 - k;
    return unit({a.x * o + b.x * s, a.y * o + b.y * s, a.z * o + b.z * s, a.w * o + b.w * s});
  }
  static float strain(const Joint &j) {  // what it took to hold the two together, newton seconds
    switch (j.kind) {
      case 1: return static_cast<const JPH::PointConstraint *>(j.c.GetPtr())->GetTotalLambdaPosition().Length();
      case 2: {
        auto *c = static_cast<const JPH::FixedConstraint *>(j.c.GetPtr());
        return c->GetTotalLambdaPosition().Length() + c->GetTotalLambdaRotation().Length() * 2;  // a lever of half a metre
      }
      case 3: return static_cast<const JPH::HingeConstraint *>(j.c.GetPtr())->GetTotalLambdaPosition().Length();
      case 4: return std::fabs(static_cast<const JPH::DistanceConstraint *>(j.c.GetPtr())->GetTotalLambdaPosition());
      case 5: return static_cast<const JPH::SwingTwistConstraint *>(j.c.GetPtr())->GetTotalLambdaPosition().Length();
    }
    return 0;
  }

  // ---- asking
  struct Finder final : JPH::CollideShapeBodyCollector {
    std::vector<uint32_t> &out;
    explicit Finder(std::vector<uint32_t> &o) : out(o) {}
    void AddHit(const JPH::BodyID &b) override { out.push_back(b.GetIndex()); }
  };
  void fill(Hit &h, JPH::BodyID b, float t, vec3 p, vec3 n) const {
    const Rec &r = at(b);
    h.id = r.id, h.user = r.user, h.sub = r.sub, h.layer = r.layer, h.t = t, h.p = p, h.n = n;
  }
  JPH::RefConst<JPH::Shape> upright(float r, float height) {
    const float half = std::max(.01f, height * .5f - r);
    return new JPH::RotatedTranslatedShape(JPH::Vec3(0, height * .5f, 0), JPH::Quat::sIdentity(), new JPH::CapsuleShape(half, r));
  }
};

Space::~Space() { close(); }
bool Space::open(int bodies, int threads) {
  if (m && m->room >= std::min(bodies, 60000) && (m->threads > 0) == (threads > 0)) return clear(), true;
  close();
  m = new Impl(bodies, threads);
  return true;
}
void Space::clear() {
  if (m) m->empty();
}
void Space::close() {
  delete m;
  m = nullptr;
}
void Space::step(float dt) {
  if (!m || !(dt > 1e-6f)) return;
  m->run(std::min(dt, .05f));
  m->lo = 0, m->hi = 1;
}
void Space::tick(float dt) {
  if (!m) return;
  if (!(dt > 1e-6f)) {  // the world stands still: so do the bodies in every picture of it
    m->lo = m->hi;
    return;
  }
  m->owed += dt;
  if (m->owed > STEP - 1e-4f) {
    m->run(STEP);
    m->owed = std::max(0.f, m->owed - STEP);
    if (m->owed > STEP) m->owed = 0;
  }
  m->lo = std::min(1.f, m->owed / STEP), m->hi = m->lo + std::min(dt / STEP, .5f);  // a little past 1 when a step falls due within the next tick: on it goes at the same speed
}
uint32_t Space::box(vec3 h, vec3 p, quat q, const Spec &s) {
  if (!m || !fit(h)) return 0;
  return m->add(m->shape(0, {std::max(h.x, .002f), std::max(h.y, .002f), std::max(h.z, .002f)}), p, q, s);
}
uint32_t Space::ball(float r, vec3 p, const Spec &s) { return m && fit(r) ? m->add(m->shape(1, {std::max(r, .004f), 0, 0}), p, quat(), s) : 0; }
uint32_t Space::capsule(float r, float half, vec3 p, quat q, const Spec &s) { return m && fit(r + half) ? m->add(m->shape(2, {std::max(r, .004f), std::max(half, .002f), 0}), p, q, s) : 0; }
uint32_t Space::cylinder(float r, float half, vec3 p, quat q, const Spec &s) { return m && fit(r + half) ? m->add(m->shape(3, {std::max(r, .004f), std::max(half, .004f), 0}), p, q, s) : 0; }
uint32_t Space::hull(const vec3 *pt, int n, vec3 p, quat q, const Spec &s) {
  if (!m || n < 4) return 0;
  JPH::Array<JPH::Vec3> v;
  v.reserve((size_t)n);
  vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo;
  for (int i = 0; i < n; i++) {
    if (!fit(pt[i])) return 0;
    v.push_back(jv(pt[i]));
    lo = {std::min(lo.x, pt[i].x), std::min(lo.y, pt[i].y), std::min(lo.z, pt[i].z)}, hi = {std::max(hi.x, pt[i].x), std::max(hi.y, pt[i].y), std::max(hi.z, pt[i].z)};
  }
  const vec3 h = (hi - lo) * .5f;
  const float thin = std::min(h.x, std::min(h.y, h.z));
  JPH::ConvexHullShapeSettings hs(v, std::min(.02f, thin * .4f));
  hs.mHullTolerance = std::min(1e-3f, std::max(thin, 1e-3f) * .1f);
  const auto r = hs.Create();
  if (r.IsValid()) return m->add(r.Get(), p, q, s);
  if (std::max(h.x, std::max(h.y, h.z)) < .002f) return 0;
  // flat, or all in a line: the box around it has to do
  const vec3 b{std::max(h.x, .003f), std::max(h.y, .003f), std::max(h.z, .003f)}, c = (lo + hi) * .5f;
  return m->add(new JPH::RotatedTranslatedShape(jv(c), JPH::Quat::sIdentity(), new JPH::BoxShape(jv(b), .001f)), p, q, s);
}
uint32_t Space::boxes(const Piece *part, int n, vec3 p, quat q, const Spec &s) {
  if (!m || n < 1) return 0;
  JPH::StaticCompoundShapeSettings cs;
  for (int i = 0; i < n; i++) {
    const vec3 h{std::max(part[i].half.x, .002f), std::max(part[i].half.y, .002f), std::max(part[i].half.z, .002f)};
    if (!fit(h) || !fit(part[i].p)) return 0;
    cs.AddShape(jv(part[i].p), jq(unit(part[i].q)), m->shape(0, h));
  }
  const auto r = cs.Create();
  return r.IsValid() ? m->add(r.Get(), p, q, s) : 0;
}
void Space::remove(uint32_t id) {
  if (!m) return;
  if (Impl::Walker *w = m->foot(id)) {
    m->rec[w->inner & JPH::BodyID::cMaxBodyIndex] = Impl::Rec();
    w->c = nullptr, w->on = false;
    m->count[WALKER]--, m->bodies--;
  } else m->drop(id);
}
bool Space::has(uint32_t id) const { return m && (m->of(id) || m->foot(id)); }
int Space::count(Layer l) const { return m && l < LAYERS ? m->count[l] : 0; }
Body Space::get(uint32_t id, float mix) const {
  Body o;
  if (!m) return o;
  if (const Impl::Walker *w = m->foot(id)) {
    o.p = w->was + (w->now - w->was) * mix, o.v = w->v, o.on = o.awake = true;
    return o;
  }
  const Impl::Rec *r = m->of(id);
  const JPH::Body *b = r ? m->body(id) : nullptr;
  if (!b) return o;
  const float k = m->lo + (m->hi - m->lo) * mix;
  o.on = true, o.awake = b->IsActive();
  if (r->moved && k != 1) o.p = r->p0 + (r->p1 - r->p0) * k, o.q = Impl::blend(r->q0, r->q1, k);
  else o.p = r->p1, o.q = r->q1;
  if (o.awake) o.v = gv(b->GetLinearVelocity()), o.w = gv(b->GetAngularVelocity());
  return o;
}
void Space::put(uint32_t id, vec3 p, quat q) {
  if (!m || !fit(p)) return;
  if (m->foot(id)) return place(id, p);
  if (Impl::Rec *r = m->of(id)) {
    r->p0 = r->p1 = p, r->q0 = r->q1 = unit(q), r->goalT = 0, r->calm = 0;
    m->bi().SetPositionAndRotation(JPH::BodyID(id), jv(p), jq(r->q1), r->layer == STATIC ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
  }
}
void Space::carry(uint32_t id, vec3 p, quat q, float dt) {
  Impl::Rec *r = m ? m->of(id) : nullptr;
  if (!r || r->layer != MOVER || !fit(p)) return;
  r->goalP = p, r->goalQ = unit(q), r->goalT = std::max(dt, 1e-4f);
  if (!r->carried) r->carried = true, m->carried.push_back(id);
}
void Space::speed(uint32_t id, vec3 v, vec3 w) {
  Impl::Rec *r = m ? m->of(id) : nullptr;
  if (!r || r->layer == STATIC || !fit(v) || !fit(w)) return;
  m->wakeUp(id);
  m->bi().SetLinearAndAngularVelocity(JPH::BodyID(id), jv(v), jv(w));
}
void Space::push(uint32_t id, vec3 impulse, vec3 at) {
  Impl::Rec *r = m ? m->of(id) : nullptr;
  if (!r || r->layer == STATIC || r->layer == MOVER || !fit(impulse) || !fit(at)) return;
  m->wakeUp(id);
  m->bi().AddImpulse(JPH::BodyID(id), jv(impulse), jv(at));
}
void Space::wake(uint32_t id) {
  if (m) m->wakeUp(id);
}
void Space::loosen(uint32_t id, float mass, vec3 v, vec3 w, Layer l) {
  Impl::Rec *r = m ? m->of(id) : nullptr;
  if (!r || !fit(v) || !fit(w) || r->layer == MOVER) return;
  if (l != DEBRIS && l != LIMB) l = PROP;
  const JPH::BodyID b(id);
  if (r->layer == STATIC) {
    m->rouse(b);
    JPH::Body *o = m->body(id);
    if (!o || !o->GetMotionPropertiesUnchecked()) return;
    if (mass > 0 && fit(mass)) {
      JPH::MassProperties mp = o->GetShape()->GetMassProperties();
      mp.ScaleToMass(clampf(mass, .02f, 50000));
      o->GetMotionPropertiesUnchecked()->SetMassProperties(JPH::EAllowedDOFs::All, mp);
    }
    m->count[STATIC]--, m->count[l]++;
    r->layer = l, r->serial = ++m->serial;
    m->bi().SetObjectLayer(b, (JPH::ObjectLayer)l);
    m->bi().SetMotionType(b, JPH::EMotionType::Dynamic, JPH::EActivation::Activate);
  }
  m->wakeUp(id);
  m->bi().SetLinearAndAngularVelocity(b, jv(v), jv(w));
}
void Space::gravityOf(uint32_t id, float k) {
  if (m && m->of(id) && m->of(id)->layer != STATIC && fit(k)) m->bi().SetGravityFactor(JPH::BodyID(id), k), m->wakeUp(id);
}

uint32_t Space::pin(uint32_t a, uint32_t b, vec3 at, float force) {
  JPH::Body *A, *B;
  if (!m || !fit(at) || !m->pair(a, b, A, B)) return 0;
  JPH::PointConstraintSettings s;
  s.mPoint1 = s.mPoint2 = jv(at);
  return m->hook(s.Create(*A, *B), a, b, force, 1);
}
uint32_t Space::weld(uint32_t a, uint32_t b, float force) {
  JPH::Body *A, *B;
  if (!m || !m->pair(a, b, A, B)) return 0;
  JPH::FixedConstraintSettings s;
  s.mAutoDetectPoint = b != 0;
  if (!b) s.mPoint1 = s.mPoint2 = A->GetCenterOfMassPosition();
  return m->hook(s.Create(*A, *B), a, b, force, 2);
}
static JPH::Vec3 along(vec3 d) { return fit(d) && dot(d, d) > 1e-8f ? jv(d).Normalized() : JPH::Vec3::sAxisY(); }
uint32_t Space::hinge(uint32_t a, uint32_t b, vec3 at, vec3 axis, float lo, float hi, float stiff, float force) {
  JPH::Body *A, *B;
  if (!m || !fit(at) || !m->pair(a, b, A, B)) return 0;
  if (!b) std::swap(lo, hi), lo = -lo, hi = -hi;  // on the world it is the body whose turning counts
  JPH::HingeConstraintSettings s;
  s.mPoint1 = s.mPoint2 = jv(at);
  s.mHingeAxis1 = s.mHingeAxis2 = along(axis);
  s.mNormalAxis1 = s.mNormalAxis2 = s.mHingeAxis1.GetNormalizedPerpendicular();
  s.mLimitsMin = clampf(lo, -PI, 0), s.mLimitsMax = clampf(hi, 0, PI);
  s.mMaxFrictionTorque = std::max(0.f, stiff);
  return m->hook(s.Create(*A, *B), a, b, force, 3);
}
uint32_t Space::rope(uint32_t a, uint32_t b, vec3 pa, vec3 pb, float longest, float force) {
  JPH::Body *A, *B;
  const uint32_t first = a;
  if (!m || !fit(pa) || !fit(pb) || !m->pair(a, b, A, B)) return 0;
  if (a != first) std::swap(pa, pb);
  JPH::DistanceConstraintSettings s;
  s.mPoint1 = jv(pa), s.mPoint2 = jv(pb);
  s.mMinDistance = 0, s.mMaxDistance = std::max(longest, .01f);
  return m->hook(s.Create(*A, *B), a, b, force, 4);
}
uint32_t Space::limb(uint32_t a, uint32_t b, vec3 at, vec3 axis, float cone, float twist, float stiff) {
  JPH::Body *A, *B;
  if (!m || !fit(at) || !m->pair(a, b, A, B)) return 0;
  JPH::SwingTwistConstraintSettings s;
  s.mPosition1 = s.mPosition2 = jv(at);
  s.mTwistAxis1 = s.mTwistAxis2 = along(axis);
  s.mPlaneAxis1 = s.mPlaneAxis2 = s.mTwistAxis1.GetNormalizedPerpendicular();
  s.mNormalHalfConeAngle = s.mPlaneHalfConeAngle = clampf(cone, 0, PI);
  s.mTwistMaxAngle = clampf(twist, 0, PI), s.mTwistMinAngle = -s.mTwistMaxAngle;
  s.mMaxFrictionTorque = std::max(0.f, stiff);
  return m->hook(s.Create(*A, *B), a, b, 0, 5);
}
void Space::cut(uint32_t id) {
  if (Impl::Joint *j = m ? m->jointOf(id) : nullptr) m->cut(*j);
}
bool Space::joined(uint32_t id) const { return m && m->jointOf(id); }

bool Space::ray(vec3 o, vec3 d, float far_, uint32_t mask, Hit &h, uint32_t ignore) const {
  h = Hit();
  h.t = far_;
  if (!m || !fit(o) || !fit(d) || !(far_ > 0)) return false;
  m->settle();
  far_ = std::min(far_, 1e5f);
  const JPH::RRayCast r{jv(o), jv(d * far_)};
  JPH::RayCastResult hit;
  const JPH::IgnoreSingleBodyFilter skip(ignore ? m->real(ignore) : JPH::BodyID());
  if (!m->sys.GetNarrowPhaseQueryNoLock().CastRay(r, hit, TreeMask(mask), LayerMask(mask), skip)) return false;
  const JPH::Body *b = m->sys.GetBodyLockInterfaceNoLock().TryGetBody(hit.mBodyID);
  if (!b) return false;
  const JPH::Vec3 p = r.GetPointOnRay(hit.mFraction);
  m->fill(h, hit.mBodyID, hit.mFraction * far_, gv(p), hit.mFraction > 0 ? gv(b->GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, p)) : norm(-d));
  return true;
}
bool Space::sweep(vec3 o, float r, vec3 d, float far_, uint32_t mask, Hit &h, uint32_t ignore) const {
  if (!(r > 1e-4f)) return ray(o, d, far_, mask, h, ignore);
  h = Hit();
  h.t = far_;
  if (!m || !fit(o) || !fit(d) || !fit(r) || !(far_ > 0)) return false;
  m->settle();
  far_ = std::min(far_, 1e5f);
  JPH::SphereShape ball(r);
  ball.SetEmbedded();
  const JPH::RShapeCast c = JPH::RShapeCast::sFromWorldTransform(&ball, JPH::Vec3::sOne(), JPH::RMat44::sTranslation(jv(o)), jv(d * far_));
  JPH::ShapeCastSettings cs;
  JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> hit;
  const JPH::IgnoreSingleBodyFilter skip(ignore ? m->real(ignore) : JPH::BodyID());
  m->sys.GetNarrowPhaseQueryNoLock().CastShape(c, cs, JPH::RVec3::sZero(), hit, TreeMask(mask), LayerMask(mask), skip);
  if (!hit.HadHit()) return false;
  const JPH::Vec3 n = hit.mHit.mPenetrationAxis;
  m->fill(h, hit.mHit.mBodyID2, std::max(0.f, hit.mHit.mFraction) * far_, gv(hit.mHit.mContactPointOn2), n.LengthSq() > 1e-12f ? gv(-n.Normalized()) : norm(-d));
  return true;
}
int Space::touch(vec3 c, float r, uint32_t mask, uint32_t *out, int most) const {
  if (!m || !fit(c) || !fit(r) || most < 1) return 0;
  m->settle();
  struct Hits final : JPH::CollideShapeCollector {
    Impl *m;
    uint32_t *out;
    int n = 0, most;
    Hits(Impl *i, uint32_t *o, int k) : m(i), out(o), most(k) {}
    void AddHit(const JPH::CollideShapeResult &h) override {
      const uint32_t id = m->at(h.mBodyID2).id;
      if (n && out[n - 1] == id) return;
      out[n++] = id;
      if (n == most) ForceEarlyOut();
    }
  } hits(m, out, most);
  JPH::SphereShape ball(std::max(r, 1e-3f));
  ball.SetEmbedded();
  m->sys.GetNarrowPhaseQueryNoLock().CollideShape(&ball, JPH::Vec3::sOne(), JPH::RMat44::sTranslation(jv(c)), JPH::CollideShapeSettings(), jv(c), hits, TreeMask(mask), LayerMask(mask));
  return hits.n;
}
int Space::blast(vec3 c, float r, float impulse, float up, uint32_t mask, uint32_t *out, int most) {
  if (!m || !fit(c) || !fit(impulse) || !(r > 0) || !fit(r)) return 0;
  m->settle();
  m->found.clear();
  Impl::Finder find(m->found);
  m->sys.GetBroadPhaseQuery().CollideSphere(jv(c), r, find, TreeMask(mask), LayerMask(mask));
  int n = 0;
  for (uint32_t i : m->found) {
    Impl::Rec &e = m->rec[i];
    if (!e.id) continue;
    if (n < most && out) out[n] = e.id;
    n++;
    if (e.layer != PROP && e.layer != DEBRIS && e.layer != LIMB) continue;
    JPH::Body *b = m->body(e.id);
    if (!b) continue;
    const vec3 com = gv(b->GetCenterOfMassPosition()), near_ = gv(b->GetWorldSpaceBounds().GetClosestPoint(jv(c)));
    float k = len(near_ - c) / r;
    k = 1 - k * k;
    if (k <= 0) continue;
    Hit h;
    if (n < 400 && ray(c, com - c, 1, ON_STATIC, h) && h.t < .97f) k *= .3f;  // behind a wall
    // light things would leave faster than anyone can see: ten kilos of air go with each
    const float mass = 1 / std::max(b->GetMotionProperties()->GetInverseMassUnchecked(), 1e-5f);
    const float dv = std::min(impulse * k / (mass + 10), e.layer == LIMB ? 15.f : 24.f);
    // each its own way, so that a heap does not leave as one
    const uint32_t s = e.serial * 2654435761u;
    const vec3 odd{(s & 255) / 127.5f - 1, (s >> 8 & 255) / 127.5f - 1, (s >> 16 & 255) / 127.5f - 1};
    vec3 d = com - c;
    d = dot(d, d) > 1e-6f ? norm(d) : vec3{0, 1, 0};
    d = norm(d + vec3{0, up, 0} + odd * .18f);
    m->wakeUp(e.id);
    m->bi().AddLinearAndAngularVelocity(JPH::BodyID(e.id), jv(d * dv), jv(cross(odd, d) * std::min(dv * (e.layer == DEBRIS ? 2.f : .6f), 25.f)));
  }
  return n;
}

uint32_t Space::walker(vec3 feet, float r, float height, int user, int sub) {
  if (!m || !fit(feet) || !fit(r) || !fit(height)) return 0;
  uint32_t i = 0;
  while (i < m->walker.size() && m->walker[i].on) i++;
  if (i == m->walker.size()) return 0;
  Impl::Walker &w = m->walker[i];
  r = std::max(r, .05f), height = std::max(height, r * 2 + .02f);
  const auto sh = m->upright(r, height);
  JPH::CharacterVirtualSettings s;
  s.mShape = sh, s.mInnerBodyShape = sh, s.mInnerBodyLayer = (JPH::ObjectLayer)WALKER;
  s.mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -r);
  const float bulk = r / .3f * (r / .3f) * height / 1.8f;
  s.mMass = 75 * bulk, s.mMaxStrength = 260 * bulk;
  s.mMaxNumHits = 64, s.mMaxCollisionIterations = 4;
  s.mCharacterPadding = .02f, s.mPredictiveContactDistance = .08f;
  w.c = new JPH::CharacterVirtual(&s, jv(feet), JPH::Quat::sIdentity(), &m->sys);
  w.inner = w.c->GetInnerBodyID().GetIndexAndSequenceNumber();
  if (w.c->GetInnerBodyID().IsInvalid()) return w.c = nullptr, 0;
  w.on = true, w.gen = w.gen % 0x7fff + 1, w.id = WALKS | w.gen << 16 | i;
  w.r = r, w.height = height, w.was = w.now = feet, w.ride = w.v = {};
  Impl::Rec &e = m->rec[w.inner & JPH::BodyID::cMaxBodyIndex];
  e = Impl::Rec();
  e.id = w.id, e.serial = ++m->serial, e.user = user, e.sub = sub, e.layer = WALKER;
  m->count[WALKER]++, m->bodies++;
  return w.id;
}
Walk Space::walk(uint32_t id, vec3 v, float dt) {
  Walk o;
  Impl::Walker *w = m ? m->foot(id) : nullptr;
  if (!w) return o;
  o.p = w->now;
  if (!(dt > 1e-5f)) return o;
  if (!fit(v)) v = {};
  m->settle();
  using Ground = JPH::CharacterBase::EGroundState;
  JPH::CharacterVirtual &c = *w->c;
  const uint32_t mask = ON_STATIC | ON_PROP | ON_MOVER | ON_WALKER;
  const TreeMask tm(mask);
  const LayerMask lm(mask);
  const JPH::Vec3 fall(0, -9.81f, 0);
  auto &temp = *Impl::shared().temp;
  const bool up = c.GetGroundState() == Ground::OnGround, hop = v.y > .3f;
  vec3 to = v;
  if (up) {
    c.UpdateGroundVelocity();
    w->ride = gv(c.GetGroundVelocity());
    const Impl::Rec *g = c.GetGroundBodyID().IsInvalid() ? nullptr : &m->at(c.GetGroundBodyID());
    if (g && g->layer != MOVER) w->ride = len(w->ride) > 4 ? vec3() : w->ride * .5f;
    if (g && g->layer == WALKER)  // nobody stays on another one's shoulders
      if (const Impl::Walker *z = m->foot(g->id)) to += norm(flat(w->now - z->now) + vec3{1e-3f, 0, 0}) * 2.f;
    if (!hop) to.y = 0;
  }
  const vec3 ride = up || hop ? w->ride : flat(w->ride);
  c.SetLinearVelocity(jv(to + ride));
  JPH::CharacterVirtual::ExtendedUpdateSettings e;
  e.mStickToFloorStepDown = up && !hop ? JPH::Vec3(0, -.45f, 0) : JPH::Vec3::sZero();
  e.mWalkStairsStepUp = JPH::Vec3(0, .43f, 0);
  c.ExtendedUpdate(dt, fall, e, tm, lm, {}, {}, temp);
  vec3 p = gv(c.GetPosition());
  if (!fit(p)) p = w->now, c.SetPosition(jv(p)), c.SetLinearVelocity(JPH::Vec3::sZero());
  const vec3 real = (p - w->now) / dt;
  w->was = w->now, w->now = p;
  w->v = flat(len(real) < 30 ? real : real * (30 / len(real)));
  o.p = p, o.v = real - ride;
  o.ground = c.GetGroundState() == Ground::OnGround;
  if (o.ground) {
    o.v.y = 0;
    o.groundN = gv(c.GetGroundNormal());
    if (!c.GetGroundBodyID().IsInvalid()) o.on = m->at(c.GetGroundBodyID()).id, o.onUser = m->at(c.GetGroundBodyID()).user;
  } else o.v.y = v.y > 0 ? clampf(o.v.y, 0, v.y) : clampf(o.v.y, v.y, 0);
  return o;
}
void Space::place(uint32_t id, vec3 feet) {
  Impl::Walker *w = m ? m->foot(id) : nullptr;
  if (!w || !fit(feet)) return;
  w->was = w->now = feet, w->ride = w->v = {};
  w->c->SetPosition(jv(feet));
  w->c->SetLinearVelocity(JPH::Vec3::sZero());
  const uint32_t mask = ON_STATIC | ON_PROP | ON_MOVER | ON_WALKER;
  w->c->RefreshContacts(TreeMask(mask), LayerMask(mask), {}, {}, *Impl::shared().temp);
}
bool Space::stature(uint32_t id, float height) {
  Impl::Walker *w = m ? m->foot(id) : nullptr;
  if (!w || !fit(height)) return false;
  height = std::max(height, w->r * 2 + .02f);
  if (std::fabs(height - w->height) < 1e-3f) return true;
  const auto sh = m->upright(w->r, height);
  const uint32_t mask = ON_STATIC | ON_PROP | ON_MOVER;
  if (!w->c->SetShape(sh, height < w->height ? FLT_MAX : .02f, TreeMask(mask), LayerMask(mask), {}, {}, *Impl::shared().temp)) return false;
  w->c->SetInnerBodyShape(sh);
  w->height = height;
  return true;
}
const std::vector<Knock> &Space::knocks() const {
  static const std::vector<Knock> none;
  return m ? m->knock : none;
}
Stats Space::stats() const {
  Stats s;
  if (!m) return s;
  s.bodies = m->bodies, s.joints = m->joints, s.ms = m->ms;
  s.awake = std::max(0, (int)m->sys.GetNumActiveBodies(JPH::EBodyType::RigidBody) - m->count[WALKER]);
  return s;
}
}  // namespace phys
} // HAL
