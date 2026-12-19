#pragma once

#include <initializer_list>

namespace WayfinderII::Workshop
{
// Profile drawings use a 48 x 40 grid. They identify the type, never a
// promise of finish, measured clearance, available connectors or approval.
struct FPoint { int X,Y; };
enum class ESection { Camp, Shelter, Structure, Interior, Shore, Count };

template<class K>
constexpr ESection Section(K Kind)
{
    switch (Kind)
    {
    case K::Tent: case K::Mat: case K::Lantern: case K::Fire: case K::Kettle: return ESection::Camp;
    case K::Foundation: case K::Wall: case K::Floor: case K::Door: case K::Window: case K::Roof: return ESection::Shelter;
    case K::Deck: case K::Rail: case K::Stairs: case K::Column: case K::Beam: case K::Platform: return ESection::Structure;
    case K::Bridge: case K::Dock: return ESection::Shore;
    case K::Table: case K::Chair: case K::Bed: case K::Shelf: case K::Chest: case K::Vase: case K::Frame: case K::Bench: return ESection::Interior;
    default: return ESection::Count;
    }
}

template<class K,class Draw>
void Emblem(K Kind,Draw Line)
{
    auto Box=[&](int X,int Y,int W,int H){
        Line({{X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},{X,Y}});
    };
    auto Legs=[&](int Y){
        Line({{9,Y},{9,36}}); Line({{39,Y},{39,36}});
    };
    switch (Kind)
    {
    case K::Tent:
        Line({{2,34},{17,6},{31,34},{2,34}});
        Line({{17,6},{34,6},{46,30},{31,34}});
        Line({{11,34},{17,19},{23,34}});
        break;
    case K::Lantern:
        Line({{17,12},{17,7},{20,3},{28,3},{31,7},{31,12}});
        Box(14,12,20,23); Box(11,32,26,4);
        Line({{24,27},{21,24},{24,17},{27,24},{24,27}});
        break;
    case K::Fire:
        Line({{5,29},{43,36}}); Line({{5,36},{43,29}});
        Line({{18,25},{12,19},{15,11},{19,15},{25,3},{33,15},{34,21},{29,25}});
        break;
    case K::Mat:
        Line({{3,31},{17,11},{45,11},{31,31},{3,31}});
        for (int I:{9,13,22,26}) Line({{I,31},{I+14,11}});
        break;
    case K::Kettle:
        Line({{16,16},{14,8},{20,4},{30,4},{36,10},{34,16}});
        Line({{12,17},{35,17},{37,27},{33,34},{15,34},{2,15},{7,15},{13,21}});
        break;
    case K::Foundation:
        Box(4,14,40,20); Line({{4,24},{44,24}}); Line({{24,14},{24,24}});
        for (int I:{14,34}) Line({{I,24},{I,34}});
        break;
    case K::Wall:
        Box(7,5,34,30); for (int I:{14,21,28,35}) Line({{I,5},{I,35}});
        break;
    case K::Floor:
        Line({{3,26},{20,9},{45,14},{30,32},{3,26}});
        for (int I:{10,17,24}) Line({{I,26+(I-3)/5},{I+16,9+(I-3)/5}});
        break;
    case K::Window:
        Box(6,6,36,26); Line({{24,6},{24,32}}); Line({{6,19},{42,19}}); Line({{3,35},{45,35}});
        break;
    case K::Door:
        Box(11,4,26,32); Line({{16,36},{16,8},{31,8},{31,36}}); Line({{25,23},{29,23}});
        break;
    case K::Roof:
        Line({{3,25},{16,7},{32,7},{45,25},{29,25},{16,7}}); Line({{9,25},{16,15},{23,25}});
        break;
    case K::Stairs:
        Line({{4,35},{4,28},{13,28},{13,21},{22,21},{22,14},{31,14},{31,7},{43,7},{43,14},{14,35},{4,35}});
        break;
    case K::Column:
        Box(15,4,18,5); Box(19,9,10,22); Box(15,31,18,5);
        break;
    case K::Beam:
        Box(3,14,42,11); Line({{11,14},{11,25}}); Line({{36,14},{36,25}});
        break;
    case K::Deck:
        Box(4,20,40,6); Legs(26); Line({{9,20},{9,8},{39,8},{39,20}});
        break;
    case K::Rail:
        Box(4,8,40,5); Legs(13); for (int X:{16,24,32}) Line({{X,13},{X,32}});
        break;
    case K::Platform:
        Box(4,8,40,6); Legs(14); Line({{9,34},{39,14}}); Line({{9,14},{39,34}});
        break;
    case K::Bridge:
        Line({{3,25},{13,15},{24,12},{35,15},{45,25}});
        Line({{3,31},{14,22},{24,19},{34,22},{45,31}});
        Line({{6,23},{6,9},{24,5},{42,9},{42,23}});
        break;
    case K::Dock:
        Box(3,13,42,6); Line({{10,7},{10,28}}); Line({{38,7},{38,28}});
        Line({{3,33},{12,30},{23,34},{34,30},{45,33}});
        break;
    case K::Table:
        Box(3,13,42,6); Legs(19); break;
    case K::Bench:
        Box(3,11,42,6); Legs(17); Box(8,25,32,5); Box(7,4,11,7); break;
    case K::Chair:
        Line({{12,36},{12,5},{16,5},{16,21},{37,21},{37,26},{12,26}}); Line({{35,26},{35,36}});
        break;
    case K::Bed:
        Box(5,18,38,10); Box(5,12,12,6); Legs(28); Line({{5,8},{5,28}});
        break;
    case K::Shelf:
        Box(9,4,30,32); for (int Y:{14,25}) Line({{9,Y},{39,Y}});
        break;
    case K::Chest:
        Box(5,16,38,17); Line({{5,16},{10,9},{38,9},{43,16}}); Box(21,16,6,6);
        break;
    case K::Vase:
        Line({{17,15},{31,15},{29,19},{34,26},{30,35},{18,35},{14,26},{19,19},{17,15}});
        Line({{14,6},{24,15},{24,3}}); Line({{24,15},{34,6}});
        break;
    case K::Frame:
        Box(4,5,40,30); Box(9,10,30,20); Line({{9,27},{18,18},{25,24},{30,19},{39,28}});
        break;
    default: break;
    }
}
}
