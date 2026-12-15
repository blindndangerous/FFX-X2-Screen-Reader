#include "ffx2_nav_names.hpp"
#include "ffx2_nav.hpp"
#include "ffx2_celsius_lift.hpp"
#include "ffx2_table_text.hpp"
#include "ffx2_top_menu.hpp"
#include <algorithm>
#include <cstring>

namespace ffx::x2nav {
namespace {
bool personModel(const Target& t) {return t.modelKey[0]=='c' || t.modelKey[0]=='n';}

#if FFX2_EXPERIMENTAL_NAVIGATION
// These Talk entries open the prop and award the corresponding takara record.
// Match the script local, never the display slot. Contents remain unrevealed.
bool treasureChest(const Target& t) {
    if(t.kind!=1 || t.entry!=2) return false;
    if(t.local>=18 && t.local<=23 && std::strcmp(t.modelKey,"f002")==0)
        return scriptIs(t,"mtgz1200",96297,107);
    if(t.local<15 || t.local>18 || std::strcmp(t.modelKey,"f006")!=0) return false;
    const auto* script=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
    return script && script->area==213;
}
// In both Cabin scripts the merchant opens a debt panel before speaking.
// The later counter dialogue has a joint heading, "Barkeep & Darling".
const wchar_t* cabinSpeaker(const Target& t) {
    if(t.kind!=1 || t.modelKey[0]!='n' || t.party>=0 || t.speaker || t.shop) return nullptr;
    const auto* script=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
    if(!script || script->area!=212) return nullptr;
    if(t.local==8 && t.entry==2 && std::strcmp(t.modelKey,"n149")==0) return L"O\u2019aka";
    if(t.local==6 && t.entry==21 && std::strcmp(t.modelKey,"n166")==0) return L"Barkeep";
    return nullptr;
}
#endif

// 0x326610 selects a primary field message using an eight-byte table entry.
// This build's language selector (0x20c660) returns zero. Copy only the title
// before the first line break. Never turn the contents of a conversation into a name.
void captureHeading(Target& t,unsigned id) {
    const auto table=read<uintptr_t>(fieldAddress(Ffx2Only::FieldController)+0x34);
    if(!table || table>UINTPTR_MAX-0x40000) return;
    const auto offset=[](uint32_t v){return (v&0xffffu)|((v>>4)&0x30000u);};
    const auto first=offset(read<uint32_t>(table));
    if(first%8 || id>=first/8) return;
    const auto at=offset(read<uint32_t>(table+id*8));
    if(at<first) return;
    const auto source=table+at;
    if(source>UINTPTR_MAX-t.label.size()) return;
    uint8_t head[3]{};
    if(!copy(source,head,sizeof head)) return;
#if FFX2_EXPERIMENTAL_NAVIGATION
    // Celsius also uses 09 30 before a single dictionary heading. Do not
    // skip an empty speaker line or look for a name in the message body.
    if(head[0]==9 && head[1]==0x30 && head[2]==0x19 && personModel(t) &&
       !copy(source+2,head,sizeof head)) return;
#endif
    // A dictionary token occupying the entire speaker line. The three
    // playable leads can answer an NPC and need an independent party ID.
    if(head[0]==0x13 && head[1]>=0x33 && head[1]<=0x46 && head[2]==3 && personModel(t)) {
        t.labelBytes=captureFfx2CharacterName(head[1]-0x30u,t.label.data(),static_cast<unsigned>(t.label.size()));
        t.speaker=true;
        return;
    }
    if((head[0]==0x19 || head[0]==0x24) && head[1]>=0x30 && head[2]==3) {
        const unsigned index=head[1]-0x30u+(head[0]==0x24?0xcfu:0u);
        t.labelBytes=captureFfx2BankText(0x18,index,t.label.data(),static_cast<unsigned>(t.label.size()));
        t.speaker=true;
        return;
    }
    // 0x39ba32 measures the prefix ending at 03 for the Subtitle Names
    // display. A page without that separator supplies no literal identity.
    for(unsigned i=0;i<t.label.size();++i) {
        uint8_t c=0;
        if(!copy(source+i,&c,1)) return;
        if(c==3) {t.label[i]=0;t.labelBytes=i+1;t.speaker=true;return;}
        if(c<0x30) return;
        t.label[i]=c;
    }
}

unsigned word(const uint8_t* p) {return p[0]|(unsigned{p[1]}<<8);}
// ATEL opcodes from 0x80 carry a two-byte operand.
unsigned step(uint8_t op) {return op>=0x80?3:1;}
bool literalCall(const uint8_t* p,unsigned function) {
    return (p[0]==0xae || p[0]==0xad) && (p[3]==0xae || p[3]==0xad) && p[6]==0xd8 && word(p+7)==function;
}
bool literal(const Target& t,const uint8_t* p,unsigned& value) {
    value=word(p+1);
    if(p[0]==0xae) return true;
    if(p[0]!=0xad) return false;
    const auto pool=read<unsigned>(t.header+0x18);
    if(value>=read<uint16_t>(t.header+4) || !pool || pool>0x800000-4*(value+1) ||
       t.chunk>UINTPTR_MAX-pool-4*(value+1)) return false;
    return copy(t.chunk+pool+4*value,&value,4);
}
// Resolve only the observed literal priority/local/entry request prefix.
// Offsets are relative to the same script allocation, never another live worker.
bool delegatedTalk(Target& context,const uint8_t* bytes,unsigned size,uintptr_t& code,unsigned& length) {
    unsigned priority=0,local=0,entry=0;
    if(size<10 || bytes[9]!=0x36 || !literal(context,bytes,priority) || priority!=1 ||
       !literal(context,bytes+3,local) || !literal(context,bytes+6,entry) ||
       local>=context.scriptWorkers || local>=500 || context.chunk>UINTPTR_MAX-0x800000) return false;
    const auto offset=read<unsigned>(context.chunk+0x38+4*local,0x800000);
    if(offset<0x38 || offset>0x800000-0x24) return false;
    const auto header=context.chunk+offset;
    if(entry>=read<uint16_t>(header+8)) return false;
    const auto entries=read<unsigned>(header+0x20),base=read<unsigned>(context.chunk+0x30);
    const auto total=read<unsigned>(context.chunk);
    if(!entries || entries>0x800000-4*(entry+1) || !base || base>=0x800000 ||
       !total || total>0x800000-base) return false;
    const auto pc=read<unsigned>(context.chunk+entries+4*entry,total);
    if(pc>=total) return false;
    context.header=header;context.local=local;context.entry=entry;
    code=context.chunk+base+pc;length=total-pc;return true;
}
// The first window set in the entry's own instruction order names the
// speaker of the first line the player sees. It counts only when the same
// window is opened afterwards, before the entry's first return.
bool captureFirstHeading(Target& t,const Target& context,const uint8_t* bytes,unsigned size,
                         std::pair<unsigned,unsigned>* visited,unsigned depth,unsigned& budget) {
    // Prefer the entry's own first opened window, even when a helper call precedes it.
    for(unsigned i=0;i+9<=size && bytes[i]!=0x3c;i+=step(bytes[i])) {
        if(!literalCall(bytes+i,0x64)) continue;
        unsigned slot=0,message=0;
        if(!literal(context,bytes+i,slot) || slot>=8 || !literal(context,bytes+i+3,message)) return false;
        for(unsigned j=i+9;j+9<=size && bytes[j]!=0x3c;j+=step(bytes[j])) {
            unsigned opened=0,argument=0;
            if(literalCall(bytes+j,0x6a) && literal(context,bytes+j,opened) && opened==slot &&
               literal(context,bytes+j+3,argument)) {captureHeading(t,message);return true;}
        }
        return false;
    }
    if(depth==4) return false;
    // Opcode 0x36 is a subroutine call, so its literal pushes may follow a prologue.
    // A shared work budget also bounds sibling calls, not just recursion depth.
    for(unsigned i=0;i+10<=size && bytes[i]!=0x3c && budget;i+=step(bytes[i])) {
        if(bytes[i+9]!=0x36) continue;
        Target next=context;uintptr_t code=0;unsigned remaining=0;
        if(!delegatedTalk(next,bytes+i,size-i,code,remaining)) continue;
        const auto key=std::make_pair(next.local,next.entry);
        if(std::find(visited,visited+depth+1,key)!=visited+depth+1) continue;
        visited[depth+1]=key;--budget;
        uint8_t delegated[512];
        const auto length=std::min(remaining,static_cast<unsigned>(sizeof delegated));
        if(copy(code,delegated,length) && captureFirstHeading(t,next,delegated,length,visited,depth+1,budget)) return true;
    }
    return false;
}
void captureDirectTalk(Target& t,uintptr_t code,unsigned length) {
    // Inspect a fixed prefix of the selected entry. Heading capture follows only
    // bounded literal handoffs. A shop request counts only before any jump,
    // computed operand or unrelated call.
    uint8_t bytes[512];
    const auto size=std::min(length,static_cast<unsigned>(sizeof bytes));
    if(!copy(code,bytes,size)) return;
    std::pair<unsigned,unsigned> visited[5]{{t.local,t.entry}};
    unsigned budget=16;
    captureFirstHeading(t,t,bytes,size,visited,0,budget);
    unsigned args[6]{},argc=0,slot=8;
    for(unsigned i=0;i+3<=size;i+=3) {
        const auto op=bytes[i];
        const unsigned value=word(bytes+i+1);
        if(op==0xae || op==0xad) {
            if(argc==_countof(args)) return;
            unsigned argument=0;
            if(!literal(t,bytes+i,argument)) return;
            args[argc++]=argument;
            continue;
        }
        if((op==0xd8 || op==0xb5) && value==0x401d && argc==1 && slot==8) {
            // 0x365b11 strips the two high flags. 0x3645ea splits the low
            // argument from the module selector; 0x36563d selects the shop.
            t.shop=(args[0]&0x3fff0000)==0x20000;
            return;
        }
        if(op!=0xd8) return;
        if(value==0x64 && argc==2 && args[0]<8 && slot==8) slot=args[0];
        else if(!((value==0x65 && argc==4) || ((value==0x66 || value==0x9d) && argc==2)) || args[0]>=8) return;
        argc=0;
    }
}
std::wstring decoded(const Target& t,const ffx2text::Charset& charset) {
    if(t.labelBytes<2 || t.labelBytes>t.label.size() || t.label[t.labelBytes-1]) return {};
    for(unsigned i=0;i+1<t.labelBytes;++i)
        if(t.label[i]<0x30 || t.label[i]-0x30u>=charset.glyphs.size()) return {};
    return ffx2menu::wideFromUtf8(ffx2text::decode(t.label.data(),t.labelBytes,charset));
}
}

void captureTalkName(Target& t,uintptr_t code,unsigned length) {
    captureDirectTalk(t,code,length);
    if(!personModel(t)) return;
    // 0x319b18 sets the worker's party ID. 0x32d290 mirrors it on its
    // bound actor at +0x198. The SET display at 0x3386c0 identifies 0..2.
    const int party=read<int>(t.record+0x40,-1);
    if(party<0 || party>2 || read<int>(t.actor+0x198,-1)!=party) return;
    t.party=party;
    t.labelBytes=captureFfx2CharacterName(party,t.label.data(),static_cast<unsigned>(t.label.size()));
}

void nameTalkEntity(const Target& t,const ffx2text::Charset& charset,Entity& e) {
    // The bound f001 actor opens the game's Save Sphere Tutorial. As in FFX,
    // the verified sphere model supplies the service name and category even
    // when its first message line contains controls rather than a speaker.
    if(t.kind==1 && std::strcmp(t.modelKey,"f001")==0) {
        e.category=L"Save Sphere";e.name=L"Save Sphere";return;
    }
#if FFX2_EXPERIMENTAL_NAVIGATION
    if(treasureChest(t)) {
        e.category=L"Treasure Chest";e.name=L"Treasure Chest";return;
    }
    if(const auto* name=cabinSpeaker(t)) {
        e.category=L"NPC";e.name=name;return;
    }
#endif
    const bool person=personModel(t);
    auto label=decoded(t,charset);
    const wchar_t* kind=person?L"Person":L"Object";
    e.category=person?L"NPC":kind;
    if(t.shop || (!person && label==L"Shop")) kind=L"Shop";
    else if(!person && (label==L"Save Sphere" || label==L"Save sphere")) kind=L"Save Sphere";
    else if(!person && (label==L"Treasure Chest" || label==L"Treasure chest")) kind=L"Treasure Chest";
    if(!person || t.shop) e.category=kind;
    const bool modelKey=std::equal(label.begin(),label.end(),t.modelKey,t.modelKey+std::strlen(t.modelKey));
    if(person && !modelKey && (t.party>=0 || t.speaker) && label.find_first_not_of(L" ?")!=label.npos)
        e.name=std::move(label);
    else e.name=std::wstring(kind)+L" "+std::to_wstring(t.worker+1);
}
}
