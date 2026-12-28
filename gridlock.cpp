#include "engine/Platform.hpp"
#include "engine/Editions.hpp"
#ifdef _WIN32
#include <windows.h>
#include "chrome/Import.hpp"
#endif

int main(int argc,char **argv){
  if(argc==2 && !strncmp(argv[1],"--lc-slot=",10) && strlen(argv[1])==11 &&
    argv[1][10]>'0' && argv[1][10]<='0'+Campaign::count)Campaign::request=argv[1][10]-'0';
  if(!editions::loadBanks())return 41;
  if(getenv("GRIDLOCK_VOICE_TEST"))return 0;
  // A fresh worker process owns each city. Release the window, audio device and
  // physics world before requesting the next one. Only the profile crosses over.
  if(getenv("GRIDLOCK_CHECK_ANCHORS")){
    if(!editions::checkSaves())return 32;
    fprintf(stderr,"LAST CALL + ARCHIVE profile round trip OK\n");
    if (getenv("GRIDLOCK_CHECK_ARCHIVE")) return editions::archive();
  }
#ifdef _WIN32
  if(!getenv("GRIDLOCK_CHECK_ANCHORS"))importMotorPool();
#endif
  const int result = editions::startHalcyon() ? editions::halcyon() : editions::archive();
  if (result != 42) return result;
#ifdef _WIN32
  wchar_t file[32768];
  DWORD n = GetModuleFileNameW(nullptr, file, 32768);
  STARTUPINFOW start{}; start.cb = sizeof(start);
  PROCESS_INFORMATION process{};
  if(!n||n>=32768)return 1;
  std::wstring cmd=L"\""+std::wstring(file)+L"\"";
  if(Campaign::next)cmd+=L" --lc-slot="+std::to_wstring(Campaign::next);
  if(!CreateProcessW(file,cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&start,&process))return 1;
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return 0;
#else
  return 42;
#endif

}
