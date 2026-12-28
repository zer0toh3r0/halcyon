// Lossless stereo treatment tracks and dry mono field effects. Bank creation
// happens on the normal sound workers. No file I/O or decoding in the callback.
namespace Hardware {
#include "ClinicData.inc"
static_assert(SX_N-SX_TRACE_LINK==std::size(indexTable));
static std::vector<Wave> make(int k){
  const unsigned* row=indexTable[k-SX_TRACE_LINK];
  unsigned off=row[0];
  std::vector<Wave> bank;
  for(int take=1;take<=5&&row[take];++take){
    Wave w(row[take]);
    for(float& v:w){
      int16_t s;
      memcpy(&s,Field+2*off++,2);
      v=s*(1.f/32768.f);
    }
    bank.push_back(std::move(w));
  }
  return bank;
}
}
const char* clinicPCM(int k){
  const char* const tracks[]={nullptr,Hardware::Optic,Hardware::Razor,Hardware::Heel,Hardware::Weave,Hardware::Cooler};
  return k>0&&k<int(std::size(tracks))?tracks[k]:nullptr;
}
