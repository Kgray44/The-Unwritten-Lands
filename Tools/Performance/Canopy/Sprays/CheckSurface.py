"""Run the actual candidate expressions through portable FP32 adapters and an independent scalar oracle."""
from pathlib import Path
import re
import subprocess
import tempfile

from .Source import stock
from .Sprays import candidate, once

ARMS = ("control", "spray", "bark", "surface")
PREAMBLE = """
Output NAME(const Input& p, UV footprint)
{
    float3 BackScatter=0.f,FiberNormal=0.f;
    float CanopyCoverage=0.f;
    auto evaluate = [&]() -> float3
    {
        const float2 SprayUV(p.u,p.t);
        const float3 Palette(p.palette), RestCm(p.restCm), Tint(p.tint);
        const float Variation=p.variation, NeedleDensity=p.density, SprayWidth=p.width;
        const float NeedleTransmission=p.transmission, BarkContrast=p.contrast;
"""
END = """
    };
    const auto rgb=evaluate();
    return {{rgb.x,rgb.y,rgb.z,BackScatter.x,BackScatter.y,BackScatter.z,
             FiberNormal.x,FiberNormal.y,FiberNormal.z,CanopyCoverage},false};
}
"""
CHECK = """
void compareBodies(const Input& p,UV f,const Output& ref)
{
    for(const auto& body : {CALLS})
    {
        require(body.kept()==ref.kept(),"generated opacity");
        for (size_t i=0;i<ref.channels.size();++i)
            require(ref.channels[i]==body.channels[i],"generated channel");
    }
}
"""


def adapt(code, original):
    # The same unchanged four bark hashes are evaluated by corner() in
    # SurfaceReplay. Reject edits to those statements rather than hiding one.
    begin = original.index("    uint4 ix =")
    end = original.index("    float plate =")
    code = once(code, original[begin:end], "    float2 row = plateRows(cell,w.x);\n")
    code = once(code, "float2 footprint = fwidth(SprayUV);", "")
    code = code.replace("[branch] ", "").replace(".rgb", "").replace(".xyz", "")
    code = code.replace("Palette.g", "Palette.y").replace("Palette.r", "Palette.x")
    return re.sub(r"(?<![\w.])(\d+\.\d*|\.\d+)(?![\w.])", r"\1f", code)


def generate(negative=False):
    src = stock()
    bodies, calls = [], []
    for arm in ARMS:
        surface = candidate(*src, arm)[0]
        if negative and arm == "surface":
            surface = once(surface, "*float3(.77,.90,.86);", ";")
        name = "check_"+arm
        bodies.append(PREAMBLE.replace("NAME", name)+adapt(surface, src[0])+END)
        calls.append(name+"(p,f)")
    return "".join(bodies)+CHECK.replace("CALLS", ",".join(calls))


def main():
    source = Path(__file__).resolve().with_name("SurfaceReplay.cpp")
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for negative in (False, True):
            (root/"Surface.inl").write_text(generate(negative), encoding="utf8")
            subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/fp:precise", "/W4", "/WX", "/EHsc",
                            "/DCHECK_GENERATED", "/I"+directory, str(source)], cwd=root, timeout=45, check=True)
            out = subprocess.run([str(root/"SurfaceReplay.exe")], cwd=root, timeout=20,
                                 capture_output=True, text=True)
            if negative:
                if out.returncode != 1 or out.stderr.strip() != "FAIL generated channel":
                    raise ValueError("The replay did not detect a removed needle dye")
                print("PASS negative control caught the omitted pigment multiplier")
            else:
                out.check_returncode()
                print(out.stdout.strip())


if __name__ == "__main__":
    main()
