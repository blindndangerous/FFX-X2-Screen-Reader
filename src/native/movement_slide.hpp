#pragma once
#include "events.hpp"
#include "profile.hpp"

namespace ffx::nav {
struct SlideEdge {
    using Vertex=std::array<int16_t,3>;
    Vertex a{},b{};
    bool known() const {return a!=b;}
    bool same(const SlideEdge& other) const {
        return (a==other.a && b==other.b) || (a==other.b && b==other.a);
    }
};

// Up to four refusals per map move. An actor push can cause a second
// pass. Remember both sides of a corner independently of retry order.
struct SlideContacts {
    std::array<SlideEdge,8> edges{};
    unsigned hits=0;

    bool contains(const SlideEdge& edge) const {
        for(unsigned i=0;i<hits;++i) if(edges[i].same(edge)) return true;
        return false;
    }
    bool known() const {
        for(unsigned i=0;i<hits;++i) if(edges[i].known()) return true;
        return false;
    }
    const SlideEdge* newEdge(const SlideContacts& previous) const {
        for(unsigned i=0;i<hits;++i)
            if(edges[i].known() && !previous.contains(edges[i])) return &edges[i];
        return nullptr;
    }
};

// Only the movement owner uses this scratch space. The game overwrites
// the two pointers on any actor's next refusal, even within the same pass.
struct SlideCapture {
    uintptr_t player=0;
    SlideContacts contacts{};

    void enter(const Event& e) {
        if(!player || e.parentRva!=0x43d3b0 || e.args[0]!=player+0x3c ||
            contacts.hits>=contacts.edges.size()) return;
        auto& edge=contacts.edges[contacts.hits++];
        uintptr_t vertices[2]{};
        if(!copy(address(slide_rva::VertexPointers),vertices,sizeof(vertices)) ||
            !copy(vertices[0],edge.a.data(),sizeof(edge.a)) ||
            !copy(vertices[1],edge.b.data(),sizeof(edge.b))) edge={};
    }
};
}
