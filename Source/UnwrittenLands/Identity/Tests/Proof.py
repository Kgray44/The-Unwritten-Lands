"""Build a private, offline comparison from a successful IW01 standalone route.

No pixel synthesis, grading, or changes to the original screenshots.
"""
from pathlib import Path
import argparse
import json
import re
import struct


def admission(log: Path):
    candidates = []
    for path in log.parent.glob("window-identity-*.json"):
        data = json.loads(path.read_text(encoding="utf-8-sig"))
        if data["job"] == log.stem:
            candidates.append(data)
    if len(candidates) != 1:
        raise ValueError("Expected one Identity receipt for this game log")
    receipt = candidates[0]
    if (receipt.get("outcome") != "released" or receipt.get("code") != 0 or
            receipt.get("childCode") != 0 or receipt.get("contended") is not False or
            receipt.get("owner") != "identity" or not re.fullmatch("[0-9a-f]{40}", receipt.get("revision", ""))):
        raise ValueError("Incomplete or contended run")
    return receipt["revision"]


def checked_trace(profile: Path, log: Path, restart: bool):
    trace = log.read_text(encoding="utf8", errors="replace")
    if not re.search(rf"IW01 PASS restart={int(restart)} travel=[\d.]+ steps=\d+", trace):
        raise ValueError("Missing gameplay PASS")
    if any(term in trace for term in ("IW01 FAIL", "Fatal error:", "Ensure condition failed:")):
        raise ValueError("Inspect failed run")
    commands = [line for line in trace.splitlines() if "LogInit: Command Line:" in line]
    paths = [p for line in commands for p in re.findall(r'(?i)-userdir="?([^"\s]+)', line)]
    if not paths or any(Path(p).resolve() != profile.resolve() for p in paths):
        raise ValueError("Wrong profile")
    if restart and "IW01 rain hair=" not in trace:
        raise ValueError("Missing rain measurement")
    if not restart and "IW01 PASS rejected stale world" not in trace:
        raise ValueError("Missing world check")
    return admission(log)


def frames(profile: Path, log: Path, restart=None):
    if not profile.name.startswith("IdentityTest-") or profile.is_symlink():
        raise ValueError("Expected a private IdentityTest-... profile")
    revision = checked_trace(profile, log, False)
    if restart and checked_trace(profile, restart, True) != revision:
        raise ValueError("Restart used different code")
    dirs = list(profile.rglob("Trail-before.png"))
    if len(dirs) != 1:
        raise ValueError("Need one fresh trail sequence")
    root = dirs[0].parent
    labels = ["Face-before", "Face-after", "Full-before", "Full-after", "Trail-before",
              "Trail-after", "Hat", "Walk", "First", "Book", "Outfits", "Pack"]
    if restart:
        labels += ["Restart", "Return-walk", "Showers", "Rain-front", "Rain-right", "Rain-left",
                   "Rain-harbour", "First-restart"]
    sizes = {}
    for name in labels:
        with (root / (name + ".png")).open("rb") as f:
            if f.read(8) != b"\x89PNG\r\n\x1a\n":
                raise ValueError(name)
            f.seek(16)
            sizes[name] = struct.unpack(">II", f.read(8))
    for a, b in zip(labels[:6:2], labels[1:6:2]):
        if sizes[a] != sizes[b]:
            raise ValueError("Mismatched frame sizes")
    return root, revision


