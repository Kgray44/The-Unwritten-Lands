"""Run the complete custom expression with a mock of its engine inputs, then check the inherited graph."""
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Verdant"))
import Freshwater as water


def shader(dxc,current=False,irregular=False,shoal=False,brook=False,transfer=False,run=False,fray=False,crest=False):
    src=water.source(water.ROOT/water.INPUT)
    code=water.broken(src) if current else water.derive(src)
    stripped=code
    if current:
        for insert in (water.PACKET,water.RAPIDS,water.GLOSS,"float chips=0.,bore=0.;\n"):
            assert stripped.count(insert)==1
            stripped=stripped.replace(insert,"")
        assert stripped==water.derive(src)
        assert "ddx" not in water.PACKET and "tumbling=riverMix*" in code
    if irregular or shoal:
        code=water.shoals(src) if shoal else water.riffle(src)
        if shoal:
            assert code.count("tumbling=riverMix*activeReach*")==1
            assert code.count("shelterFilm*activeReach")==1
            assert code.split("// BedData.x is")[0]==water.riffle(src).split("float tumbling=")[0]
        assert "chopPhase" not in code and "chips" not in code and code.count(water.FACETS)==1
        assert "float2 ripple=0." in code and "ddx" not in water.FACETS
    if brook or transfer:
        code=water.capillary(src) if transfer else water.brook(src)
        assert code.count(water.POOL)==1
        if transfer:
            assert code.count(water.TRANSFER)==1 and "capillary2" not in code
            assert code.split("float width2=")[0]==water.brook(src).split("float width2=")[0]
            assert code.split("SurfaceRough=saturate(lerp(")[1]==water.brook(src).split("SurfaceRough=saturate(lerp(")[1]
        else:
            assert code.count(water.POOL_LIGHT)==1
        assert code.count(water.FACETS)==1 and "inlandSpeed" in code
        assert code.split("float3 normal = cross")[1].split("sparkle = saturate")[0]==src.split(
            "float3 normal = cross")[1].split("sparkle = saturate")[0]
        assert code.count("StormSpecular = DrySpecular")==1
        assert code.count("slope+=wadeSlope*Relief;")==1
        assert code.count("foam=saturate(foam+wadeFoam*WakeGain);")==1
    if crest:
        code=water.crests(src)
        field="lerp(saturate(CrestFill),1.,spill)"
        assert code.count(field)==1 and code.replace(field,"(.11+.89*spill)")==water.spindrift(src)
        assert water.variant(False,False,crest=True)[1](src)==code
        try:
            water.variant(False,False,fray=True,crest=True)
        except ValueError:
            pass
        else:
            raise AssertionError("conflicting author inputs")
    if fray:
        code=water.spindrift(src)
        original=code
        for extra in (water.SPINDRIFT,water.FRAY,"float flakes=0.;\n"):
            assert original.count(extra)==1
            original=original.replace(extra,"")
        assert original==water.white_run(src)
        assert code.index(water.FACETS)<code.index(water.SPINDRIFT)<code.index(water.FRAY)<code.index("float boil=")
        assert "fragment=riverMix*(1.-impactBand)" in code
        assert "w*crestPatch" in water.SPINDRIFT
        assert water.variant(False,False,fray=True)[1](src)==code
    if run:
        code=water.white_run(src)
        assert code.count(water.RUN)==code.count(water.FACETS)==1
        assert code.index("float water =")<code.index("float riverDepth =")<code.index("float swift=")
        assert code.endswith(src.replace("\r","").split("SurfaceOpacity = saturate(.10")[1])
        assert "float veil" not in code and "float poolCover" not in code
        assert "tumbling=riverMix*activeReach*" in code
        assert "lerp(baseRough,brokenGloss,riverMix)" in code
    try:
        water.derive(src+"// local edit")
    except ValueError:
        pass
    else:
        raise AssertionError("changed graph accepted")
    assert stripped.replace(water.BREAKUP,"").split(water.LIGHT)[0]==src.replace("\r","").split("SurfaceRough=saturate(baseRough")[0]
    # Same signed flow, runoff, wakes, shore, incident strikes and storm.
    assert "smoothstep(.69,1.45,-ChannelUV.x)" in code and code.count("float2 flow =")==1
    types={"PositionCm":"float3","VertexData":"float3","AreaUV":"float2","ChannelUV":"float2",
           "BedData":"float2","WindVelocity":"float3","RiverJet":"float3"}
    inputs=set(re.findall(r"\b[A-Z]\w*\b",re.sub(r"//.*","",code)))
    inputs.difference_update("SurfaceRough SurfaceNormal SurfaceOpacity Parameters CameraVector TangentToWorld StormSpecular".split())
    decl=[]
    for key in sorted(inputs):
        kind=types.get(key,"float3" if re.match(r"Wake[A-D]$|Leg(Point|Flow|Phase)\d",key) else "float")
        decl.append(f"{kind} {key};")
    body="\n".join(decl)+"""
struct Pixel { float3 CameraVector; float3x3 TangentToWorld; };
Pixel Parameters;
float3 film(out float3 SurfaceNormal,out float SurfaceRough,out float SurfaceOpacity,out float StormSpecular){
"""+code+"""
}
float4 main() : SV_Target0 {
    float3 n; float r,o,s;
    float3 c=film(n,r,o,s);
    return float4(c+n*r,o+s);
}
"""
    with TemporaryDirectory() as folder:
        file=Path(folder)/"Film.hlsl"
        file.write_text(body,encoding="utf8")
        output=file.with_suffix(".dxil")
        subprocess.run([dxc,"-T","ps_6_6","-E","main","-Fo",output,file],check=True)
        print("PASS current shader",sha256(code.encode()).hexdigest(),output.stat().st_size,"B diagnostic DXIL")
    native=water.ROOT/"Content/UnwrittenLands/Verdant/Water/M_Freshwater.uasset"
    if current:
        native=native.with_name("M_BrokenCurrent.uasset")
    if irregular:
        native=native.with_name("M_Riffle.uasset")
    if shoal:
        native=native.with_name("M_Shoals.uasset")
    if brook:
        native=native.with_name("M_Brook.uasset")
    if transfer:
        native=native.with_name("M_Capillary.uasset")
    if run:
        native=native.with_name("M_WhiteRun.uasset")
    if fray:
        native=native.with_name("M_RiffleSpray.uasset")
    if crest:
        native=native.with_name("M_RiffleCrests.uasset")
    if native.exists():
        raw=native.read_bytes().replace(b"\r",b"")
        assert raw.count(code.encode())==1
        vertex=next(x for x in (water.ROOT/water.INPUT).read_bytes().split(b"\0") if b"RingClearance=1." in x)
        assert raw.count(vertex.replace(b"\r",b""))==1
        print("PASS native surface and identical displacement")


if __name__=="__main__":
    shader(sys.argv[1])
    shader(sys.argv[1],True)
    shader(sys.argv[1],irregular=True)
    shader(sys.argv[1],shoal=True)
    shader(sys.argv[1],brook=True)
    shader(sys.argv[1],transfer=True)
    shader(sys.argv[1],run=True)
    shader(sys.argv[1],fray=True)
    shader(sys.argv[1],crest=True)
