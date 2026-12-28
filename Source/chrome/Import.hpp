#pragma once
#ifdef _WIN32
#include <filesystem>
#include <fstream>

// First boot only. Follow published slot indexes, never timestamps or stale
// playthroughs. Use an unpublished sibling until the whole import succeeds.
// The original is never used as a fallback write destination.
static void importMotorPool(){
  namespace fs=std::filesystem;
  const wchar_t* root=_wgetenv(L"APPDATA");
  if(!root || !*root)return;
  try {
    const auto source=fs::path(root)/L"GRIDLOCK 02 Last Call";
    const auto live=fs::path(root)/L"GRIDLOCK 02 Livewire";
    if(fs::exists(live)||!fs::is_directory(source))return;
    const auto temp=fs::path(root)/(L"GRIDLOCK 02 Livewire - Import "+std::to_wstring(GetCurrentProcessId()));
    if(!fs::create_directory(temp))return;
    auto safe=[](const fs::path& p){
      DWORD f=GetFileAttributesW(p.c_str());
      return f!=INVALID_FILE_ATTRIBUTES && !(f&FILE_ATTRIBUTE_REPARSE_POINT);
    };
    auto copy=[&](const fs::path& part){
      if(safe(source/part)&&fs::is_regular_file(source/part))fs::copy_file(source/part,temp/part);
    };
    auto slot=[&](const fs::path& part){
      if(!safe(source/part)||!safe(source/part/"save.txt"))return false;
      fs::create_directories(temp/part);
      copy(part/"save.txt");copy(part/"ifone.txt");
      const auto album=part/"IFONE Photos";
      if(safe(source/album)&&fs::is_directory(source/album)){
        fs::create_directory(temp/album);
        for(auto &file:fs::directory_iterator(source/album)){
          auto name=file.path().filename().wstring();
          if(name.size()<=64 && name.find(L"IFONE-")==0 && file.path().extension()==L".bmp")
            copy(album/file.path().filename());
        }
      }
      return fs::is_regular_file(temp/part/"save.txt");
    };
    copy("preferences.txt");
    for(int id=1;id<=Campaign::count;++id){
      char idx[24],part[64];snprintf(idx,sizeof idx,"slot-%02d.txt",id);
      if(!safe(source/idx)){if(id==1)slot("");continue;}
      int gen=0;
      if(!(std::ifstream(source/idx)>>gen)||gen<1||gen>999999)continue;
      snprintf(part,sizeof part,"Slot %02d - Run %04d",id,gen);
      if(slot(part)){
        std::ofstream pointer(temp/idx,std::ios::binary);
        pointer.exceptions(std::ios::badbit|std::ios::failbit);
        pointer<<gen<<'\n';pointer.close();
      }
    }
    fs::rename(temp,live);
  }catch(const std::exception& e){
    fprintf(stderr,"Livewire could not copy the existing slots. Original profiles untouched. %s\n",e.what());
  }
}
#endif