PAGE = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Windward · Wardrobe trials</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0a1a1e;color:#fbf4e0;font:16px/1.5 system-ui}
main{margin:auto;width:min(95vw,1480px);padding:3vh 0}small{color:#eac78a;letter-spacing:.16em;
font-size:12px;font-weight:600}h1{font:normal clamp(34px,5vw,52px)/1.1 Georgia;margin:10px 0}
p{color:#c5d9da;margin:8px 0}nav{display:flex;flex-wrap:wrap;gap:10px;margin:18px 0}
button{background:none;color:inherit;border:1px solid #486366;padding:7px 14px;cursor:pointer;font:inherit}
button[aria-pressed=true]{color:#10242a;background:#eac78a;border-color:#eac78a}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:16px}figure{margin:0}img{display:block;width:100%}
figcaption{margin:10px 0;color:#eac78a}a:focus-visible,button:focus-visible{outline:3px solid white}
@media(max-width:850px){.grid{grid-template-columns:1fr}}#film{width:min(100%,1060px);margin-top:18px}
</style><main><small>THE UNWRITTEN LANDS &nbsp; / &nbsp; IW01 &nbsp; / &nbsp; UE 5.9 &nbsp; / &nbsp; GIT_HEAD</small>
<h1>Changing for the trail</h1><p>Windward · Development Editor game · scripted input · 24 Hz simulation</p>
<nav id="tabs" aria-label="Compare"></nav><div class="grid" id="shots"></div>
<p>Open any frame at its original resolution. Time, hair, wind and exposure continue between views.</p>
<section id="motion" hidden><h2>Back on the trail</h2>
<button id="play">Replay stride</button> <span>48 frames · silent · playback depends on the browser</span>
<img id="film" alt="Sprint in the applied outfit"></section></main>
<script>
const pairs=[
["Portrait","Face-before","Wren","Face-after","Ash"],
["Clothing","Full-before","Ridge tunic and juniper cloak","Full-after","Base jacket, black boots, madder cloak and Ferry felt"],
["In play","Trail-before","Arrival","Trail-after","Applied on the same explorer"],
["Inspection","Hat","Turned shoulder view","Pack","Trail pack and cloak from behind"],
["Wardrobe","Book","Fitting","Outfits","Two named combinations"],
["Perspective","First","First person","Walk","Third person"]];
if(HAS_RESTART) pairs.push(
 ["Next walk","Restart","On return","Return-walk","The saved look on a later walk"],
 ["Rain","Showers","Wearing Heath","Rain-harbour","Trying on Harbour again"],
 ["Wet fit","Rain-right","Right temple","Rain-left","Left temple"],
 ["Wet portrait","Face-after","Ash in dry weather","Rain-front","Ash wearing Ferry felt in rain"]);
function compare(pair,btn){
 for(const child of tabs.children) child.setAttribute("aria-pressed",String(child===btn));
 shots.replaceChildren();
 for(const i of [1,3]){
  const figure=document.createElement("figure"),a=document.createElement("a");
  const img=new Image(),caption=document.createElement("figcaption");
  img.src=a.href=pair[i]+".png";img.alt=caption.textContent=pair[i+1];
  a.append(img);figure.append(a,caption);shots.append(figure);
 }
}
for(const pair of pairs){
 const btn=document.createElement("button");btn.textContent=pair[0];btn.onclick=()=>compare(pair,btn);tabs.append(btn);
}
tabs.firstChild.click();
if(HAS_FILM){
 motion.hidden=false;
 const url=i=>"Stride-"+String(i).padStart(3,"0")+".png";
 film.src=url(0);
 play.onclick=async()=>{
  play.disabled=true;
  try{
   const images=Array.from({length:48},(_,i)=>{const im=new Image();im.src=url(i);return im});
   await Promise.all(images.map(im=>im.decode()));
   for(const im of images){film.src=im.src;await new Promise(done=>setTimeout(done,1000/24))}
  }finally{play.disabled=false}
 };
}
</script></html>"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("log", type=Path)
    parser.add_argument("--restart", type=Path)
    args = parser.parse_args()
    folder, revision = frames(args.profile, args.log, args.restart)
    film = all((folder / f"Stride-{i:03d}.png").is_file() for i in range(48))
    target = folder / ("Wardrobe-return.html" if args.restart else "Wardrobe.html")
    with target.open("x", encoding="utf8") as f:
        f.write(PAGE.replace("HAS_FILM", str(film).lower())
                    .replace("GIT_HEAD", revision[:12])
                    .replace("HAS_RESTART", str(bool(args.restart)).lower()))
    print(target)
