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
    ("CorrieWindows126","High Corrie · young trees",7,"Windows 125 and 126. Look at the sunlit ground just left of the white trunk on the right. Step back three views for seedlings on both sides of the path."),
    ("WildwoodWindows126","Wildwood · young trees",2,"Windows 125 and 126. Follow the woodland path and check the shaded gaps beyond the grass."),
    ("RidgeWindows126","Ridge · young trees",2,"Windows 125 and 126. Compare the coastal approach. The new trees are sparse here."),
    ("Overnight123","Wildwood overnight",11,"Windows 117 and 123. Follow the right-hand outcrop, spruce silhouettes and the low plants along the path. The island and the walking route match."),
    ("WildwoodWindows125","Wildwood · forest floor",11,"Windows 124 and 125. Follow the path under the branches and compare the litter between the grass stems."),
    ("CorrieWindows125","Corrie · forest floor",11,"Windows 124 and 125. Compare the soil in shadow and the exposed ground uphill."),
    ("RidgeWindows125","Ridge · forest floor",11,"Windows 124 and 125. Look between the trees as you approach the rock wall."),
    ("RidgeWindows124","Wildwood and the ridge",11,"Two separate destinations in Windows 124. Compare the slope above the trail and the tree line against the sky."),
    ("WildwoodSoil","Wildwood floor",11,"Two ordinary editor visits before and after the forest floor change. Look at the approach and the return under the trees."),
    ("CorrieSoil","High Corrie floor",11,"The same destination before and after the woodland floor update. Follow the ground between the grasses."),
    ("RidgeSoil","Ridge floor",11,"The unrefined Ridge approach and return on the same island. Compare the ground in the shade."),
    ("CorrieYoung","Corrie · young trees",0,"Ordinary editor approach before and after young fir and hemlock. Look under the tall trees on the left. Cape movement varies between runs."),
    ("WildwoodYoung","Wildwood · young trees",2,"The same forest and path. Small trees are scattered under the canopy away from the open track."),
    ("RidgeYoung","Ridge · young trees",2,"The young trees are sparse on this approach. Look beyond the rocks on the right."),
    ("RidgeSites","Ridge · off the path","Hillside","One visit, two moments at each site. Inspect the steeper ground, the tree line and the river bend."),
    ("CorrieSites","Corrie · off the path","River bend","Two moments per site. Follow the light across the water, then look up the wooded slope."),
    ("WildwoodSites","Wildwood · off the path","Under the canopy","Two moments per site. Compare the open grove with a stand of trees, then follow the meadow edge."),
    ("CorrieShoots","Corrie · four conifers","Layer hemlock","A single visit. Inspect the silhouettes and the movement of each kind of young conifer."),
    ("SunNoon","Grass · midday light",11,"Original grass and the lighter experimental blades. Check the left patch above the trail, then step back to the boulder."),
    ("SunCloud","Grass · overcast light",11,"The same pair under cloud. Compare how much soil shows between blades on the open slope."),
    ("GrassNoon","Grass · noon",11,"Experimental grass at midday. Watch for dark clumps on the left and see how fine blades taper close up."),
    ("GrassCloud","Grass · cloud",11,"The same two meshes under cloud cover. Grass placement and character footing are unchanged."),
    ("Daylight","Midday and cloud",11,"The same Wildwood walk with a high sun and then a dry cloud layer. The host controls the lighting in both editor runs."),
    ("RidgeJourney","Ridge approach",11,"Ordinary menu journeys in the editor. The same walking inputs lead across different terrain in Wildwood and Wildwood Ridge."),
    ("RidgeCoarse","Glacial shoulders",11,"The large landforms change while both meshes use four-metre ground spacing beyond the creek. Compare the high notch and the nearer saddle."),
    ("RidgeDetail","Rock detail",11,"The same glacial formation with and without the finer surface. Check the contact at the skyline, then compare the Divide."),
    ("RidgeGrass","Path shoulder",11,"Follow the open ground right of the trail. The second walk admits thin patches where daylight reaches damp ground."),
    ("RiffleSpray","Riffle · shorter foam trails","Riffle · 20","Press Play current to compare the two camera passes. The long white loops break up, but the water also looks calmer. The last three views retain strong glare."),
    ("LowRun","Wildwood · across the riffle","Riffle · 24","The same low camera pass with original and new water. Step through Riffle 00 to 48 to follow the reflection across the stream. The walker stays on the trail."),
    ("CorrieRun","Corrie · broken current","Riffle","Original water and an editor test restricted to shallow, fast runs. Compare the streaks of reflected sky with the gravel beneath them."),
    ("WildwoodRun","Wildwood · broken current","Riffle","Inspect the moving reflection at the riffle, then switch to Pool to compare the calmer surface."),
    ("CorrieWater127","Corrie · pool glare","Pool","Original water and the Capillary study. Glare spreads at the pool even though it recedes at the riffle."),
    ("WildwoodWater127","Wildwood · gravel and current","Riffle","Original water and the Capillary study. Check the bright ribbon of light over the gravel."),
    ("HighCapillary","Corrie · shallow riffle","Riffle","Two editor studies. Look for broken light across the riffle and the dark edge of the far boulder at the pool."),
    ("WildwoodCapillary","Wildwood · pool reflection","Pool","Compare Shoals with the filtered ripples. The stones below the glare remain visible."),
    ("HighBrook","Corrie · stream glare","Riffle","Two experimental surfaces. The riffle loses some glare. Switch to Pool to see the altered reflection beneath the rock."),
    ("WildwoodBrook","Wildwood · stream glare","Pool","The same change broadens the glare over the gravel. This material remains experimental."),
    ("RidgeMassif","Ridge · fracture study",11,"Look at the dark parallel streaks on the right. Select Divide to see how the cracks repeat across separate hills. Experimental."),
    ("CuestaMassif","Bedrock · steep slope",11,"Same experimental cliff material on the alternate ridge. The sharp grassy lip crosses the rock in both views."),
    ("WildwoodNeedles","Wildwood · small ferns","Under the canopy","Compare the small ferns to the left of the boulder. The clearing still looks bare. The plants in this study are experimental."),
    ("WildwoodFeet","Seedlings at ground level","Spruce seedling","Two moments from the same experiment. Look at the centre, where the grass nearly hides a young spruce. Select Shade fern for a second close view."),
    ("CorrieNeedles","Corrie · shade plants","Hillside","Compare scattered growth on the slope with the view under the canopy. Most of the existing ground cover remains unchanged."),
    ("RidgeNeedles","Ridge · shade plants","Under the canopy","Inspect the ground between the trees and the bases of the birches. Both photographs use the same tree positions."),
    ("ShelfCompare","Ridge · bedrock ledges",11,"Two fresh islands, each with its own forest. Inspect the tilted ledges above the path, then select Divide for the distant view."),
    ("HighShoals","High Corrie water","Riffle","Compare two surface treatments on the same water. Inspect the shallow riffle and the spill around the second boulder."),
    ("UnderstoryFir","New growth","Hemlock","The same young trees under two shoot profiles. Check the needles against the ground and the silhouette against the sky."),
    ("UnderstoryNorth","Young firs in High Corrie","Fir","Same tree positions in both views. Check the gaps between young branches and the grass at their feet."),
    ("OrganicFloor","Woodland soil","Spruce litter","Inspect the floor under spruce and broadleaf trees. The Grove shows open ground with little litter from the canopy."),
    ("OrganicCorrie","High Corrie soil","Broadleaf litter","The same soil comparison on a separate forest and river system."),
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
    sequence="14 simulation steps between photographs" in page
    assert len(timing)==(1 if sequence else 2) and len(names)==2
    assert all(n.startswith("Windows ")==live for n in names)
    if sequence:
        assert not live and names[1]=="14 frames later"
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
    steps=[int(f[0].split()[-1]) for f in pairs if f[0].startswith("Approach ")]
    cadence=steps==[820,857,886,907,928,949,970,991,1012,1033,1054,1075]
    riffle=[i for i,row in enumerate(pairs) if row[0].startswith("Riffle · ")]
    if riffle:
        assert cadence and riffle==list(range(12,25))
        assert [pairs[i][0] for i in riffle]==[f"Riffle · {t:02}" for t in range(0,49,4)]
    fixed=[i for i,row in enumerate(pairs) if row[0].startswith("Current · ")]
    if fixed:
        assert riffle and fixed==list(range(25,38))
        assert [pairs[i][0] for i in fixed]==[f"Current · {t:02}" for t in range(13)]
    return dict(title=title,sequence=sequence,cadence=cadence,glide=bool(riffle),fixed=bool(fixed),start=initial,caption=caption,frames=pairs,names=names,timing=timing,
                source=path.name,kind="Windows Development" if live else "Editor study")

def build(root):
    data=[record(root/(stem+".html"),*spec) for stem,*spec in PAGES if (root/(stem+".html")).is_file()]
    data.sort(key=lambda item:item["kind"]!="Windows Development")
    assert data and data[0]["kind"]=="Windows Development"
    html=Path(__file__).with_suffix(".html").read_text(encoding="utf8")
    (root/"VerdantWalk.html").write_text(html.replace("/*PAIRS*/",json.dumps(data).replace("<",r"\u003c")),encoding="utf8")
    print([(d["title"],len(d["frames"]),d["frames"][d["start"]][0]) for d in data])

if __name__=="__main__":
    build(Path(sys.argv[1]))
