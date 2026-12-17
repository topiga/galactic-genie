// SPDX-License-Identifier: GPL-3.0-or-later
#include "ai_budget_trace.h"
#include <cassert>
#include <iterator>

namespace fs=std::filesystem;

int main() {
    try {
        FixedAiBudgetClock invalid(0);
        assert(false && "A zero rate cannot advance the clock");
    } catch(const std::invalid_argument &) {}
    for(uint32_t rate:{1u,32u,64u,4096u}) {
        FixedAiBudgetClock first(rate),second(rate);
        for(uint32_t tick=0;tick<5;++tick) {
            for(uint32_t i=0;i<rate;++i) {
                const auto now=first.read();
                assert(now==tick);
            }
        }
        assert(first.reads()==5*rate);
        assert(second.reads()==0);
        assert(second.read()==0);
    }
    try {
        FixedAiBudgetClock invalid(32,32);
        assert(false && "A phase must be smaller than one millisecond");
    } catch(const std::invalid_argument &) {}
    for(uint32_t phase=0;phase<32;++phase) {
        FixedAiBudgetClock shifted(32,phase);
        assert(shifted.reads()==0);
        for(uint32_t i=0;i<96;++i) {
            const auto time=shifted.read();
            assert(time==(i+phase)/32 && shifted.reads()==i+1);
        }
    }
    fs::path dir;
    for(unsigned i=0;;++i) {
        dir=fs::temp_directory_path()/("gg-clock-test-"+std::to_string(i));
        if(fs::create_directory(dir)) break;
    }
    const auto path=(dir/"clock").string();
    auto contents=[&] {
        std::ifstream input(path);
        return std::string(std::istreambuf_iterator<char>(input),{});
    };
    auto verify=[&](uint32_t seed,uint32_t expected) {
        AiBudgetTrace replay(path.c_str(),seed,false);
        const auto actual=replay.read();
        assert(actual==expected);
        replay.finish();
    };
    std::ofstream(path)<<"last good";
    {
        AiBudgetTrace abandoned(path.c_str(),1,true);
        abandoned.read();
        assert(contents()=="last good");
    }
    assert(contents()=="last good");
    {
        AiBudgetTrace left(path.c_str(),2,true),right(path.c_str(),3,true);
        auto l=left.read(),r=right.read();
        right.finish();
        verify(3,r);
        left.finish();
        verify(2,l);
    }
    for(const char *ending:{"\n","\r\n"}) {
        std::ofstream(path,std::ios::binary)<<"GG_AI_CLOCK_V1 1"<<ending<<"9 1"<<ending<<"END"<<ending;
        verify(1,9);
    }
    // Reject partial writes, mismatched seeds, overflow and unused reads.
    for(const char *text:{"GG_AI_CLOCK_V1 2\r\n9 1\r\nEND\r\n", "GG_AI_CLOCK_V1 1\r\r\n9 1\nEND\n",
                          "GG_AI_CLOCK_V1 1\n9 1\n", "GG_AI_CLOCK_V1 2\n9 1\nEND\n",
                          "GG_AI_CLOCK_V1 1\n4294967296 1\nEND\n", "GG_AI_CLOCK_V1 1\n9 0\nEND\n",
                          "GG_AI_CLOCK_V1 1\n9 2\nEND\n", "GG_AI_CLOCK_V1 1\n9 1\nEND junk\n"}) {
        std::ofstream(path,std::ios::binary)<<text;
        try {
            AiBudgetTrace replay(path.c_str(),1,false);
            replay.read();
            replay.finish();
            assert(false && "Invalid trace accepted");
        } catch(const std::runtime_error &) {}
    }
    fs::remove(path);
    {
        AiBudgetTrace blocked(path.c_str(),4,true);
        blocked.read();
        fs::create_directory(path);
        try {
            blocked.finish();
            assert(false && "Publishing onto a directory must fail");
        } catch(const fs::filesystem_error &) {}
        assert(fs::is_directory(path));
    }
    fs::remove(path);
    assert(fs::is_empty(dir));
    fs::remove(dir);
}
