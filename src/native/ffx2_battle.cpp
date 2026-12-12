#include "ffx2_battle.hpp"
#include "ffx2_text.hpp"
#include "events.hpp"

namespace ffx::ffx2battle {
unsigned targetIndices(std::uint32_t mask,std::array<unsigned,MaxTargets>& indices) {
    unsigned count=0;
    for(unsigned i=0;i<CharacterSlots && count<indices.size();++i)
        if(mask&(1u<<i)) indices[count++]=i;
    return count;
}

std::wstring commandSpeech(const std::string& actor,const std::string& name,const std::string& help) {
    const auto who=ffx2text::menuLine(actor),command=ffx2text::menuLine(name),line=ffx2text::menuLine(help);
    if(command.empty()) return who;
    return join({who,command,line},L". ");
}

std::wstring targetSpeech(const std::vector<TargetText>& targets) {
    std::vector<std::wstring> parts;
    for(const auto& t:targets) {
        auto one=ffx2text::menuLine(t.name);
        if(one.empty()) continue;
        if(t.ally) one+=L", HP "+std::to_wstring(t.hp)+L" of "+std::to_wstring(t.maxHp);
        parts.push_back(one);
    }
    return ffx::join(parts,L", ");
}
}
