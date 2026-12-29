#pragma once
#include <span>
namespace Aether {
// Developer pages. No dispatch strings from user files or remote players.
struct Leaf {const char* name;std::span<const char* const> actions;};
inline constexpr const char* evening[]={"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind","unbind","recharge","stow"};
inline constexpr const char* craft[]={"stow","detach core","seat core","remove focus","fit focus","disassemble","gather 102","shape","mount","wind","grip","assemble","loosen","tighten","wet","dry shaft","crack","replace"};
inline constexpr const char* sky[]={"equip","autumn","updraft","stow","equip","whisper","gust","tailwind","still","vortex","cushion","tempest"};
inline constexpr const char* station[]={"equip","mill","unplug","connect","jam","repair","coil","bench lamp","move cell","reroute","return cell","grow"};
inline constexpr const char* rings[]={"equip","bearing","seat","wire","align","coil","coil","aurora","turn ring","jam gears","phase","disconnect","contact"};
inline constexpr const char* lab[]={"equip","permit","timber","kindle","dry","condense","pond","kindle","cool","freeze","cross","exit","mix","expose","write","protect"};
inline constexpr const char* hull[]={"equip","load","load","trim","hoist","set sail","port helm","fairwind 0","starboard helm","centre helm","furl","dock","unload","unload"};
inline constexpr const char* page[]={"favorite","equip","light","aim","cast","steer","bind","watts 3","watts 5","edit Return 12 4 -1"};
inline constexpr const char* flight[]={"stow","rig deck","take helm","deck light","sun blind","launch ship",
    "spread sail","free yaw","nose down","nose up","bank left","bank right","trim level","turn port","lock yaw","climb","level","descend","approach","straight","turn starboard","snub rope","reef sail","fly fore","fly right","fly aft","fly left","land ship","leave deck","open blind","charge rig","isolate rig","strike deck"};
inline constexpr const char* yardSteps[]={"stow","survey log","sling log","land log","saw billet","carve light",
    "carve stout","shape rudder","rig hull","take helm","launch ship","spread sail","nose down","trim level",
    "bank right","bank left","free yaw","turn port","straight","turn starboard","climb","level","descend",
    "approach","leave deck","haul home","reset catches","pack hull","return log","charge rig","isolate rig"};
inline constexpr const char* inkSteps[]={"equip","ink1 short","guide ink","open folio","close folio",
    "ink1 long","reserve ink","grind slow","grind fast","blend ink","charge ink","print ink","release ink"};
inline constexpr const char* liftSteps[]={"stow","loft log","clamp blank","turn form","turn form",
    "clamp blank","turn form","turn form","wind port","wind starboard","lace sail","prove coils",
    "retire kit","release blank","reverse starboard","swap leads"};
inline constexpr Leaf leaves[]={{"First Light",evening},{"Staff bench",craft},{"Wind",sky},{"Mill circuit",station},
    {"Tower model",rings},{"Heat and ink",lab},{"Captive hoist",hull},{"Bookmark",page},{"Walkable deck",flight},{"Slipway",yardSteps},{"Scribe mill",inkSteps},{"Lift shop",liftSteps}};
}
