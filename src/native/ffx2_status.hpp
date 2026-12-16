#pragma once
// The main menu party cursor and the character selector draw the same vitals.
// See Docs/ffx2-status-screen.md for native display gates and the level formula.
#include "ffx2_table_text.hpp"
#include "profile.hpp"

namespace ffx::ffx2menu {
inline uintptr_t playerRecord(unsigned id) {
    return ffx2NativeAddress(Ffx2Only::PlayerStatus)+id*0x80;
}

// The portrait getter passes the equipped job through 0x21ddc0. This path
// already has a character, unlike generic menu help with fixed job owners.
inline unsigned equippedDress(unsigned id) {
    const auto raw=read<std::uint16_t>(playerRecord(id)+0x36,0xffff);
    if(raw<0x5000 || raw>0x5021) return 0;
    const auto cls=playerClass(id);
    if(cls>2) return raw;
    const auto slot=3u*(raw&0xfff)+cls;
    const auto mapped=read<std::uint16_t>(ffx2NativeAddress(Ffx2Only::DressphereTextRemap)+2*slot,0xffff)&0xfff;
    return mapped<=0x21?0x5000u|mapped:0;
}

inline void captureVitals(unsigned id,StatusVitals& out) {
    if(id>0x16) return;
    const auto player=playerRecord(id);
    const auto cls=playerClass(id);
    const auto experience=read<int>(playerRecord(cls)+0x14,-1);
    uintptr_t growth=0,end=0;
    const auto table=read<uintptr_t>(ffx2NativeAddress(Ffx2Only::PlayerGrowth));
    std::uint8_t factors[2]{};
    if(experience>=0 && ffx2TableRecord(table,cls,7,growth,end) && growth<=end && end-growth>=7 &&
       copy(growth+5,factors,sizeof factors)) {
        out.experience=experience;out.growth=factors[0];out.base=factors[1];
    }
    // 0x210410 bypasses the job test for creature portraits. Other rows
    // show dashes instead of vitals with no equipped dressphere.
    if(id<15) {
        const auto dress=equippedDress(id);
        if(!dress || dress==0x5000) return;
        out.dressBytes=static_cast<std::uint16_t>(captureFfx2TableText(
            read<uintptr_t>(ffx2NativeAddress(Ffx2Only::KernelDressphereText)),dress,0,
            out.dress.data(),static_cast<unsigned>(out.dress.size())));
    }
    std::int32_t values[4]{};
    if(!copy(player+0x1c,values,sizeof values)) return;
    out.hp=values[0];out.mp=values[1];out.maxHp=values[2];out.maxMp=values[3];
}

// Worker only. 0x217120 computes the displayed level from EXP. Reading the
// cached level byte or calling the game would miss its class and writeback.
inline unsigned statusLevel(const StatusVitals& v) {
    if(v.experience<0 || (!v.growth && !v.base)) return 0;
    for(int level=1;level<99;++level) {
        const int next=((level+1)*v.growth+v.base)*level*level/10;
        if(next<=0 || v.experience<next) return static_cast<unsigned>(level);
    }
    return 99;
}

inline std::wstring vitalsDetail(const StatusVitals& v,const ffx2text::Charset& charset) {
    std::wstring line;
    if(v.dressBytes && v.dressBytes<=v.dress.size())
        line=ffx2text::menuLine(ffx2text::decode(v.dress.data(),v.dressBytes,charset));
    auto append=[&](const std::wstring& value) {
        if(!line.empty()) line+=L", ";
        line+=value;
    };
    if(const auto level=statusLevel(v)) append(L"level "+std::to_wstring(level));
    auto pair=[&](const wchar_t* label,int current,int maximum) {
        if(maximum>0 && current>=0 && current<=maximum)
            append(label+std::to_wstring(current)+L"/"+std::to_wstring(maximum));
    };
    pair(L"HP ",v.hp,v.maxHp);pair(L"MP ",v.mp,v.maxMp);
    return line;
}
}
