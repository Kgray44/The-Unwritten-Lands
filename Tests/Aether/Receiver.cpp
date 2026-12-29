#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s(73,18);
    auto run=[&](const char* cmd){return s.submit(s.log.size()+1,cmd).ok;};
    assert(run("awakening")&&run("prepared")&&run("equip"));
    assert(run("shade")&&!run("grow")&&s.site.pondG==5000&&s.site.plot.VolumeCm3==10);
    assert(run("restore habitat")&&run("grow")&&s.site.plot.VolumeCm3==12&&s.site.plot.World==18);
    assert(run("disconnect")&&!run("coil")&&run("contact")&&run("detune")&&!run("coil"));
    assert(run("overdrive")&&run("coil")&&s.site.dc.cell.Tripped&&!run("reset breaker"));
    assert(s.stock.core.joules==590&&run("disconnect")&&run("reset breaker")&&run("tune")&&run("contact"));
    assert(run("sensor off")&&!s.site.dc.amps()&&run("coil")&&run("sensor on"));
    auto& dc=s.site.dc;
    assert(std::abs(dc.lastA-2.)<1e-8&&std::abs(dc.cell.StoredJ-21.6)<1e-8);
    assert(s.stock.core.joules==556&&std::abs(dc.heat-12.4)<1e-8);
    assert(run("move cell")&&!run("bench lamp")&&run("reroute")&&run("bench lamp"));
    assert(dc.light>0&&std::abs(dc.input-dc.cell.StoredJ-dc.heat-dc.light)<1e-8);
    assert(s.restore(s.save())&&s.site.dc.cutCm==300&&s.site.plot.VolumeCm3==12);
    std::cout<<"PASS Ingenuity 34 J shaft, 21.6 J stored, 12.4 J loss, lamp "<<s.site.dc.light<<" J; Artisan growth +2 cm3\n";
}
