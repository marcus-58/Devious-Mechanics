#include "../native/EscapeMinigame.h"
#include "../native/WearablePick.h"
#include <cassert>
#include <cstdio>
#include <utility>

using namespace bss::escape;
// These are independent expectations for the external message order, calls,
// HUD values and saved effort words. Changing an ordinal requires review.
using bss::Effort;
static_assert(bss::menu::escapeChoice(0)==bss::menu::Struggle && bss::menu::Struggle==2);
static_assert(bss::menu::escapeChoice(1)==bss::menu::Pick && bss::menu::Pick==1);
static_assert(bss::menu::escapeChoice(2)==bss::menu::Cut && bss::menu::Cut==3);
static_assert(bss::menu::escapeChoice(3)==bss::menu::None && bss::menu::None==0);
static_assert(bss::menu::Repair==4 && bss::menu::Unlock==5 && bss::menu::PlugKey==6);
static_assert(bss::menu::FurniturePick==7 && bss::menu::FurnitureKey==8 && bss::menu::Untie==9);
static_assert(bss::effortResult::running==-2 && bss::effortResult::interrupted==-1);
static_assert(bss::effortResult::unsuccessful==0 && bss::effortResult::succeeded==1);
static_assert(bss::pulseStatus::unavailable==-2 && bss::pulseStatus::interrupted==-1);
static_assert(bss::pulseStatus::playing==1 && bss::pulseStatus::completed==2);
static_assert(bss::pulseStatus::restoring==3 && bss::pulseStatus::reserved==4);
static_assert(int(bss::ResumeMode::prepare)==0 && int(bss::ResumeMode::commit)==1 &&
              int(bss::ResumeMode::suspend)==2 && int(bss::ResumeMode::inspect)==3 && int(bss::ResumeMode::cleanup)==4);
static_assert(methodFromCode(1)==Method::struggle && methodFromCode(2)==Method::cut);
static_assert(methodFromCode(3)==Method::pick && methodFromCode(4)==Method::repair);
static_assert(methodFromCode(5)==Method::key && methodFromCode(6)==Method::none);
static_assert(static_cast<int>(Effort::reserved)==0 && static_cast<int>(Effort::probability)==1);
static_assert(static_cast<int>(Effort::timed)==2 && static_cast<int>(Effort::search)==3);
static_assert(static_cast<int>(Effort::nativeLock)==4 && static_cast<int>(Effort::active)==5);
static_assert(bss::matchesEffort(Effort::probability,1) && bss::matchesEffort(Effort::timed,2));
static_assert(!bss::matchesEffort(Effort::search,3) && !bss::matchesEffort(Effort::reserved,0));
static_assert(bss::savedPartnerMode(0) && bss::savedPartnerMode(1) && bss::savedPartnerMode(2));
static_assert(!bss::savedPartnerMode(-1) && !bss::savedPartnerMode(3));
static_assert(bss::automatic(Effort::search) && !bss::automatic(Effort::active));

static bool near(double a, double b) { return std::abs(a - b) < .00001; }

