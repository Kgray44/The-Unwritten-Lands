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
    copytree(base,target,dirs_exist_ok=True)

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
        ('if (!Free(X,Y,R)) return {};',
         'if (std::hypot(X,Y)<6.71+R || (X> -R && X<68.+R && std::abs(Y)<3.55+R) ||\n'
         '        (X>43.-R && X<61.+R && Y> -R && Y<7.+R) || !Free(X,Y,R)) return {};',1)])
    adjust("Biosphere/Belt.h",[
        ('const auto& f=w.Field;', 'const auto f=Lineage::EcologyField(w);',1),
        ('return {cover,grove,wet,lee,pioneer};',
         'const auto region=Lineage::Pressure(w,x,y,p);\n'
         '        return {Lineage::Edge(cover,region),.55*grove+.45*region.Enclosure,wet,\n'
         '                .52*lee+.48*region.Lee,.48*pioneer+.52*region.Pioneer};',1),
        ('Scatter(w.Field.Seed,i,j)','Scatter(Lineage::EcologyField(w).Seed,i,j)',2),
        ('w.Field.Noise(x,y,32.', 'Lineage::EcologyField(w).Noise(x,y,32.',1),
        ('const auto expected=Control(w);',
         'if (!Lineage::Eligible(w)) return false;\n'
         '        const auto expected=Lineage::FixtureCount;',1)])
    adjust("Biosphere/BeltMix.h",[
        ('w.Field.Noise(p.X+8.', 'Lineage::EcologyField(w).Noise(p.X+8.',1)])
    adjust("Biosphere/Woodland.h",[
        ('Scatter(w.Field.Seed,u,v)','Scatter(Lineage::EcologyField(w).Seed,u,v)',1)])


if __name__=="__main__":
    overlay()
