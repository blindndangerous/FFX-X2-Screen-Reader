#include "ffx2_battle.hpp"
#include "ffx2_config.hpp"

namespace ffx::ffx2battle {
unsigned targetIndices(std::uint32_t mask,std::array<unsigned,MaxTargets>& indices) {
    unsigned count=0;
    for(unsigned i=0;i<CharacterSlots && count<indices.size();++i)
        if(mask&(1u<<i)) indices[count++]=i;
    return count;
}

std::wstring commandSpeech(const std::string& actor,const std::string& name,const std::string& help) {
    const auto who=ffx2menu::menuLine(actor),command=ffx2menu::menuLine(name),line=ffx2menu::menuLine(help);
    if(command.empty()) return who;
    std::wstring speech=who.empty()?command:who+L". "+command;
    if(!line.empty()) speech+=L". "+line;
    return speech;
}

std::wstring targetSpeech(const std::vector<TargetText>& targets) {
    std::wstring speech;
    for(const auto& t:targets) {
        auto one=ffx2menu::menuLine(t.name);
        if(one.empty()) continue;
        if(t.ally) one+=L", HP "+std::to_wstring(t.hp)+L" of "+std::to_wstring(t.maxHp);
        if(!speech.empty()) speech+=L", ";
        speech+=one;
    }
    return speech;
}
}
