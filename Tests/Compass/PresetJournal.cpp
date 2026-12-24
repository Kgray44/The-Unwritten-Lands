#include "../../Source/UnwrittenLands/Compass/PresetJournal.h"
#include <cassert>
#include <iostream>
using namespace Compass;
using namespace Compass::Presets;
int main(){
    Registry r;Definition d;d.Id="Graphics.Foliage";d.Owner="Local";d.Category="Graphics";d.Label="Foliage";d.Description="Foliage detail";d.Increase="More";d.Decrease="Less";d.Recommendation="Original";d.Cost="GPU";assert(r.Add(d));assert(r.Seal());
    std::array<std::optional<std::string>,2> files;
    Storage::Slots io{[&](unsigned i){return files.at(i);},[&](unsigned i,std::string_view s){files.at(i)=std::string(s);return true;}};
    Library lib(r);assert(lib.Save(Module{"Local.One","Forest","Personal",Scope::Profile,1,{{d.Id,true}}}));
    auto empty=RecoverJournal(r,io);assert(!empty.Latest&&!empty.Invalid);
    assert(SaveJournal(r,lib,io,0));assert(files[0]&&!files[1]);const auto initial=*files[0];
    assert(lib.Rename("Local.One","Forest revised"));assert(SaveJournal(r,lib,io,1));assert(*files[0]==initial&&files[1]);
    auto current=RecoverJournal(r,io);assert(current.Latest&&current.Latest->Generation==2&&current.Slot==1);
    assert(current.Latest->Data.Find("Local.One",1)->Label=="Forest");assert(current.Latest->Data.Find("Local.One")->Label=="Forest revised");
    assert(!SaveJournal(r,lib,io,1));
    const auto valid=*files[1];files[1]->back()='x';
    auto recovered=RecoverJournal(r,io);assert(recovered.Invalid&&recovered.Latest&&recovered.Latest->Generation==1);
    assert(!SaveJournal(r,lib,io,1));assert(*files[0]==initial);
    files[1]=valid;auto torn=io;torn.WriteDurable=[&](unsigned i,std::string_view){files[i]="bad";return false;};
    assert(!SaveJournal(r,lib,torn,2));assert(*files[1]==valid);auto last=RecoverJournal(r,io);assert(last.Invalid&&last.Latest&&last.Latest->Generation==2);
    files[0]=EncodeJournal(r,lib,2);assert(files[0]==files[1]);assert(!RecoverJournal(r,io).Ambiguous);
    assert(lib.Rename("Local.One","Conflicting"));files[0]=EncodeJournal(r,lib,2);assert(RecoverJournal(r,io).Ambiguous);
    assert(!SaveJournal(r,lib,io,2));
    std::cout<<"Preset journal rotation, stale writers, interruption, revision history and ambiguous slots passed.\n";
}