int main()
{
    // The free sweep still requires one second of real picking. The modifier
    // can change during the sweep, so compute the second budget independently.
    using bss::wearable::budget;
    assert(budget(0,18,6,.75f)==0 && budget(3.99f,18,6,.75f)==0);
    assert(budget(4,18,6,.75f)==1 && budget(4,18,6,.5f)==0);
    assert(budget(4,6,6,.75f)==3 && budget(4,18,12,.75f)==2);
    std::uint32_t seen=0;
    assert(bss::wearable::breakCharge(seen,0,5)==0);
    assert(bss::wearable::breakCharge(seen,1,5)==5);
    assert(bss::wearable::breakCharge(seen,3,5)==10);
    assert(bss::wearable::breakCharge(seen,3,5)==0);
    assert(bss::wearable::breakCharge(seen,0,5)==0 && seen==3);
    assert(bss::wearable::breakCharge(seen,4,0)==0 && seen==4);
    seen=0;
    assert(bss::wearable::breakCharge(seen,1,7)==7);
    // Explicit baseline inputs keep the arithmetic tests independent of config.
    struct Fixture : Round {
        void begin(Method kind, float chance, float roll, float spread = .2f) {
            Round::begin(kind,chance,roll,spread);
            cost = 10;
            speed = kind == Method::repair ? 1.5f : 2.f;
            duration = kind == Method::cut ? 6.f : kind == Method::struggle ? 1.f :
                       kind == Method::key ? 5.f : 3.f;
        }
    } s;
    for (auto [chance, width] : { std::pair{.375f,4.20f}, {2.5f,5.23f}, {5.f,6.29f},
            {10.f,8.f}, {15.f,9.33f}, {20.f,10.4f}, {25.f,11.27f}, {35.f,12.62f},
            {50.f,14.f}, {87.5f,15.91f} }) {
        for (float r : {0.f,.5f,1.f}) {
            s.begin(Method::struggle,chance,r);
            assert(std::abs(100 * (s.hi - s.lo) - width) < .0051f);
            assert(near((s.lo + s.hi) / 2, .30f + .40f * r));
            assert(s.inside(s.lo) && s.inside(s.hi));
            assert(!s.inside(std::nextafter(s.lo,0.f)) && !s.inside(std::nextafter(s.hi,1.f)));
        }
    }
    // Cost is integrated to release. The HUD marker owns the verdict.
    s.begin(Method::struggle,15,.5f);
    s.phase = s.hi - .01;
    auto hit = s.advance(.02,100,1,-1,{s.progress(),1});
    assert(near(hit.charge,.2) && s.progress() > s.hi && hit.result==1);
    s.phase = s.lo - .01;
    auto miss = s.advance(.02,100,1,-1,{s.progress(),1});
    assert(near(miss.charge,.2) && s.inside(s.progress()) && miss.result==0 && miss.miss);
    s.begin(Method::struggle,15,.5f);
    const float width = s.hi - s.lo;
    for (int i=0;i<20;++i) assert(near(s.advance(.05,100,1).charge,.5));
    assert(near(s.progress(),1) && s.direction()==-1);
    s.advance(.05,50,.5f);
    assert(near(s.progress(),.925) && s.direction()==-1);
    assert(near(s.advance(.05,.2f,0).charge,.2) && near(s.progress(),.885));
    assert(s.hi - s.lo == width);
    assert(s.advance(.05,.1f,0.f).charge == .1f);
    s.phase = 1.99;
    s.advance(.02,100,1);
    assert(near(s.progress(),.01) && s.direction()==1);

    for (int i=0;i<=100;++i) {
        double p=i/100.;
        assert(near(Round::curve(Round::inverseCurve(p)),p));
    }
    s.begin(Method::cut,15,.5f);
    assert(near(s.lo-s.lo2,.56) && near(s.hi2-s.lo2,width));
    for (int i=0;i<60;++i) s.advance(.05,100,1);
    assert(near(s.progress(),.2375));
    s.phase = Round::inverseCurve(s.hi);
    assert(s.advance(.02,80,.8f,-1,{s.hi,1}).result==-2 && s.falling);
    double pos = s.progress();
    auto retry=s.advance(.05,80,.8f,1,{s.hi,-1});
    assert(!s.falling && retry.result==-2 && retry.charge==0 && near(s.progress(),pos-.05));
    assert(s.advance(.01,80,.8f,-1,{s.lo,1}).result==-2 && s.falling);
    s.phase=s.lo2;
    assert(s.advance(.02,80,.8f,1,{s.lo2,-1}).result==1);
    s.begin(Method::cut,20,0);
    assert(s.advance(.01,80,.8f,-1,{s.hi2,1}).result==0);
    s.begin(Method::cut,20,1);
    s.phase=.999;
    assert(s.advance(.03,80,.8f).result==0);

    s.begin(Method::repair,20,.5f);
    assert(near(s.hi-s.lo,.104) && near(s.lo+s.hi,1.1));
    s.phase=.55;
    auto fall=s.advance(.05,90,.9f,-1);
    assert(s.falling && near(s.repaired,.05) && near(fall.charge,.5));
    assert(!s.advance(.03,90,.9f,1).charge && !s.falling && near(s.repaired,.08));
    s.phase=.1;
    s.advance(.04,90,.9f);
    assert(near(s.repaired,.06));
    s.phase=.54;
    s.repaired=2.96875;
    assert(s.advance(.05,.3125f,0).result==1);
    s.begin(Method::repair,15,1);
    assert(s.repaired==0 && near(s.lo+s.hi,1.5));
    s.phase=.03;
    s.falling=true;
    assert(s.advance(.04,30,.3f).result==0 && s.progress()==0);

    for (float access : {0.f,50.f,95.f}) {
        s.begin(Method::pick,access,.5f);
        assert(near(s.hi-s.lo,.12-.0006*access) && s.hidden());
        auto early=s.advance(.05,0,0,1,{s.lo-.001f,1});
        assert(early.result==0 && !early.charge && !early.miss);
        s.phase=s.lo;
        assert(!s.hidden());
        s.phase=s.hi;
        assert(!s.expired());
        auto clicked=s.advance(.03,0,0,1,{s.hi,1});
        assert(clicked.result==1 && !clicked.charge);
        auto past=s.advance(.03,0,0);
        assert(!past.charge && s.expired());
    }
    s.begin(Method::key,0,0);
    for(int i=0;i<50;++i) s.advance(.05,100,.1f);
    assert(near(s.progress(),.5));
    s.advance(0,20,.1f,-1);
    assert(!s.advance(.05,20,.1f,1).charge && near(s.progress(),.45) && !s.falling);
    s.phase=.99375;
    assert(s.advance(.05,.3125f,.01f).result==1);
    s.begin(Method::key,0,0);
    assert(s.advance(.05,.3125f,.01f).result==0);
    s.begin(Method::key,0,0);
    s.advance(.05,100,1,-1);
    assert(s.advance(.02,100,1).result==0 && !s.progress());

    // Exact energy spread across a non-integral number of milliseconds per frame.
    for (int fps : {30,60,144}) {
        s.begin(Method::key,0,0);
        double energy=50;
        for (int i=0;i<5*fps;++i) {
            const auto frame=s.advance(1./fps,energy,1);
            energy-=frame.charge;
            assert(frame.result==(i==5*fps-1 ? 1 : -2));
        }
        assert(near(energy,0));
    }
    // Forward travel changes independently of the return and repair clocks.
    for (float seconds : {.5f,1.f,2.3f,3.f}) {
        s.begin(Method::struggle,15,.5f);
        s.duration=seconds;
        s.advance(seconds,100,1);
        assert(near(s.progress(),1) && s.direction()==-1);
        s.advance(seconds*.75,100,1);
        assert(near(s.progress(),.25));
        s.begin(Method::struggle,15,.5f);
        s.duration=seconds;
        s.advance(seconds*.2,100,.5f);
        assert(near(s.progress(),.3));
    }
    for (float seconds : {2.f,6.f,8.5f,10.f}) {
        s.begin(Method::cut,20,.5f);
        s.duration=seconds;
        s.advance(seconds*.5,500,1);
        assert(near(s.progress(),.2375));
        s.falling=true; s.phase=.7;
        s.advance(.1,50,.2f,1,{.7f,-1});
        assert(!s.falling && near(s.progress(),.6));
    }
    for (float seconds : {1.f,3.f,4.25f,6.f}) {
        s.begin(Method::repair,20,.5f);
        s.duration=seconds;
        s.advance(seconds*.25,100,1);
        assert(near(s.progress(),.25));
        s.phase=.55;
        s.repaired=2.98;
        assert(s.advance(.03,20,1).result==1 && near(s.repaired,3));
    }
    Buttons b;
    assert(b.change(true,true,true)==1);
    assert(!b.change(true,true,true));
    assert(b.change(false,true,true)==-1);
    assert(b.change(false,false,true)==1);
    b.fresh = true;
    assert(!b.change(false,true,true) && !b.change(false,false,true));
    assert(b.change(true,false,true) != 1 && !b.fresh);
    assert(!b.change(false,true,false));
    assert(b.change(true,true,false)==1 && !b.change(false,false,false));
    assert(b.change(true,false,false)==-1);
    std::puts("PASS Active timing, HUD edges, effective keys, Cut, Repair, Pick and Key");
}
