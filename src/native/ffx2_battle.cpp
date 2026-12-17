#include "ffx2_battle.hpp"
#include "ffx2_lists.hpp"
#include "events.hpp"
#include "vitals_text.hpp"

namespace ffx::ffx2battle {
unsigned targetIndices(std::uint32_t mask,std::array<unsigned,MaxTargets>& indices) {
    unsigned count=0;
    for(unsigned i=0;i<CharacterSlots && count<indices.size();++i)
        if(mask&(1u<<i)) indices[count++]=i;
    return count;
}

int ItemStock::available() const {
    if(!item) return -1;
    for(size_t i=0;i<ids.size();++i)
        if(ids[i]==item && counts[i]) return counts[i]-(reserved==item?1:0);
    return 0;
}

ffx2text::MenuSpeech commandSpeech(const std::string& actor,const std::string& name,const std::string& help,int quantity) {
    auto command=ffx2menu::listSpeech(name,quantity>=0,quantity>=0?static_cast<unsigned>(quantity):0,help);
    command.headline=join({ffx2text::menuLine(actor),command.headline},L". ");
    return command;
}

std::wstring targetSpeech(const std::vector<TargetText>& targets) {
    std::vector<std::wstring> parts;
    for(const auto& t:targets) {
        auto one=ffx2text::menuLine(t.name);
        if(one.empty()) continue;
        parts.push_back(battleTargetText(one,t.hp,t.maxHp,t.ally?1:0));
    }
    return ffx::join(parts,L", ");
}
}
