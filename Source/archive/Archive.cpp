#include "archive/Core.hpp"
#include "engine/Editions.hpp"
#include "archive/GraphicsCompat.inc"
#include "archive/Renderer.inc"
#include "archive/Signs.inc"
#include "archive/Map.inc"
#include "archive/World.inc"
#include "archive/Characters.inc"
#include "archive/Vehicles.inc"
#include "archive/Audio.inc"
#include "archive/Driving.inc"
#include "archive/Drivers.inc"
#include "archive/Streets.inc"
#include "archive/Police.inc"
#include "archive/Skating.inc"
#include "archive/Player.inc"
#include "archive/Camera.inc"
#include "archive/Traffic.inc"
#include "archive/Places.inc"
#include "archive/Missions.inc"
#include "archive/Ink.inc"
#include "archive/Hud.inc"
#include "archive/Travel.inc"
#include "archive/Saves.inc"
#include "archive/Menu.inc"
#include "archive/Phone.inc"
#include "archive/Controls.inc"

namespace ARC {
#include "archive/metro/Shift.inc"
#include "archive/metro/Station.inc"
#include "archive/metro/Train.inc"
#include "archive/metro/Marks.inc"
#include "archive/metro/Combat.inc"
#include "archive/metro/Movement.inc"
#include "archive/metro/Weapons.inc"
#include "archive/metro/Effects.inc"
#include "archive/metro/Hud.inc"
#include "archive/metro/Sound.inc"
#include "archive/Game.inc"
#include "archive/Window.inc"

int editions::archive() { return ARC::runEdition(); }
bool editions::archiveRoundTrip(const std::string &in, std::string &out) {
  ARC::SaveData profile;
  if (!ARC::Saves::parse(in,profile)) return false;
  profile.cash += 50;
  out = ARC::Saves::text(profile);
  return true;
}
