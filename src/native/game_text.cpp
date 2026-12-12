#include "events.hpp"

namespace ffx {
#ifndef FFX_FIXTURE_SUPPLIES_JOIN
std::wstring join(const std::vector<std::wstring>& parts, const wchar_t* separator) {
    return join(parts,separator,JoinSpacing::Literal);
}
#endif
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* separator,JoinSpacing spacing) {
    std::wstring out;
    for(const auto& part:parts) {
        if(part.empty()) continue;
        if(!out.empty()) {
            const bool punctuated=spacing==JoinSpacing::Sentence && (out.back()==L'?' || out.back()==L'!' || out.back()==L'.');
            out+=punctuated?L" ":separator;
        }
        if(spacing==JoinSpacing::Literal) out+=part;
        else for(wchar_t c:part)
            if(c!=L' ' || out.empty() || out.back()!=L' ') out+=c;
    }
    return out;
}

std::wstring wideFromUtf8(std::string_view bytes,InvalidUtf8 invalid) {
    if(bytes.empty() || bytes.size()>INT_MAX) return {};
    const auto length=static_cast<int>(bytes.size());
    // UTF-16 needs at most one code unit per source byte, including ACP fallback.
    std::wstring out(bytes.size(),0);
    int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data(),length,out.data(),length);
    if(!count && invalid==InvalidUtf8::SystemCodePage)
        count=MultiByteToWideChar(CP_ACP,0,bytes.data(),length,out.data(),length);
    if(!count && invalid==InvalidUtf8::Skip) {
        // A malformed sequence loses only its lead byte; a later valid lead survives.
        for(int at=0;at<length;) {
            const auto lead=static_cast<unsigned char>(bytes[at]);
            const int width=lead<0x80?1:lead<0xe0?2:lead<0xf0?3:4;
            const int written=width<=length-at
                ?MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data()+at,width,out.data()+count,length-count):0;
            at+=written?width:1;
            count+=written;
        }
    }
    out.resize(count);
    return out;
}
}
