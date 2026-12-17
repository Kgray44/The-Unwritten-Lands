"""Print a reviewed 056 proposal. No project writes, asset loading or editor import."""
from difflib import unified_diff
from hashlib import sha1
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
HEADER = "Source/UnwrittenLands/CoastDischarge.h"
CALLER = "Source/UnwrittenLands/Creek.cpp"
PINS = {HEADER: "1de5b5ed454e863fb042f887521228b011cb27e7",
        CALLER: "951269e61560f743e8e90541904698639ec11131"}


def read(name):
    data = (ROOT/name).read_text(encoding="utf8").encode()
    if sha1(b"blob %d\0" % len(data)+data).hexdigest() != PINS[name]:
        raise ValueError("Review the new fit and terrain sampler before reuse")
    return data.decode()


def once(source, before, after):
    if source.count(before) != 1:
        raise ValueError("Ambiguous discharge anchor")
    return source.replace(before, after)


def header(original):
    include = '#include "CoastRill.h"'
    signature = "    void Build(const Field& field,const Rill& river,const Ground& ground)"
    flow = "                Rate=std::min(Rate,.84*s.Flow(32.));"
    fit = "                Gains[i*Subdivisions+j]=Sample(field,river,ground,i,double(j)/Subdivisions).Fit(Rate);"
    source = once(original, include, include+"\n#include <memory>")
    source = once(source, signature, signature[:-1]+",bool reuse=false)")
    setup = """        // Only opt in for a pure terrain sampler over this immutable course.
        // Keep the scratch off the stack and out of saved/replicated state.
        struct Terms { double Raw, Peak; };
        std::unique_ptr<Terms[]> saved;
        if (reuse && river.Count>1)
            saved.reset(new Terms[(river.Count-1)*Subdivisions]);
"""
    source = once(source, "        Rate=.85;", "        Rate=.85;\n"+setup.rstrip())
    source = once(source, flow, flow+"\n                if (saved) saved[i*Subdivisions+j]={s.Raw,s.Peak};")
    return once(source, fit, """            {
                const int k=i*Subdivisions+j;
                if (saved)
                {
                    const double simple=Rate/saved[k].Raw;
                    if (simple*saved[k].Peak<=Cap)
                    {
                        Gains[k]=simple;
                        continue;
                    }
                }
                Gains[k]=Sample(field,river,ground,i,double(j)/Subdivisions).Fit(Rate);
            }""")


def caller(original):
    start = "        Budget.Build(Field,Course,[&](double X,double Y)"
    source = once(original, start, """#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const bool ReuseDischarge=FParse::Param(FCommandLine::Get(),TEXT("DischargeReuse")) &&
            FParse::Param(FCommandLine::Get(),TEXT("ReachAudit")) &&
            FParse::Param(FCommandLine::Get(),TEXT("unattended"));
#else
        constexpr bool ReuseDischarge=false;
#endif
"""+start)
    end = "        });\n#if !UE_BUILD_SHIPPING\n        if (FParse::Param(FCommandLine::Get(),TEXT(\"ReachAudit\")))"
    source = once(source, end, end.replace("});", "},ReuseDischarge);"))
    timing = "                Budget.Rate,Budget.End*Coast::Discharge::Subdivisions,(FPlatformTime::Seconds()-Fitted)*1000.);"
    return once(source, timing, timing+"""
        if (ReuseDischarge)
            UE_LOG(LogTemp,Display,TEXT("GENESIS_DISCHARGE_REUSE sections=%d"),Budget.End*Coast::Discharge::Subdivisions);""")


def patch():
    result = []
    for name, transform in ((HEADER, header), (CALLER, caller)):
        src = read(name)
        result.extend(unified_diff(src.splitlines(True), transform(src).splitlines(True), "a/"+name, "b/"+name))
    return "".join(result)


if __name__ == "__main__":
    print(patch(), end="")
