// ---- the game's side of the sound --------------------------------------------
// Runs on the main thread. Every sound the simulation asks for is written into a diary with its time and place; once a picture the new entries are placed
// around the camera and handed to the mixer (45h_ears). A replay reads the same entries again at its own pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN };
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0;
  };
  enum { NOTES = 2048 };  // AT_SCREEN: menus and money, no place in the world and not part of a replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false, below = false;  // below: the ears are in the subway, its places have nothing to do with the city's
  int serial = 0;
  float tuned = -99, genMs = 0;  // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1) {
    bool ui = (sfx>=SX_TRACE_LINK && sfx<=SX_LINK_DENY) || sfx == SX_BANK || sfx == SX_CASH || sfx == SX_STAR || sfx == SX_TAPE || (sfx >= SX_PAGER && sfx <= SX_CHECKPOINT);
    jot({gTime, hero.p, vol, pan, pitch, (int16_t)sfx, (int8_t)(ui ? AT_SCREEN : AT_HERO)});
  }
  // Sounds that happen somewhere. vol is how loud it is from a few steps away; distance, direction, walls and the time sound takes to arrive are worked out
  // here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1) {
    if (vol > .01f && (below || dot(p - hero.p, p - hero.p) < 700 * 700)) jot({gTime, p, vol, 0, pitch, (int16_t)sfx, AT_PLACE});
  }
  // A footfall at speed v on a kind of ground.
  void step(int surf, bool wet, float v) { play(stepSfx(surf, wet), .21f + .045f * v, 0, .94f + .012f * v); }
  static int stepSfx(int surf, bool wet) {
    return wet ? SX_STEP_WET : surf == SF_METAL ? SX_STEP_METAL : surf == SF_WOOD ? SX_STEP_WOOD : surf == SF_GRASS || surf == SF_DIRT ? SX_STEP_SOFT : SX_STEP;
  }
  void jot(const Note &q) { note[notes++ % NOTES] = q; }
  void push(const Ev &e) {
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return;
    ring[h % QN] = e;
    head.store(h + 1, std::memory_order_release);
  }

  // The dial. Station 0 is off, the last one is the skate tape.
  const char *stationName() const { return ST_NAME[station]; }
  const char *stationStyle() const { return ST_STYLE[station]; }
  void tune(int st) {
    station = st;
    tuned = gTime;
    radio.want.store(++serial << 8 | st, std::memory_order_release);
  }
  // The B key: the next station at the wheel, the tape on or off anywhere else.
  void button() {
    if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE) {
      tune((station + 1) % ST_N);
      play(SX_CLICK, .25f, 0, 1.3f);
    } else
      music = !music;
  }

  // Hands the work of making every sound to a few threads and returns at once; each kind can be heard as soon as it is done. What is only heard below the
  // streets comes last, and one thread is enough for it: the others are needed for the city he starts in.
  void prepare() {
    if (begun) return;
    begun = true;
    born = std::chrono::steady_clock::now();
    left = SX_N + 3;
    int n = std::max(3, std::min(8, (int)std::thread::hardware_concurrency() - 2));
    for (int i = 0; i < n; i++)
      crew.emplace_back([this, i] {
        quickFloats();
        for (;;) {
          int k = job.load();
          if (k >= (i ? SX_PISTOL9 : SX_N) + 3) break;
          if (!job.compare_exchange_strong(k, k + 1)) continue;
          make(k);
          if (--left == 0) genMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - born).count();
        }
      });
  }
  void make(int k) {
    if (k == 0) {
      song = makeTape();
      songUp.store(true, std::memory_order_release);
    } else if (k < 3) {
      murmur(k - 1);
      if (++halves == 2) talkUp.store(true, std::memory_order_release);
    } else {
      k -= 3;
      auto t0 = std::chrono::steady_clock::now();
      bank[k] = makeEffects(k);
      up[k].store(true, std::memory_order_release);
      cost[k] = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
  }
  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  // Seamless diffuse crowd and two separate streams of nearby conversation.
  void murmur(int half) {
    babble[half]=DistrictAudio::sound(DistrictAudio::Walla+half);
    babble[half+2]=DistrictAudio::sound(DistrictAudio::Walla+2+half);
  }
  bool settled() const { return left <= 0; }
  void join() {
    for (auto &t : crew) t.join();
    crew.clear();
  }
  void render(float *L, float *Rr, int n) {
    while (!unit && !settled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Mixer::render(L, Rr, n);
  }  // offline: waits for the sounds to be made
#ifdef __APPLE__
  static OSStatus cb(void *self, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 n, AudioBufferList *io) {
    if (io->mNumberBuffers < 2) {
      for (UInt32 i = 0; i < io->mNumberBuffers; i++) memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
      return noErr;
    }
    ((Audio *)self)->Mixer::render((float *)io->mBuffers[0].mData, (float *)io->mBuffers[1].mData, (int)n);
    return noErr;
  }
  // Tells an output unit where the samples come from and what they look like. The unit converts them to whatever the device runs at, also when the player plugs
  // in something else.
  bool wire(AudioUnit u) {
    AURenderCallbackStruct rc = {cb, this};
    AudioStreamBasicDescription f = {
        SR, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked | (UInt32)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
    return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
           !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
  }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(nullptr, &d);
    if (!c || AudioComponentInstanceNew(c, &unit)) {
      unit = nullptr;
      return;
    }
    if (!wire(unit) || AudioUnitInitialize(unit) || AudioOutputUnitStart(unit)) {
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
  }
  void stop() {
    if (unit) {
      AudioOutputUnitStop(unit);
      AudioUnitUninitialize(unit);
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
#elif defined(_WIN32)
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    unit = plat::soundStart([](void *self, float *l, float *r, int n) { ((Audio *)self)->Mixer::render(l, r, n); }, this, (int)SR);
  }
  void stop() {
    if (unit) plat::soundStop(unit);
    unit = nullptr;
    job = SX_N + 3;
    join();
    radio.stop();
  }
#elif defined(__linux__)
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    if (snd_pcm_open(&unit, "default", SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK) < 0) {
      fprintf(stderr, "Audio disabled: could not open ALSA default device.\n");
      unit = nullptr;
      return;
    }
    unsigned int rate = (unsigned int)SR;
    if (snd_pcm_set_params(unit, SND_PCM_FORMAT_S16, SND_PCM_ACCESS_RW_INTERLEAVED, 2, rate, 1, 50000) < 0) {
      fprintf(stderr, "Audio disabled: could not configure ALSA PCM.\n");
      snd_pcm_close(unit);
      unit = nullptr;
      return;
    }
    audioRun = true;
    audioThread = std::thread([this]() {
      quickFloats();
      constexpr int N = 512;
      float L[N], Rr[N];
      int16_t out[N * 2];
      using Clock = std::chrono::steady_clock;
      const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(N / (double)SR));
      auto due = Clock::now();
      while (audioRun.load(std::memory_order_relaxed)) {
        Mixer::render(L, Rr, N);
        for (int i = 0; i < N; i++) {
          float l = std::max(-1.f, std::min(1.f, L[i]));
          float r = std::max(-1.f, std::min(1.f, Rr[i]));
          out[i * 2] = (int16_t)(l * 32767.f);
          out[i * 2 + 1] = (int16_t)(r * 32767.f);
        }
        const int16_t *p = out;
        snd_pcm_uframes_t left = N;
        while (left && audioRun.load(std::memory_order_relaxed)) {
          snd_pcm_sframes_t written = snd_pcm_writei(unit, p, left);
          if (written == -EAGAIN || written == 0) {
            // Keep the wait bounded even when the device is suspended or unplugged.
            written = snd_pcm_wait(unit, 20);
            if (written >= 0) continue;
          }
          if (written < 0) {
            if (written == -EINTR) continue;
            if ((written == -EPIPE || written == -ESTRPIPE) && snd_pcm_prepare(unit) >= 0) continue;
            fprintf(stderr, "Audio output stopped: %s\n", snd_strerror((int)written));
            return;
          }
          p += written * 2;
          left -= (snd_pcm_uframes_t)written;
        }
        // Some virtual outputs accept samples as fast as the mixer can make them.
        // Allow a 3-period lead, so a real device can still fill its buffer.
        due = std::max(due + period, Clock::now());
        std::this_thread::sleep_until(due - 3 * period);
      }
    });
  }
  void stop() {
    audioRun = false;
    if (audioThread.joinable()) audioThread.join();
    if (unit) {
      snd_pcm_drop(unit);
      snd_pcm_close(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
#endif
  ~Audio() { stop(); }
};
// Last Call / Dialogue edition. One immutable 24 kHz voice bank per process.
// Loader, timing and face analysis run on the game thread, never the device callback.
namespace VO {
struct Clip {
  std::string name, words;
  std::vector<int16_t> pcm;
  std::vector<float> envelope;
};
static std::vector<Clip> lines;
static const Clip* current=nullptr;
static uint32_t ticket=0;
static FILE* openGameImage();
static bool init(){
  if(!lines.empty())return true;
#if defined(_WIN32)
  FILE* f=openGameImage();
  if(!f)return false;
  auto load=[&](){
    struct Tail {char tag[8]; uint32_t size,count;};
    Tail tail{};
    if(_fseeki64(f,-(long long)sizeof tail,SEEK_END))return false;
    auto end=_ftelli64(f);
    if(fread(&tail,sizeof tail,1,f)!=1||memcmp(tail.tag,"GLVOX002",8)||tail.size>200u*1024*1024||tail.size>end||tail.count<1||tail.count>2000)return false;
    if(!DistrictAudio::load(f,end-tail.size))return false;
    if(_fseeki64(f,end-tail.size,SEEK_SET))return false;
    std::vector<Clip> tmp(tail.count);
    for(auto& c:tmp){
      uint32_t hdr[3];
      if(fread(hdr,4,3,f)!=3||hdr[0]>128||hdr[1]>8192||!hdr[2]||hdr[2]>24000*120)return false;
      if(_ftelli64(f)+hdr[0]+hdr[1]+hdr[2]*2>end)return false;
      c.name.resize(hdr[0]);c.words.resize(hdr[1]);c.pcm.resize(hdr[2]);
      if(fread(c.name.data(),1,hdr[0],f)!=hdr[0]||fread(c.words.data(),1,hdr[1],f)!=hdr[1]||fread(c.pcm.data(),2,hdr[2],f)!=hdr[2])return false;
      for(size_t a=0;a<c.pcm.size();a+=240){
        float power=0;
        size_t b=std::min(a+480,c.pcm.size());
        for(size_t i=a;i<b;++i){float u=c.pcm[i]/32768.f;power+=u*u;}
        c.envelope.push_back(std::clamp((sqrtf(power/(b-a))-.007f)*5.75f,0.f,1.f));
      }
    }
    if(_ftelli64(f)!=end)return false;
    lines.swap(tmp);return true;
  };
  bool ok=load();fclose(f);return ok;
#else
  return false;
#endif
}
static const Clip* find(const std::string& n,const std::string& s){
  for(const auto& l:lines)if(l.name==n&&l.words==s)return &l;
  return nullptr;
}
static float duration(const std::string& name,const std::string& words){
  auto c=find(name,words);return c?c->pcm.size()/24000.f:0.f;
}
static bool play(const std::string& name,const std::string& words){
  current=find(name,words);
  if(!current){stop();return false;}
  ticket=LCVoice::play(current->pcm.data(),int(current->pcm.size()));
  return ticket!=0;
}
static void pause(bool p){LCVoice::pause(p);}
static void stop(){current=nullptr;ticket=0;LCVoice::stop();}
static bool active(){return LCVoice::playing(ticket);}
static float mouth(){
  if(!current||!active())return 0;
  auto i=(size_t)(LCVoice::position()*100);
  return i<current->envelope.size()?current->envelope[i]:0.f;
}
}

static Audio snd;
