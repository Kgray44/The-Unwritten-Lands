#include "../../Source/UnwrittenLands/Tailor/EmbroideryEdit.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace Tailor::EmbroideryEdit;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    int cycles=0,edits=0;
    for(int grade=0;grade<3;++grade)for(int pitch:{6,12,18})for(bool behind:{false,true})
    for(auto finish:{EdgeFinish::Running,EdgeFinish::Twin,EdgeFinish::Zigzag}){
        Mending work;work.Grade=grade;work.PitchMm=pitch;work.StartBehind=behind;work.Finish=finish;
        for(int pin:{0,6,0,6,55})Check(work.Stitch(pin,false),"repeated paper strokes");
        auto source=work;
        Mending::Hole p{};
        bool found=false;
        const auto bill=work.TraceStrokes([&](Mending::Hole a,Mending::Hole b,bool border,bool face,bool,int,int i){
            if(i==1&&!border&&face&&!found){p={(a.X+b.X)/2,(a.Y+b.Y)/2};found=true;}
        });
        Check(found&&bill.Bites>0&&bill.Runs>0,"real visible trace");
        ColourEditor edit(work);
        Check(edit.Pick(p,.1)==3,"coincident exposed top stroke");
        Check(edit.Change(Action::ChooseStroke,3),"select top stroke");
        Check(edit.Pick(p,.1)==1,"repeat tap cycles to previous visible");
        Check(edit.Change(Action::ChooseStroke,1),"select first stroke");
        Check(edit.Pick(p,.1)==3,"repeat tap wraps");
        Check(edit.Pick({5,5},.1)==0,"hem excluded");
        Check(edit.Pick({std::numeric_limits<double>::quiet_NaN(),0},.1)==0,"nonfinite refused");
        Check(edit.Pick(p,0)==0,"radius refused");++cycles;
        Check(edit.Change(Action::Hold)&&edit.Anchor()==1,"anchor a contiguous selection");
        Check(edit.Change(Action::NextStroke)&&edit.Change(Action::NextStroke)&&edit.Selected()==3,"range movement");
        Check(edit.Change(Action::UseBraid),"recolour range");
        auto d=edit.Draft();
        Check(d.Braid[1]&&d.Braid[2]&&d.Braid[3]&&!d.Braid[4]&&d.Path==source.Path&&d.Count==source.Count,"only selected yarn changes");
        Check(!edit.Change(Action::UseBraid),"same colour no history");
        Check(edit.UndoCount()==1&&edit.Change(Action::Undo)&&edit.Draft()==source,"undo exact original");
        Check(edit.Change(Action::UseBraid)&&edit.Change(Action::Done)&&edit.Change(Action::Compare)&&edit.Shown()==source,"source comparison read-only");
        Check(!edit.Change(Action::ChooseStroke,1)&&!edit.Change(Action::UseThread),"comparison locks edit");
        Check(edit.Change(Action::Compare)&&edit.Shown()!=source,"return draft");
        Check(edit.Change(Action::Begin)&&edit.Selected()==1,"enter colour");
        for(int k=0;k<40;++k)Check(edit.Change(k%2?Action::UseBraid:Action::UseThread),"bounded repeat colour edit");
        Check(edit.UndoCount()==16,"bounded history");
        for(int k=0;k<16;++k)Check(edit.Change(Action::Undo),"bounded undo");
        Check(!edit.Change(Action::Undo)&&work==source,"no extra undo or source mutation");
        edits+=42;
    }
    int malformed=0;
    const auto refuse=[&](Mending bad){
        Check(!bad.Valid()&&!bad.HasInnerRun()&&!bad.Paired(),"malformed access rejected");
        Check(!bad.Width()&&!bad.Height()&&!bad.RawWidth()&&!bad.RawLength()&&!bad.BlankSpanMm()&&!bad.BlankRunMm(),"malformed geometry returns zero");
        const auto point=bad.At(0);
        Check(point.X==0.&&point.Y==0.,"malformed geometry no hoop position");
        const auto bill=bad.Spools();
        Check(!bill.Total()&&!bill.Runs&&!bill.Bites,"malformed spool count zero");
        ++malformed;
    };
    for(int x:{std::numeric_limits<int>::min(),-1,41,std::numeric_limits<int>::max()}){Mending b;b.Count=x;refuse(b);}
    for(int x:{std::numeric_limits<int>::min(),-1,3,std::numeric_limits<int>::max()}){Mending b;b.Grade=x;refuse(b);}
    for(int x:{-1,99}){Mending b;b.Set=static_cast<PatchSet>(x);refuse(b);b=Mending{};b.Finish=static_cast<EdgeFinish>(x);refuse(b);}
    for(int x:{-1,0,19,std::numeric_limits<int>::max()}){Mending b;b.PitchMm=x;refuse(b);}
    Mending pins;
    for(int x:{std::numeric_limits<int>::min(),-1,63,std::numeric_limits<int>::max()}){
        const auto at=pins.At(x);Check(at.X==0.&&at.Y==0.,"invalid pin has no coordinate");++malformed;
    }
    Check(pins.At(0).X==12.&&pins.At(0).Y==12.&&pins.Width()==96&&pins.Height()==144&&pins.RawWidth()==120&&pins.RawLength()==168,"valid getters preserved");
    pins.Set=PatchSet::Across;Check(pins.Paired()&&pins.BlankSpanMm()==240&&pins.BlankRunMm()==168,"valid pair dimensions");
    pins.Set=PatchSet::Along;Check(pins.Paired()&&pins.BlankSpanMm()==120&&pins.BlankRunMm()==336,"valid along dimensions");
    for(int pin:{0,6,62,56,0,8})Check(pins.Stitch(pin,false),"valid inner path");
    Check(pins.HasInnerRun(),"valid cycle detected");
    std::printf("PASS %d extreme malformed getter cases and valid getter invariance\n",malformed);
    Mending invalid;invalid.Count=41;ColourEditor e(invalid);
    Check(!e.Change(Action::Begin)&&!e.Pick({0,0},1),"invalid paper refused");
    Mending simple;
    for(int pin:{0,6,62,56,0})Check(simple.Stitch(pin,false),"outline");
    Check(Tailor::Sewing::Outline::Inspect(simple).Simple(),"compatible existing public outline");
    std::printf("PASS %d repeated exposed-stroke cycles, %d colour edits, range/undo/history/comparison and malformed refusal\n",cycles,edits);
}
