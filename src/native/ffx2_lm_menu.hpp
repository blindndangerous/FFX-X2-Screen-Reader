#pragma once
#include "events.hpp"
#include "ffx2_lists.hpp"
#include "ffx2_lm_nodes.hpp"
#include "ffx2_table_text.hpp"
#include "profile.hpp"
#include <cstring>

#if FFX2_EXPERIMENTAL_LISTS
namespace ffx::lm {
// The normal list reader owns PanelUpdate, selection tickets, Autodetail
// and F11. Never announce a table lookup outside its selection callback.
inline constexpr uint8_t ObjectCode[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57};
inline constexpr uint8_t LookupCode[]={0x55,0x8b,0xec,0xff,0x75,0x10,0x8b,0x45,0x08};

inline void messageSignature(uint8_t* bytes) {
    bytes[0]=0x8b;bytes[1]=0x0d;
    const uint32_t guestStack=static_cast<uint32_t>(address(0)+0xa498d0);
    std::memcpy(bytes+2,&guestStack,sizeof guestStack);
}

struct NativeRow {
    unsigned panel=0,cursor=0,id=0,epoch=0;
};
inline NativeRow observed; // Native owner only. No pointer escapes a callback.
inline uintptr_t panelAt(unsigned n) {return address(0)+0x16c9a00+n*0x60;}

inline void observe(Event& e) {
    if(e.parentRva!=ffx2HookId(ffx2Rva(Ffx2Only::PanelUpdate)) || !nativeGameThread() ||
       e.epoch!=generation() || !ffx2LastMission()) return;
    unsigned n=0,id=0;
    const auto caller=e.caller-address(0);
    if(caller==0x17891c || caller==0x176b1c) {
        n=caller==0x17891c?5:18;
        if(e.args[0]!=(n==5?9u:3u) || e.args[1]>0xfff) return;
        id=(e.args[0]<<12)|e.args[1];
    } else if(caller==0x178250 || caller==0x1782cc || caller==0x178683) {
        // Listen after save availability and row indirection, including
        // the disabled placeholder chosen at 0x57819e or 0x578223.
        n=caller==0x178683?17:15;
        id=read<unsigned>(ffx2NativeAddress(Ffx2Only::LmArgument));
        if(n==17 ? (id<0x900a || id>0x900c) :
           ((id<0x900e || id>0x9011) && id!=0x9047 && id!=0x905c)) return;
    } else {
        switch(caller) {
        case 0x178b49:n=4;break;
        case 0x178cc9:n=8;break;
        case 0x177ce8:n=9;break; // Mode 0 lists 0x5683a0 rows.
        case 0x177ee9:n=10;break;
        case 0x17848d:n=17;break;
        case 0x179501:n=22;break;
        default:return;
        }
        id=read<unsigned>(ffx2NativeAddress(Ffx2Only::LmArgument),~0u);
        if((id>>12)!=2 && (id>>12)!=5 && (id>>12)!=6) return;
    }
    observed={n,read<uint16_t>(panelAt(n)+8,0xffff),id,e.epoch};
}

template<size_t N> bool listen(Ffx2Only key,const uint8_t (&code)[N]) {
    uint8_t bytes[N];
    const auto site=ffx2NativeAddress(key);
    return copy(site,bytes,N) && !std::memcmp(bytes,code,N) &&
        hookAddress(site,ffx2HookId(ffx2Rva(key)),observe,nullptr);
}

struct Panel {unsigned number,callback,limit;};
inline constexpr unsigned Confirm=25,ConfirmPrompt=0x9058;
inline constexpr Panel Panels[]={
    {3,0x179890,7}, {4,0x178a40,20}, {5,0x178700,20}, {8,0x178bc0,20},
    // Panel 9 page 3 holds Remove alone as row 20.
    {9,0x176ec0,21}, {10,0x177de0,20}, {11,0x178d40,6}, {15,0x177f60,4},
    {16,0x176550,16}, {17,0x1782d0,2}, {18,0x1768e0,8},
    {19,0x179770,2}, {20,0x176cd0,4}, {22,0x1791b0,8},
    // 0x5a8636 binds this only for the 0x9058 Confirm changes? Yes/No. Its
    // count byte stays 1 while both rows are selectable, so use the limit.
    {Confirm,0x1799b0,2}
};

// Layout 8 (word +0x18) pages the list: word +0x1c rows per page, and
// 0x5ee5fb derives the page from cursor / rows. Other layouts report 0.
inline const Panel* active(uintptr_t panel,unsigned& row,unsigned& pageRows,unsigned& rows) {
    pageRows=rows=0;
    if(panel<panelAt(3) || panel>panelAt(Confirm)) return nullptr;
    for(const auto& p:Panels) {
        if(panel!=panelAt(p.number)) continue;
        uint8_t data[ffx2menu::PanelBytes];
        if(!copy(panel,data,sizeof data) || !ffx2menu::activePanel(data[4],data[5],data[6]) ||
           read<uintptr_t>(panel+0x3c)!=address(0)+p.callback) return nullptr;
        row=data[8]+256u*data[9];
        const auto count=p.number==Confirm?p.limit:data[0x1e]+256u*data[0x1f];
        if(row>=count || row>=p.limit) return nullptr;
        if(data[0x18]+256u*data[0x19]==8) {pageRows=data[0x1c]+256u*data[0x1d];rows=count;}
        return &p;
    }
    return nullptr;
}
inline const Panel* active(uintptr_t panel,unsigned& row) {
    unsigned pageRows=0,rows=0;
    return active(panel,row,pageRows,rows);
}

// The dungeon's current owner (+0x10478) lists item UIDs at +0xb4.
inline uintptr_t ownerNode(uintptr_t dungeon,uint32_t& type) {
    uint32_t id=0;
    const auto node=findNode(read<uint32_t>(dungeon+0x10478,~0u),id);
    type=(id>>12)&0xf;
    return node;
}
inline bool listed(unsigned id) {return (id>>12)==2 || (id>>12)==5 || (id>>12)==6;}
// 0x563470 accepts owner types 0 and 10 and reads slot +0xb4[row] directly;
// +0xb0 is not a bound, so holes stay in place as UID -1.
inline constexpr unsigned OwnerSlots=20;
inline unsigned inventory(uintptr_t dungeon,unsigned index) {
    uint32_t type=0,id=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || (type!=0 && type!=10) || index>=OwnerSlots) return 0;
    return findNode(read<uint32_t>(owner+0xb4+index*4,~0u),id) && listed(id)?id:0;
}
// An item box slot with UID -1 is drawn blank.
inline constexpr unsigned EmptyRow=0x10000;
// Table 0 record 0 has ID 0, so the Status player row carries a flag.
inline constexpr unsigned PlayerRow=0x20000;
inline bool emptySlot(uintptr_t dungeon,unsigned index) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || (type!=0 && type!=10) || index>=OwnerSlots) return false;
    return read<uint32_t>(owner+0xb4+index*4,0)==~0u;
}
// 0x576f00 reads the picker mode at LmDungeon +0x258 and cursor +8 before
// the panel commits it, so resolve the committed row the same way.
inline unsigned picker(unsigned row,uintptr_t dungeon,bool& known) {
    const auto mode=read<uint32_t>(ffx2NativeAddress(Ffx2Only::LmDungeon)+0x258,~0u);
    known=mode>=1 && mode<=4;
    if(mode==1) return inventory(dungeon,row);
    const auto count=read<uint16_t>(panelAt(9)+0x1e,0);
    // Mode 2 ends with Remove (0x5772ea); modes 3 and 4 end with an
    // entry from 0x603960 that has no verified owner yet.
    if(row+1==count) return mode==2?0x902c:0;
    if(!known) return 0;
    // Blank picker rows are holes in the same slots as the item box.
    if(const auto id=inventory(dungeon,row)) return id;
    return emptySlot(dungeon,row)?EmptyRow:0;
}
// 0x578d40: row 5 is Complete!, other rows read the owner's worn
// dress UIDs at +0x154. An empty slot shows (None).
inline unsigned dressSlot(unsigned row,uintptr_t dungeon) {
    if(row==5) return 0x9027;
    uint32_t type=0,id=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || type!=0 || row>5) return 0;
    const auto uid=read<uint32_t>(owner+0x154+row*4,0);
    if(uid==~0u) return 0x902a;
    return findNode(uid,id) && (id>>12)==5?id:0;
}
// 0x600f60 totals: effective word +0x34+2i plus each worn slot at +0x154,
// dress (slot 0) word +0x30+2i, slots 1-4 word +0x3c+2i, capped at 999.
inline bool effectiveStats(uintptr_t owner,std::array<std::int16_t,6>& out) {
    std::uint16_t total[6]{};uint32_t worn[5]{};
    if(!copy(owner+0x34,total,sizeof total) || !copy(owner+0x154,worn,sizeof worn)) return false;
    unsigned sum[6]{};
    for(unsigned i=0;i<6;++i) sum[i]=total[i];
    for(unsigned slot=0;slot<5;++slot) {
        uint32_t id=0;std::uint16_t bonus[6]{};
        const auto node=worn[slot]==~0u?0:findNode(worn[slot],id);
        if(!node || !copy(node+(slot?0x3c:0x30),bonus,sizeof bonus)) continue;
        for(unsigned i=0;i<6;++i) sum[i]+=bonus[i];
    }
    for(unsigned i=0;i<6;++i) out[i]=static_cast<std::int16_t>(std::min(sum[i],999u));
    return true;
}
// Worn dress (slot 0): level +0x24, HP +0x28, maximum +0x2c.
inline void wornDress(uintptr_t owner,ffx2menu::LmStatus& out) {
    uint32_t id=0;
    const auto node=findNode(read<uint32_t>(owner+0x154,~0u),id);
    std::int32_t values[3]{};
    if(!node || (id>>12)!=5 || !copy(node+0x24,values,sizeof values) || values[0]<=0 || values[2]<=0) return;
    out.dressLevel=values[0];out.dressHp=values[1];out.dressMaxHp=values[2];
    if(out.visible) out.dressBytes=captureFfx2LmText(static_cast<std::uint16_t>(id),0,out.dress.data(),static_cast<unsigned>(out.dress.size()));
}
// Overall Status draws the type 0 owner's node; 0x585840 shows EXP to next
// level as table 0x13 record (level) word +2 minus EXP total +0x8c below 99.
inline bool playerStatus(uintptr_t dungeon,ffx2menu::LmStatus& out) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    std::int32_t values[6]{};
    if(!owner || type!=0 || !copy(owner+0x10,values,sizeof values) || !effectiveStats(owner,out.stats)) return false;
    out.level=values[0];out.hp=values[1];out.maxHp=values[2];out.mp=values[3];out.maxMp=values[4];out.experience=values[5];
    std::uint16_t next=0;
    if(out.level<99 && ffx2LmRecordWord(0x13,static_cast<unsigned>(out.level),2,next))
        out.toNext=std::max<std::int32_t>(0,next-read<std::int32_t>(owner+0x8c,next));
    out.visible=out.level>0 && out.maxHp>0;
    wornDress(owner,out);
    return out.visible;
}
// The Status dress row adds its level and HP to the dress name.
inline void dressRow(uintptr_t dungeon,ffx2menu::LmStatus& out) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    if(owner && type==0) wornDress(owner,out);
}
inline unsigned message(uintptr_t table,unsigned row) {
    const auto id=read<unsigned>(address(0)+table+row*4);
    return (id>>12)==9?id:0;
}
inline unsigned selection(unsigned n,unsigned row,const Event& update,uintptr_t dungeon) {
    switch(n) {
    case 3:return message(0x946a18,row);
    case 19:return message(0x946ee0,row);
    case 20:return message(0x946ef0,row);
    case 16: {
        // 0x576620 and 0x579f85 share the ready list, independent of
        // the panel's maximum row count.
        const auto list=ffx2NativeAddress(Ffx2Only::LmDungeon)+0x318;
        const auto count=read<unsigned>(list+0x20);
        if(count>16 || row>=count) return 0;
        const auto id=read<uint16_t>(list+row*2);
        return (id>>12)==3 || (id>>12)==5 || (id>>12)==6?id:0;
    }
    case 9: {
        bool known=false;
        const auto id=picker(row,dungeon,known);
        if(known) return id;
        break;
    }
    case 11:return dressSlot(row,dungeon);
    case 4:
        // 0x578a40 passes the raw cursor to 0x563470.
        if(const auto id=inventory(dungeon,row)) return id;
        if(emptySlot(dungeon,row)) return EmptyRow;
        break;
    case Confirm:return ConfirmPrompt; // Rows are menu text 0x1092 Yes and 0x1093 No.
    case 22:
        if(row==0) return 0x903f;
        if(row==7) return 0x9040;
        if(row==1) {
            // 0x579310 splits D+10470 into table (bits 12-15) and record,
            // then draws record +4. The screen shows the player there.
            const auto who=read<unsigned>(dungeon+0x10470,~0u);
            return who<=0xafff?PlayerRow|who:0;
        }
        // Rows 2 through 6 read the worn UIDs at node +0x154 (0x579484).
        if(row>=2 && row<=6) return dressSlot(row-2,dungeon);
        break;
    }
    // A qualified selector can resolve the new ID before committing +8.
    // Accept either endpoint of this update, never an intermediate cursor.
    if(observed.panel!=n || observed.epoch!=update.epoch) return 0;
    const auto entryRow=static_cast<unsigned>(update.before[0]);
    return observed.cursor==row || (entryRow!=0xffff && observed.cursor==entryRow)?observed.id:0;
}
}
#endif
