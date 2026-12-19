"""Build a private index of measured Unreal comparisons. Always point at the original PNGs."""
from pathlib import Path
import json
import re
import sys
from html import unescape
from urllib.parse import urlsplit
from urllib.request import url2pathname

# Only pages produced by ForestWalk. Entries are optional until their paired run passes.
PAGES=(
    ("WildwoodWindows121","Into Wildwood",11,"The same walk on two Windows builds. Look along the spruce tips and the rock shelves on the right, then at the moss beneath your feet."),
    ("WildwoodWindows118","First growth",5,"The first wildflowers and grass changes on the approach. Watch the clearing ahead for deer."),
    ("WoodlandForest","Beneath the trees",14,"Drag across the litter and bare soil. The forest, rock outcrops and water changed together in this test."),
    ("WoodlandDiversity","The stream bank",26,"Compare the stepped bank edge on the right and the dark clumps on the far bank. In Divide, distant detail softened as the grid disappeared."),
    ("HighCorrieRelief","High Corrie","Headwall","The finer terrain changes the upper rock face. Both passes use the same stream. Trees and footing were generated separately."),
    ("HighCorrieHeadwall","Eroded rock","Headwall","A second erosion pass changes the ledges above the approach. Inspect the ridgeline and the rock face beneath it."),
    ("Riffle","Moving water","Riffle","Compare the spacing of reflections above the shallow gravel. Switch to the second view for a later instant."),
    ("Seepage","Hillside drainage","Divide","The heights are fixed. Soil moisture and the resulting plant communities were generated independently."),
    ("WildwoodWindows123","Spruce and soil",11,"Windows 121 and 123. Compare fine shoots along the sky with the gaps above the ground."),
    ("CorrieWindows123","Into High Corrie",11,"Check the different spruce shapes against the hill. Look to the foot of the trees for low shrubs."),
    ("IceRidge","Ice-carved skyline",11,"Follow the high saddle on the right through the approach, then visit the Divide. Both fresh islands use the same walking inputs. Each has a newly grown forest."),
    ("TorWalk","An eroded ridge",11,"Separate island generations. Follow the edge of the high slope against the sky. The walking inputs match, and each forest grows on its own terrain."),
    ("Shoals","Sheltered water","Pool","The surface response changes with flow and rock disturbance. Compare the reflection with the gravel visible beneath it."),
    ("FullCrown","Shoots and berries",11,"Look at the spruce tips above the path and the low blueberry canes in the grove. Tree and plant positions are identical."),
    ("Swale","Distance detail","Divide","Check the distant slope for regular dots, then compare the same ground from the path."),
)
def record(path,title,initial,caption):
    page=path.read_text(encoding="utf8")
    pairs=json.loads(re.search(r"^const pictures=(.*);$",page,re.M)[1])
    names=[unescape(n) for n in re.findall(r"<a id=(?:left|right)>([^<>]+)</a>",page)]
    timing=re.findall(r"<b>([\d.]+) ms</b> · GPU ([\d.]+) ms",page)
    live="Windows Development" in page
    assert len(timing)==len(names)==2 and all(n.startswith("Windows ")==live for n in names)
    if isinstance(initial,str):
        initial=next(i for i,f in enumerate(pairs) if f[0]==initial)
    assert 0<=initial<len(pairs)
    for name,a,b in pairs:
        assert name and a!=b
        for source in (a,b):
            parts=urlsplit(source)
            assert parts.scheme=="file" and not parts.netloc
            p=Path(url2pathname(parts.path))
            assert p.is_file() and p.suffix==".png" and p.parent.name==("Windows" if live else "WindowsEditor")
    return dict(title=title,start=initial,caption=caption,frames=pairs,names=names,timing=timing,
                source=path.name,kind="Windows Development" if live else "Editor study")

def build(root):
    data=[record(root/(stem+".html"),*spec) for stem,*spec in PAGES if (root/(stem+".html")).is_file()]
    assert data and data[0]["kind"]=="Windows Development"
    html=Path(__file__).with_suffix(".html").read_text(encoding="utf8")
    (root/"VerdantWalk.html").write_text(html.replace("/*PAIRS*/",json.dumps(data).replace("<",r"\u003c")),encoding="utf8")
    print([(d["title"],len(d["frames"]),d["frames"][d["start"]][0]) for d in data])

if __name__=="__main__":
    build(Path(sys.argv[1]))
