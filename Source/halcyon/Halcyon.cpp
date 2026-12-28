#include "halcyon/Edition.inc"

editions::Slot editions::inspect(int slot) {
    auto c=HAL::Saves::inspect(slot);
    return {c.used,c.city,c.id,c.dir,c.data};
}

std::string editions::preferences(const std::string &current, Options d) {
    HAL::SaveData cfg;
    HAL::Saves::parse(current,cfg);
    cfg.music=d.music;cfg.shake=d.shake;cfg.volume=d.volume;cfg.flicker=d.flicker;cfg.invert=d.invert;
    cfg.gain=d.gain;cfg.mouse=d.mouse;cfg.graphics=d.graphics;cfg.hdr=d.hdr;cfg.streaks=d.streaks;cfg.film=d.film;
    cfg.mute=d.mute;
    return HAL::Saves::text(cfg);
}

bool editions::loadBanks() {
  const bool ok=HAL::VO::init();
  if(getenv("GRIDLOCK_VOICE_TEST"))
    fprintf(stderr,"Last Call voice clips %zu, Halcyon audio clips %d\n",HAL::VO::lines.size(),HAL::DistrictAudio::Count);
  return ok && HAL::VO::lines.size()==241 && HAL::NW::validateBank();
}
bool editions::startHalcyon() { return HAL::Saves::startHalcyon(); }
int editions::halcyon() { return HAL::runEdition(); }
bool editions::checkSaves() {
    std::string text;
    HAL::SaveData in,res;in.secs=20;in.lcStarted=true;in.lcMarkers=31;
    for(int i=0;i<17;i++)in.lc[i]=1;
    in.drug.stock[5]=2;in.drug.comp[5]=3;in.cash=7788;
    return archiveRoundTrip(HAL::Saves::text(in),text) &&
           HAL::Saves::parse(text,res) && res.stories()==17 && res.lcMarkers==31 &&
           res.cash==7838 && res.drug.stock[5]==2 && res.drug.comp[5]==3;
}
