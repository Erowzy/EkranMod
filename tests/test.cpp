#include "fake.hpp"
#include <cassert>
#include <iostream>

using namespace ekran;
using tests::Fake;
const vector<wstring> both{L"a",L"b"};
int main() {
    assert(game.width==1440 && game.height==1080 && game.saturation==150);
    assert(reset.width==1920 && reset.height==1080 && reset.saturation==100);
    {
        Fake f; Switch tx(f);
        assert(tx.apply({L"b"},game).empty() && tx.pending());
        assert(f.list[1].matches(game) && f.list[1].mode.hz==75 && f.list[0].matches(reset));
        assert(!tx.apply(both,reset).empty());
        tx.keep();
        assert(tx.apply({L"b"},reset).empty());
        assert(f.list[1].matches(reset));
        tx.keep();
    }
    {
        Fake f; Switch tx(f);
        f.list[1].mode={2560,1440,170};
        f.list[1].color.value=112;
        assert(tx.apply(both,game).empty() && tx.pending());
        assert(f.list[0].matches(game) && f.list[1].matches(game));
        assert(tx.rollback() && !tx.pending());
        assert(f.list[0].matches(reset) && f.list[1].color.value==112);
        assert((f.list[1].mode==Mode{2560,1440,170}));
    }
    {
        Fake f; Switch tx(f);
        f.list[0].color.value=144;
        assert(tx.apply({L"a"},reset).empty() && !tx.pending());
        assert(f.list[0].matches(reset) && f.writes==1);
        assert(tx.apply(both,reset).empty() && f.writes==1);
    }
    for(int problem=0;problem<6;++problem) {
        Fake f; Switch tx(f);
        if (problem==0) f.noMode=L"b";
        if (problem==1) f.failTest=L"b";
        if (problem==2) f.list[1].color.error=L"ADLX";
        if (problem==3) f.list[1].color.high=149;
        if (problem==4) f.list[1].color.step=20;
        if (problem==5) f.list.pop_back();
        assert(!tx.apply(both,game).empty());
        assert(f.writes==0 && !tx.pending());
    }
    for(int problem=0;problem<3;++problem) {
        Fake f; Switch tx(f);
        f.list[0].color.value=91;
        if (problem==0) f.failMode=L"b";
        if (problem==1) f.failColor=L"b";
        if (problem==2) f.ignoreColor=L"b";
        auto error=tx.apply(both,game);
        assert(!error.empty() && !tx.pending());
        assert(f.list[0].mode.matches(reset) && f.list[0].color.value==91 && f.list[1].matches(reset));
    }
    {
        Fake f; Switch tx(f);
        f.loseDevice=L"b";
        assert(tx.apply(both,game).find(L"doğrulanamadı")!=wstring::npos);
        assert(f.list[0].matches(reset) && f.list[1].color.value==100);
    }
    {
        Fake f; Switch tx(f);
        f.reverseOrder=true;
        assert(tx.apply({L"b"},game).empty());
        assert(findScreen(f.list,L"b")->matches(game));
        assert(findScreen(f.list,L"a")->matches(reset));
        assert(tx.rollback());
    }
    {
        Mode m{1920,1080,120};
        vector<Mode> choices{{1440,1080,120,32,true},{1440,1080,120,16},{1440,1080,144},{1440,1080,96}};
        assert(chooseMode(m,game,choices)->hz==96);
        choices.push_back({1440,1080,120});
        assert(chooseMode(m,game,choices)->hz==120);
        assert(!chooseMode(m,game,{}));
    }
    {
        Fake f; Switch tx(f);
        Profile p{L"Film",1920,1080,0,60};
        assert(tx.apply(both,p).empty() && tx.pending());
        for (auto& s:f.list) assert(s.matches(p) && s.mode.hz==60);
        assert(tx.rollback() && f.list[0].mode.hz==144 && f.list[1].mode.hz==75);
        p.hz=165;
        assert(!tx.apply(both,p).empty() && !tx.pending());
    }
    std::cout<<"All profile, monitor, failure and rollback tests passed.\n";
}
