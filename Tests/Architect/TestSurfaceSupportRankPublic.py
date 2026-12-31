#!/usr/bin/env python3
"""Compile the exact fallback support-selection body from HomePlacement.cpp.

This exercises the production text under a small portable model of the
already admitted ledger candidates. It does not exercise collision or UE.
"""
import pathlib
import subprocess
import tempfile
import unittest
import os
import shlex

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "Source" / "UnwrittenLands"

class FallbackSupport(unittest.TestCase):
    def test_exact_source_rank(self):
        src = (SRC / "Homestead" / "HomePlacement.cpp").read_text(encoding="utf8")
        proposal = src.split("FString UHomestead::Propose", 1)[1]
        # Keep this region extraction anchored to existing native boundary.
        before = proposal.index("    double Score=DBL_MAX;")
        after = proposal.index("    if (Mode==EHomeAlignment::Socket && !Out.Base.IsValid())", before)
        body = proposal[before:after]
        # Current public main directly gates fit/support/clearance/reach.
        # An integration can delegate the same checks through CheckPlacement.
        # Keeping this contract dual-path avoids masking later owner wiring.
        if "return CheckPlacement(PC,Out" in proposal[after:]:
            self.assertIn("if (auto Reason=Fit(Out,false",src)
            self.assertIn("if (!Supported(Ledger,&Out))",src)
            self.assertIn("if (!Clear(Out,false",src)
            self.assertIn("if (!Reaches(PC,*this,Out",src)
        else:
            self.assertIn("if (auto Reason=Fit(Out,false);",proposal[after:])
            self.assertIn("if (!Supported(Ledger,&Out))",proposal[after:])
            self.assertIn("if (!Clear(Out,false))",proposal[after:])
            self.assertIn("if (!Reaches(PC,*this,Out))",proposal[after:])
        stub = r"""
#include "Homestead/HomePhysics.h"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
struct Vec {
    double X{},Y{},Z{};
    double SizeSquared2D() const {return X*X+Y*Y;}
};
struct Id {int V=0; Id& operator=(int N){V=N;return *this;}};
enum class K {Deck,Foundation,Table,Bench,Vase,Wall,Fire};
enum class EHomeAlignment {Auto,Free,Socket};
struct Piece {
    int Id=0;K Kind=K::Deck;Vec At{};bool Upper=false;::Id Base{};
    Vec Local(Vec V) const{return {V.X-At.X,V.Y-At.Y,V.Z-At.Z};}
};
struct Request {K Kind;Vec Aim;};
struct LedgerType {std::vector<Piece> Pieces;};
bool Deck(K X){return X==K::Foundation||X==K::Deck;}
bool Table(K X){return X==K::Table||X==K::Bench;}
bool Top(K X){return X==K::Vase;}
bool Snap(K X){return X==K::Deck||X==K::Wall;}
double Height(K X){return X==K::Bench?88.:72.;}
struct Box {double X,Y;};
Box Bounds(K X){return Table(X)?(X==K::Bench?Box{84.,42.}:Box{62.,40.}):Box{180.,180.};}
namespace FMath {double Abs(double v){return std::abs(v);}}
int Pick(const LedgerType& Ledger,const Request& R,EHomeAlignment Mode=EHomeAlignment::Auto,int Moving=0)
{
    Piece Out{Moving,R.Kind,{R.Aim.X,R.Aim.Y,0.}};
"""
        tail = r"""
    return Out.Base.V;
}
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main()
{
    const Piece Land{1,K::Foundation,{0,0,18}}, Desk{2,K::Table,{0,0,18}};
    const Piece OtherDeck{3,K::Foundation,{360,0,65}};
    const Piece Bench{4,K::Bench,{0,0,18}};
    Check(Pick({{Land,Desk}}, {K::Vase,{0,0,18}})==1,
        "a ground-level aim beneath table must not jump 72 cm onto the tabletop");
    Check(Pick({{Desk,Land}}, {K::Vase,{0,0,18}})==1,
        "floor support must not depend on ledger insertion order");
    Check(Pick({{Land,Desk}}, {K::Vase,{0,0,90}})==2,
        "actual tabletop aim still selects table");
    Check(Pick({{Land,Desk,Bench}}, {K::Vase,{0,0,106}})==4,
        "bench aim selects its real top, not an overlapping earlier table");
    Check(Pick({{Land,Desk,Bench}}, {K::Vase,{0,0,90}})==2,
        "table top wins at its own elevation");
    Check(Pick({{Land,OtherDeck}}, {K::Vase,{180,0,65}})==3,
        "aim at higher adjacent foundation edge follows the intended surface");
    Check(Pick({{Land,OtherDeck}}, {K::Wall,{175,0,65}})==1,
        "structural auto fitting retains existing XY score");
    Check(Pick({{Land,Desk}}, {K::Deck,{0,0,18}},EHomeAlignment::Free)==0,
        "free deck does not accidentally become a socket");
    Check(Pick({{Land,Desk}}, {K::Vase,{0,0,90}},EHomeAlignment::Auto,2)==1,
        "the item being moved cannot become its own support");
    Check(Pick({{Land,Desk}}, {K::Vase,{500,0,18}})==0,
        "no out-of-bounds support");
    std::puts("PASS exact HomePlacement fallback: floor/table/bench/adjacent level selection; socket/free/move/footprint preserved");
}
"""
        with tempfile.TemporaryDirectory() as td:
            source = pathlib.Path(td) / "rank.cpp"
            exe = pathlib.Path(td) / "rank"
            source.write_text(stub + body + tail,encoding="utf8")
            flags=shlex.split(os.environ.get("SURFACE_RANK_FLAGS","-O2"))
            cmd = [os.environ.get("CXX","g++"),"-std=c++20","-Wall","-Wextra","-Werror",*flags,"-I",str(SRC),str(source),"-o",str(exe)]
            subprocess.run(cmd,check=True)
            subprocess.run([exe],check=True)

if __name__=="__main__":
    unittest.main()
