#pragma once
#include <cstdint>
namespace Aether {
// Measure the remapped Next key against active world time. No key repeat,
// menus or release after a context change can become a confirmation.
struct RibbonGesture {
    enum class Event { Idle, Waiting, Cycle, Choose, Blocked };
    bool held=false;
    std::uint64_t since=0;
    void reset(){held=false;}
    Event sample(std::uint64_t ms,bool enabled,bool pressed,bool down,bool conflict){
        if(!held&&!pressed)return Event::Idle;
        if(conflict||(held&&(!enabled||ms<since))){
            reset();return Event::Blocked;
        }
        if(!enabled)return Event::Cycle;
        if(!held){since=ms;held=true;}
        if(down)return Event::Waiting;
        reset();
        return ms-since>=450?Event::Choose:Event::Cycle;
    }
};
}
