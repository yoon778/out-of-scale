#pragma once
#pragma push_macro("near")
#pragma push_macro("far")
#pragma push_macro("APIENTRY")
#undef APIENTRY
#include <Windows.h>
#pragma pop_macro("APIENTRY")
#pragma pop_macro("far")
#pragma pop_macro("near")
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

// Original, synthesized dry plywood tap. No asset download or shared audio changes.
namespace officePanelAudio {
inline const auto& wave() {
    static const auto data=[] {
        constexpr int rate=22050,samples=4410;
        std::array<unsigned char,44+samples*2> bytes{};
        auto word=[&](int at,std::uint32_t value,int count) {
            for(int i=0;i<count;++i) bytes[at+i]=static_cast<unsigned char>((value>>(8*i))&255);
        };
        std::memcpy(bytes.data(),"RIFF",4);word(4,36+samples*2,4);
        std::memcpy(bytes.data()+8,"WAVEfmt ",8);word(16,16,4);word(20,1,2);word(22,1,2);
        word(24,rate,4);word(28,rate*2,4);word(32,2,2);word(34,16,2);
        std::memcpy(bytes.data()+36,"data",4);word(40,samples*2,4);
        std::uint32_t noise=71893;
        for(int i=0;i<samples;++i) {
            const float t=float(i)/rate;
            noise=noise*1664525u+1013904223u;
            const float n=float(noise>>8)/16777215.f*2-1;
            const float tap=(.19f*std::sin(6.2831853f*310*t)+.10f*std::sin(6.2831853f*627*t))*std::exp(-28*t)
                +.12f*n*std::exp(-100*t);
            const auto sample=std::int16_t(tap*32767.f*std::min(1.f,t/.0015f));
            word(44+i*2,static_cast<std::uint16_t>(sample),2);
        }
        return bytes;
    }();
    return data;
}
inline void impact() {
#ifndef OFFICE_PANEL_SILENT
    // Keep sample memory alive for asynchronous playback; missing audio is non-fatal.
    static const HMODULE library=LoadLibraryExW(L"winmm.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    using Play=BOOL(WINAPI*)(LPCWSTR,HMODULE,DWORD);
    static const auto play=library?reinterpret_cast<Play>(GetProcAddress(library,"PlaySoundW")):nullptr;
    if(play) play(reinterpret_cast<LPCWSTR>(wave().data()),nullptr,0x0004|0x0001|0x0002); // MEMORY | ASYNC | NODEFAULT
#endif
}
}
