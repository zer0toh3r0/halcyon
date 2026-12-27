#pragma once
#include <string>

// Only save text and the fields common to both editions cross this boundary.
// The Archive never parses or owns Halcyon's story or voice preferences.
namespace editions {
struct Options {
  bool music, shake, invert, mute, hdr, streaks, film, flicker;
  int graphics, gain, volume;
  float mouse;
};
struct Slot {
  bool used;
  int city, id;
  std::string dir, data;
};
Slot inspect(int slot);
std::string preferences(const std::string &current, Options values);
bool archiveRoundTrip(const std::string &in, std::string &out);
bool checkSaves();
bool loadBanks();
bool startHalcyon();
int halcyon();
int archive();
}
