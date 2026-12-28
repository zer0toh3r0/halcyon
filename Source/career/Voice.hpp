// Career audio is stored before HCPD0001. No file IO is performed on the mixer thread.
namespace CareerVoice {
struct Clip{std::vector<int16_t> pcm;};
inline std::vector<Clip> takes;
inline bool load(FILE *f,long long after){
  struct Tail{char tag[8]; uint32_t bytes,n;} h{};
  if(after<16||_fseeki64(f,after-16,SEEK_SET)||fread(&h,16,1,f)!=1||memcmp(h.tag,"NWCAST01",8)
     ||h.n<220||h.n>1024||h.bytes>200u*1024*1024||after<16+h.bytes||_fseeki64(f,after-16-h.bytes,SEEK_SET))return false;
  std::vector<Clip> bank(h.n);
  for(auto &c:bank){
    uint32_t n=0;if(fread(&n,4,1,f)!=1||n<2400||n>24000*30||_ftelli64(f)+2*n>after-16)return false;
    c.pcm.resize(n);if(fread(c.pcm.data(),2,n,f)!=n)return false;
    int peak=0;for(int16_t q:c.pcm)peak=std::max(peak,std::abs(int(q)));
    if(peak<256)return false;
  }
  if(_ftelli64(f)!=after-16)return false;
  takes.swap(bank);
  return true;
}
}
