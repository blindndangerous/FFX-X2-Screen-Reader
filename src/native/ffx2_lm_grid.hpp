#pragma once
#include "nav_browser.hpp"
#include "nav_categories.hpp"
#include <array>
#include <cstdint>
#include <cstdlib>

namespace ffx::lm {
inline constexpr unsigned MapWidth=64,SlotCount=128;
struct MapObject {
    int16_t x,y,z;
    uint16_t id;
    int16_t angle;
    uint8_t mapOn;
};
static_assert(offsetof(MapObject,id)==6 && offsetof(MapObject,angle)==8);

// These enums are normalized observations, never the game's raw tile or
// direction bytes. A zero-initialized grid has no reveal or facing evidence.
enum class Tile : uint8_t {Unknown,Wall,Floor};
enum class Facing : uint8_t {Unknown,PlusX,MinusX,PlusZ,MinusZ,PlusXPlusZ,PlusXMinusZ,MinusXPlusZ,MinusXMinusZ};
// The position writer stores a signed word at slot +0x28. The attack
// calculation indexes the X and Z deltas with it (0x56e94b..0x56ea5a).
inline Facing rotation(int16_t raw) {
    constexpr Facing directions[]={Facing::MinusZ,Facing::PlusXMinusZ,Facing::PlusX,Facing::PlusXPlusZ,
        Facing::PlusZ,Facing::MinusXPlusZ,Facing::MinusX,Facing::MinusXMinusZ};
    return raw>=0 && unsigned(raw)<std::size(directions)?directions[raw]:Facing::Unknown;
}
struct Grid {
    MapObject slots[SlotCount];
    // Player discovery uses bit X in row Z (0x5de600, 0x59e2c0).
    // The byte grid at dungeon +0x50e0 is transient targeting range.
    uint64_t explored[MapWidth];
    // Adjacent terrain in X/Z offset order shared with Neighbors.
    std::array<Tile,8> tiles{};
    Facing facing=Facing::Unknown;
};

inline bool onGrid(int x,int z) {return x>=0 && unsigned(x)<MapWidth && z>=0 && unsigned(z)<MapWidth;}
inline bool onGrid(const MapObject& obj) {return onGrid(obj.x,obj.z);}
inline bool discovered(const Grid& grid,int x,int z) {
    return onGrid(x,z) && (grid.explored[z]&(uint64_t{1}<<x));
}
inline Point point(const MapObject& obj) {return {double(obj.x),0,double(obj.z)};}
inline bool hasPlayer(const Grid& grid) {return grid.slots[0].id<=2 && onGrid(grid.slots[0]);}
// These two map IDs are interpreted by the object-underfoot callbacks
// (0x5785ee, 0x58784f). Table 8 itself would give a floor name.
inline uint16_t labelId(uint16_t id) {
    if(id==0x8001) return 0x900a;
    if(id==0x8002) return 0x900b;
    return id;
}
// P3.1 step 4 must prove that discovery and map-on exclude concealed traps.
inline constexpr bool TrapRevealVerified=false;
inline unsigned category(const MapObject& object) {
    // 0x5e13e0..0x5e15df suppresses map-off slots before drawing a
    // generic trap icon or an exit. No evidence for a visible trap subtype.
    if(object.mapOn!=1 || object.y>=int(MapWidth)) return 0;
    // 0x5e15df draws, and 0x5b03f9 acts on, every visible type 8 as an exit.
    switch(object.id>>12) {
    case 8:return 1;
    case 1:return 5;
    case 2:case 5:case 6:return 6;
    case 7:return TrapRevealVerified?6:0;
    default:return 0;
    }
}

// Worker only. The shared browser handles distance ordering, ties, selection
// continuity, category cycling and the delayed name of the selected object.
inline std::vector<Entity> destinations(const Grid& grid,unsigned& withheld) {
    std::vector<Entity> rows;
    withheld=0;
    if(!hasPlayer(grid)) return rows;
    const auto player=point(grid.slots[0]);
    for(unsigned i=1;i<SlotCount;++i) {
        const auto& object=grid.slots[i];
        if(!discovered(grid,object.x,object.z)) continue;
        const auto kind=category(object);
        if(!kind) {
            const auto type=object.id>>12;
            if(object.mapOn==1 && (type==7 || type==10)) ++withheld;
            continue;
        }
        Entity e;e.worker=i;e.id=object.id;e.category=nav::catalogCategoryName(kind);
        e.position=point(object);e.distance=distanceXZ(player,e.position);
        rows.push_back(std::move(e));
    }
    return rows;
}

struct Offset {int x,z;const wchar_t* label;};
inline constexpr Offset Neighbors[]={
    {1,-1,L"X plus 1, Z minus 1"}, {1,0,L"X plus 1"}, {1,1,L"X plus 1, Z plus 1"},
    {0,1,L"Z plus 1"}, {-1,1,L"X minus 1, Z plus 1"}, {-1,0,L"X minus 1"},
    {-1,-1,L"X minus 1, Z minus 1"}, {0,-1,L"Z minus 1"}
};
// Terrain at dungeon +0xe0, one byte per cell at X * 64 + Z: 0x20 is solid,
// 0x23 a room cell (flood reveal 0x5ddf10), 0x2a a corridor cell (carve
// writer 0x5d3c3d). No game code tests another value.
inline Tile terrain(uint8_t raw) {
    if(raw==0x20) return Tile::Wall;
    return raw==0x23 || raw==0x2a?Tile::Floor:Tile::Unknown;
}
inline std::wstring tileText(const Grid& grid,unsigned index) {
    if(index>=std::size(Neighbors)) return {};
    const auto x=grid.slots[0].x+Neighbors[index].x,z=grid.slots[0].z+Neighbors[index].z;
    if(!onGrid(x,z)) return L"boundary";
    // A wall beside the player is on screen even before discovery.
    if(grid.tiles[index]==Tile::Wall) return L"wall";
    if(!discovered(grid,x,z)) return L"unknown";
    std::wstring text;
    if(grid.tiles[index]==Tile::Floor) text=L"floor";
    for(unsigned i=1;i<SlotCount;++i) {
        const auto& object=grid.slots[i];
        if(object.x!=x || object.z!=z) continue;
        const auto kind=category(object);
        if(!kind) continue;
        if(!text.empty()) text+=L", ";
        text+=object.id==0x8001?L"elevator":object.id==0x8002?L"teleporter":kind==1?L"exit":
            kind==5?L"enemy":(object.id>>12)==7?L"trap":L"object";
    }
    return text.empty()?L"explored":text;
}
// Moves (diagonals count as one) and offset in the position review's axis words.
inline std::wstring offset(const MapObject& from,const MapObject& to) {
    const int dx=to.x-from.x,dz=to.z-from.z;
    const int steps=std::max(std::abs(dx),std::abs(dz));
    if(!steps) return L"here";
    auto axis=[](const wchar_t* name,int d) {
        return std::wstring(name)+(d>0?L" plus ":L" minus ")+std::to_wstring(std::abs(d));
    };
    auto text=std::to_wstring(steps)+(steps==1?L" step, ":L" steps, ");
    if(dx) text+=axis(L"X",dx);
    if(dx && dz) text+=L", ";
    if(dz) text+=axis(L"Z",dz);
    return text;
}
inline std::wstring position(const Grid& grid,bool adjacent) {
    if(!hasPlayer(grid)) return {};
    const auto& player=grid.slots[0];
    auto line=L"X "+std::to_wstring(player.x)+L", Z "+std::to_wstring(player.z);
    constexpr const wchar_t* directions[]={L"",L"X plus",L"X minus",L"Z plus",L"Z minus",
        L"X plus Z plus",L"X plus Z minus",L"X minus Z plus",L"X minus Z minus"};
    const auto facing=static_cast<unsigned>(grid.facing);
    if(facing && facing<std::size(directions)) {line+=L", facing ";line+=directions[facing];}
    if(adjacent) for(unsigned i=0;i<std::size(Neighbors);++i) {
        line+=L". ";
        if(grid.facing==rotation(static_cast<int16_t>((i+1)%8))) line+=L"Ahead, ";
        line+=Neighbors[i].label;line+=L": ";line+=tileText(grid,i);
    }
    return line;
}
}
