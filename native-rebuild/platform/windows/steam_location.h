#pragma once
#include <windows.h>
#include <shellapi.h>
#include <string>

namespace lume::platform::windows {
// Where Steam is installed, as Steam itself records it. Empty without Steam.
inline std::string SteamDirectory() {
    const auto read=[](HKEY root,const wchar_t* key,const wchar_t* name) {
        wchar_t value[1024]{};DWORD size=sizeof(value)-sizeof(wchar_t);
        return RegGetValueW(root,key,name,RRF_RT_REG_SZ,nullptr,value,&size)==ERROR_SUCCESS?std::wstring(value):std::wstring{};
    };
    auto path=read(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath");
    if(path.empty())path=read(HKEY_LOCAL_MACHINE,L"SOFTWARE\\WOW6432Node\\Valve\\Steam",L"InstallPath");
    if(path.empty())return {};
    const int size=WideCharToMultiByte(CP_UTF8,0,path.data(),static_cast<int>(path.size()),nullptr,0,nullptr,nullptr);
    std::string result(static_cast<std::size_t>(size>0?size:0),'\0');
    if(size>0)WideCharToMultiByte(CP_UTF8,0,path.data(),static_cast<int>(path.size()),result.data(),size,nullptr,nullptr);
    return result;
}
// Opens the Workshop of Wallpaper Engine inside Steam, where the user is
// signed in. Only films are listed: the other kinds need Wallpaper Engine to
// run. Without Wallpaper Engine it is the page of the program, without Steam
// the page of Steam.
inline void OpenSteamWorkshop(bool steam,bool engine) {
    ShellExecuteW(nullptr,L"open",!steam?L"https://store.steampowered.com/about/":
        !engine?L"steam://store/431960":
        L"steam://openurl/https://steamcommunity.com/workshop/browse/?appid=431960&browsesort=trend&section=readytouseitems&requiredtags%5B%5D=Video&requiredtags%5B%5D=Everyone",
        nullptr,nullptr,SW_SHOWNORMAL);
}
}
