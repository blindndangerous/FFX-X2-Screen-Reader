#include "ffx2_config.hpp"
#include "events.hpp"
#include <utility>

namespace ffx::ffx2menu {
namespace {
std::uint32_t dword(const std::uint8_t* b,std::size_t at) {
    return b[at]|(std::uint32_t{b[at+1]}<<8)|(std::uint32_t{b[at+2]}<<16)|(std::uint32_t{b[at+3]}<<24);
}
}

bool findTextRange(const std::uint8_t* header,std::size_t size,unsigned id,TextRange& result,unsigned minimumStride) {
    result={};
    if(!header || size<0xc) return false;
    const auto count=dword(header,0);
    if(!count || count>MaxTextRanges || size<0xc+std::size_t{count}*20) return false;
    id&=0xfff;
    for(std::uint32_t i=0;i<count;++i) {
        const auto* range=header+0xc+i*20;
        const TextRange candidate{dword(range,0),dword(range,4),dword(range,8),dword(range,12),dword(range,16)};
        if(id<candidate.first || id>candidate.last) continue;
        if(candidate.stride<minimumStride || candidate.stride>MaxTextStride) return false;
        result=candidate;return true;
    }
    return false;
}

bool textRecordOffset(const TextRange& range,unsigned id,std::uint32_t& record,unsigned minimumStride) {
    id&=0xfff;
    if(id<range.first || id>range.last || range.stride<minimumStride) return false;
    const std::uint64_t at=std::uint64_t{range.records}+std::uint64_t{id-range.first}*range.stride;
    if(at>0x100000) return false;
    record=static_cast<std::uint32_t>(at);return true;
}

ConfigChange configChange(const ConfigRecordSelection& before,const ConfigRecordSelection& after) {
    if(before.index!=after.index) return ConfigChange::Row;
    if(before.labelId==after.labelId && before.valueIndex!=after.valueIndex) return ConfigChange::Value;
    return ConfigChange::None;
}

ConfigChange configTransition(bool readyBefore,unsigned phaseBefore,
    const ConfigRecordSelection& before,const ConfigRecordSelection& after) {
    if(readyBefore) return configChange(before,after);
    return phaseBefore==ConfigEntryPhase?ConfigChange::Row:ConfigChange::None;
}

ffx2text::MenuSpeech configSpeech(ConfigChange change,const std::string& labelUtf8,const std::string& valueUtf8,const std::string& helpUtf8) {
    const auto value=ffx2text::menuLine(valueUtf8);
    std::wstring heading;
    if(change==ConfigChange::Row) heading=join({ffx2text::menuLine(labelUtf8),value},L": ");
    else if(change==ConfigChange::Value) heading=value;
    if(heading.empty()) return {};
    return {std::move(heading),ffx2text::menuLine(helpUtf8)};
}
}
