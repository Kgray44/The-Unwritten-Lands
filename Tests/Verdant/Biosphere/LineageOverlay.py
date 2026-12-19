"""Emit a disposable fresh-only specialization of the four frozen headers.

Run inside the private portable fixture, never a worktree. Old files remain
untouched. Keeping this transformation out of the public reader makes it
impossible to load existing 204s into a differently addressed forest.
"""
from pathlib import Path


def overlay():
    base=Path("Source/UnwrittenLands/Verdant")
    if not Path("Tests/Verdant/Biosphere/LineageStudy.cpp").is_file() or any(
            (p/".git").exists() or list(p.glob("*.uproject")) for p in [Path.cwd(),*Path.cwd().parents]):
        raise ValueError("expected extracted portable fixture")
    # Output is the private test include root, not any tracked file.
    target=Path("Lineage")/"Verdant"
    target.mkdir(parents=True,exist_ok=False)
    from shutil import copytree
    # Relative includes in ecology and terrain point to sibling Landscape
    # and Coast headers. Keep one complete include tree (also pragma once).
    copytree(base.parent,target.parent,dirs_exist_ok=True)

    def adjust(path,edits):
        out=target/path
        s=out.read_text(encoding="utf-8")
        for before,after,n in edits:
            if s.count(before)!=n:
                raise ValueError((path,before,s.count(before)))
            s=s.replace(before,after)
        out.write_text(s,encoding="utf-8",newline="\n")

    adjust("Wildwood.h",[
        ('#include "Arbor/Stand.h"', '#include "Arbor/Stand.h"\n#include "Biosphere/Lineage.h"',1),
        ('const auto& F=W.Field;', 'if (!Biosphere::Lineage::Eligible(W)) return {};\n'
         '    const auto F=Biosphere::Lineage::EcologyField(W);',1),
        ('std::uint64_t(F.Seed)', 'std::uint64_t(W.Field.Seed)',1),
        ('const auto H=Habitat(F,', 'auto H=Habitat(F,',1),
        ('if (Rand(0)>=Density', 'const auto profile=Biosphere::Lineage::Pressure(W,X,Y,S);\n'
         '    H.Woods=Biosphere::Lineage::Edge(H.Woods,profile);\n'
         '    if (profile.Open>.76 || Rand(0)>=Density',1),
        ('if (Rand(4)<.18+.46*Cool+.20*H.Woods-.36*Pioneer)',
         'if (Rand(4)<.16+.32*Cool+.12*H.Woods-.24*Pioneer+.58*profile.Evergreen)',1),
        ('const double R=A.RootM*Scale;', 'const double R=A.RootM*Scale+Biosphere::Lineage::GuardM;',1),
        ('if (!Free(X,Y,R)) return {};',
         'if (std::hypot(X,Y)<6.71+R || (X> -R && X<68.+R && std::abs(Y)<3.55+R) ||\n'
         '        (X>43.-R && X<61.+R && Y> -R && Y<7.+R) || !Free(X,Y,R)) return {};',1)])
    adjust("Biosphere/Belt.h",[
        ('double Cover, Grove, Wet, Shelter, Pioneer;', 'double Cover, Grove, Wet, Shelter, Pioneer, Evergreen, Mature, Fallen;',1),
        ('+.23*h.Grove-.36*h.Pioneer+', '+.17*h.Grove-.36*h.Pioneer+.25*(h.Mature-.35)+',1),
        ('else if (draw(2)<fir)', 'else if (draw(2)<.54*fir+.46*h.Evergreen)',1),
        ('draw(3)<.036+.10*s.Exposure','draw(3)<.025+.085*s.Exposure+.12*h.Fallen',1),
        ('const auto& f=w.Field;', 'const auto f=Lineage::EcologyField(w);',1),
        ('return {cover,grove,wet,lee,pioneer};',
         'const auto region=Lineage::Pressure(w,x,y,p);\n'
         '        const double live=fringe*treeLine*soil*saturation;\n'
         '        return {std::min(live,Lineage::Edge(cover,region)),.55*grove+.45*region.Enclosure,wet,\n'
         '                .52*lee+.48*region.Lee,.48*pioneer+.52*region.Pioneer,region.Evergreen,region.Mature,region.Fallen};',1),
        ('Scatter(w.Field.Seed,i,j)','Scatter(Lineage::EcologyField(w).Seed,i,j)',2),
        ('w.Field.Seed^w.Producer^0xd124725bu','Lineage::EcologyField(w).Seed^w.Producer^0xd124725bu',1),
        ('Grade(w,x,y,form.RootM*r.Tree.Scale)', 'Grade(w,x,y,form.RootM*r.Tree.Scale+Lineage::GuardM)',1),
        ('Grade(w,x,y,fir.RootM*r.Tree.Scale)', 'Grade(w,x,y,fir.RootM*r.Tree.Scale+Lineage::GuardM)',1),
        ('const double foot=p.Scale*a.RootM;', 'const double foot=p.Scale*a.RootM+Lineage::GuardM;',1),
        ('w.Field.Noise(x,y,32.', 'Lineage::EcologyField(w).Noise(x,y,32.',1),
        ('const auto expected=Control(w);',
         'if (!Lineage::Eligible(w)) return false;\n'
         '        const auto expected=Lineage::FixtureCount;',1)])
    adjust("Biosphere/BeltMix.h",[
        ('w.Producer^w.Field.Seed^0x95ade351u','w.Producer^Lineage::EcologyField(w).Seed^0x95ade351u',1),
        ('w.Field.Noise(p.X+8.', 'Lineage::EcologyField(w).Noise(p.X+8.',1)])
    adjust("Biosphere/Woodland.h",[
        ('if (Digest || Failed || !w.Valid()', 'if (!Lineage::Eligible(w) || Digest || Failed || !w.Valid()',1),
        ('Scatter(w.Field.Seed,u,v)','Scatter(Lineage::EcologyField(w).Seed,u,v)',1)])


if __name__=="__main__":
    overlay()
