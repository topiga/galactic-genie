// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/tech_tree.h"
#include <cassert>

using namespace swgb;
using namespace swgb::dat;

static std::vector<uint8_t> fixture(bool wide,int links=1) {
    std::vector<uint8_t> bytes;
    const auto put=[&](uint32_t n,int size=4) {
        while(size--) { bytes.push_back(uint8_t(n)); n>>=8; }
    };
    put(1,1); put(1,1); put(wide?256:1,wide?2:1); put(1,1); put(7);
    const auto row=[&](int id,int kind) {
        put(id); put(2,1);
        if(kind>=2) put(42);
        if(kind!=2) {
            for(int child:{42,77,92}) { put(1,1);put(child); }
        }
        put(links);
        put(123); bytes.resize(bytes.size()+19*4);
        put(3); bytes.resize(bytes.size()+19*4);
        if(kind==2) {
            put(12);put(1,1);put(78);
            put(1);put(236);put(3);put(-1);
            return;
        }
        if(kind==3) put(32);
        const int trailing[]={46,19,0,8};
        bytes.resize(bytes.size()+trailing[kind]);
    };
    row(1,0); row(42,1);
    for(int i=0;i<(wide?256:1);++i) row(77+i,2);
    row(92,3);
    return bytes;
}

int main() {
    TechTree graph;
    for(bool wide:{false,true}) {
        auto bytes=fixture(wide);
        assert(readTechTree(ByteReader(bytes),graph));
        assert(graph.unitGroups==7 && graph.ages.at(0).buildings.at(0)==42);
        assert(graph.buildings.at(0).units.at(0)==77 && graph.buildings.at(0).research.at(0)==92);
        assert(graph.units.size()==(wide?256:1) && graph.units.back().units.at(0)==78);
        assert(graph.units.front().group==12 && graph.research.front().group==32);
        assert(graph.units.back().upgradeTech==236 && graph.buildings.front().upgradeTech==-1);
        assert(graph.units.front().location==42 && graph.research.at(0).id==92);
        const auto &link=graph.research.at(0).links.at(0);
        assert(link.id==123 && link.kind==3);
        bytes.push_back(1);
        assert(!readTechTree(ByteReader(bytes),graph));
        bytes.resize(bytes.size()-2);
        assert(!readTechTree(ByteReader(bytes),graph));
        assert(!readTechTree(ByteReader(fixture(wide,21)),graph));
        assert(graph.research.at(0).id==92);
    }
}
