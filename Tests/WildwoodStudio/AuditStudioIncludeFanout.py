"""Read-only tracked source graph. Counts local resolved includes, not UBT/PCH or engine-generated dependencies."""
import argparse, collections, json, posixpath, re, subprocess
from pathlib import Path
ROOT="Source/UnwrittenLands/"
HEADERS=("Horizon.h","StudioTerrain.h","StudioAdaptiveField.h","StudioAdaptiveMesh.h","ForestArt.h","StudioRosewaterLayout.h","HanamiMappedBiome.h","StudioRoute.h","StudioHanamiPreview02Native.h","StudioHanamiPreview02Contract.h","StudioHanamiSpringFloorScope.h","StudioMixedForestWalk.h","StudioMixedRoutePhysicalPlan.h","StudioMixedWalkDiagnostics.h")
def git(repo,*args):
    p=subprocess.run(["git","-C",str(repo),*args],check=True,stdout=subprocess.PIPE,encoding="utf8",errors="replace")
    return p.stdout
def audit(repo,rev,log=None):
    paths=set(git(repo,"ls-tree","-r","--name-only",rev,ROOT).splitlines())
    aliases=collections.defaultdict(list)
    for p in paths:aliases[posixpath.basename(p)].append(p)
    reverse=collections.defaultdict(set); ambiguous=0
    for line in git(repo,"grep","-n","-E",r"^\s*#\s*include\s*[\"<]",rev,"--",ROOT).splitlines():
        m=re.match(r'[^:]+:(.*?):\d+:.*?#\s*include\s*["<]([^">]+)[">]',line)
        if not m:continue
        p,inc=m.groups()
        candidates=[posixpath.normpath(posixpath.join(posixpath.dirname(p),inc)),ROOT+inc]
        target=next((x for x in candidates if x in paths),None)
        if not target and "/" not in inc:
            if len(aliases[inc])==1:target=aliases[inc][0]
            elif len(aliases[inc])>1:ambiguous+=1
        if target:reverse[target].add(p)
    def users(p):
        found={p}; queue=[p]
        while queue:
            for u in reverse[queue.pop()]:
                if u not in found:found.add(u);queue.append(u)
        return found-{p}
    steps=[]
    if log:
        steps=re.findall(r"\[\d+/\d+\] Compile \[x64\] ([^\r\n ]+\.cpp)",Path(log).read_text(encoding="utf8",errors="replace"))
    rows={}
    for name in HEADERS:
        path=ROOT+name if ROOT+name in paths else ROOT+"WildwoodStudio/"+name
        if path not in paths:continue
        cpp=sorted(p for p in users(path) if p.endswith(".cpp"))
        rows[name]={"direct_files":len(reverse[path]),"direct_cpp":sum(p.endswith(".cpp") for p in reverse[path]),"transitive_cpp":len(cpp),"observed_native_cpp":len(set(steps)&{posixpath.basename(p) for p in cpp}) if log else None,"cpp":cpp}
    return {"revision":git(repo,"rev-parse",rev).strip(),"resolved_source_only":True,"ambiguous_local_include_names":ambiguous,"observed_compile_rows":len(steps),"headers":rows}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--repo",type=Path,default=Path(__file__).resolve().parents[2]);p.add_argument("--rev",default="HEAD");p.add_argument("--compile-log",type=Path)
    args=p.parse_args();print(json.dumps(audit(args.repo,args.rev,args.compile_log),indent=2))
