#undef NDEBUG
#include "../src/display.cpp"
extern "C" adlx::IADLXSystem* simulatedADLX();
#include <cassert>
#include <cstdio>
extern "C" void testLayout(int,int,int);
extern "C" adlx::IADLMapping* mappingTest();
int main(){
    using namespace ekran;
    using namespace adlx;
    auto system=simulatedADLX();
    IADLXDisplayServicesPtr services;
    assert(ok(system->GetDisplaysServices(&services)));
    Output out=outputs().at(0);
    out.uniqueModel=L"EG220Q";
    out.uniqueSource=0;
    testLayout(1,0,0);
    // ADLX returns Other Panel first, EG220Q second. Both report (0,0).
    auto named=byModel(services,out.uniqueModel);
    adlx_size id=0;
    assert(named && ok(named->UniqueId(&id)) && id==1);
    assert(!byDesktop(system,nullptr,out));
    IADLXDisplayCustomColorPtr c;
    int saturation=0;
    assert(ok(services->GetCustomColor(named,&c)) && c);
    assert(ok(c->GetSaturation(&saturation)) && saturation==100);
    assert(ok(c->SetSaturation(150)));
    assert(ok(c->GetSaturation(&saturation)) && saturation==150);
    assert(ok(c->SetSaturation(100)));
    assert(ok(c->GetSaturation(&saturation)) && saturation==100);
    testLayout(0,0,0);
    assert(byDesktop(system,nullptr,out));
    testLayout(1,1,0);
    assert(!byModel(services,L"EG220Q"));
    assert(!byDesktop(system,nullptr,out));
    auto primary=byDesktop(system,mappingTest(),out);
    assert(primary && ok(primary->UniqueId(&id)) && id==1);
    out.uniqueSource=1;
    auto secondary=byDesktop(system,mappingTest(),out);
    assert(secondary && ok(secondary->UniqueId(&id)) && id==2);
    testLayout(1,1,1);
    assert(byDesktop(system,nullptr,out));
    puts("EG220Q 100-150-100, reversed order, duplicate model, duplicate desktop, distinct IDs, unavailable desktop Type() passed.");
}
