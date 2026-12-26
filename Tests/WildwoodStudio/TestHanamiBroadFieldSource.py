from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
S=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class BroadFieldSource(unittest.TestCase):
    def test_final_append_and_caps(self):
        art=(S/"ForestArt.h").read_text(encoding="utf-8")
        self.assertIn("HanamiBroadField&&!farOnly)AppendHanamiBroadField",art)
        self.assertLess(art.rindex("AppendHanamiMeadowV9Phase(plan"),art.rindex("AppendHanamiBroadField(plan"))
        self.assertIn("const auto Old=Plan.Items;",art)
        self.assertIn("Q.Kind==Role::Grass&&std::hypot",art)
        self.assertIn("Habitat(X+OX,Y+OY,Q)>=E::OpenMinimumOpportunity",art)
        self.assertIn("std::abs(Q.HeightM-Plane)<=.035",art)
        self.assertIn("Plan.Items.insert(Plan.Items.end(),Pending.begin(),Pending.end())",art)
        policy=(S/"HanamiBroadField.h").read_text()
        for token in ("RootCap=640","NearTriangleCap=1600000","TallTriangleCap=90000","MinSeparationM=.18","PerPatchMinimum=96","PilotTile"):
            self.assertIn(token,policy)
    def test_natural_scope_and_aggregate_budget(self):
        h=(S/"HanamiBroadField.h").read_text()
        a=(S/"ForestArt.h").read_text(encoding="utf-8")
        r=(S/"StudioRoute.h").read_text()
        w=(S/"StudioWorld.cpp").read_text(encoding="utf-8")
        for t in ("TotalRoots=9*RootCap","TotalNear=9*NearTriangleCap","TotalTall=9*TallTriangleCap","OuterTiles=16","RemainingOuter","MinSeparationM*MinSeparationM"):
            self.assertIn(t,h)
        for t in ("Natural?32:20","Jitter=Natural?.118:0.","GlobalNatural.CanPlace","PendingNatural.CanPlace","PendingNatural.Add","HanamiFieldOuterLimits"):
            self.assertIn(t,a)
        self.assertIn("HanamiBroadFieldScope()&&FParse::Param(Args,TEXT(\"StudioHanamiBroadNatural\"))",r)
        self.assertIn("-NaturalField-",r)
        self.assertIn("HanamiNaturalCoreBudgets.Find(Key)",w)
        self.assertIn("HanamiBroadField::RemainingOuter(CoreRoots,CoreNear,CoreTall)",w)
        self.assertIn("Actual>FieldLimit.Roots||NearTriangleUpper>FieldLimit.Near||TallTriangleUpper>FieldLimit.Tall",w)
    def test_native_separate_budgets(self):
        native=(S/"ForestArtNative.cpp").read_text(encoding="utf-8")
        header=(S/"HanamiBroadField.h").read_text()
        self.assertIn("Total-Sward-Field>OrdinaryCap",header)
        self.assertIn("Field<=RootCap&&Near<=NearTriangleCap&&Tall<=TallTriangleCap",header)
        self.assertIn("FieldScope=FieldCount>0&&HanamiBroadFieldScope()",native)
        self.assertIn("FieldCount==Plan.HanamiFieldRoots",native)
        self.assertIn("FieldNear==Plan.HanamiFieldNearTriangles",native)
        self.assertIn("FieldTall==Plan.HanamiFieldTallTriangles",native)
        self.assertIn("Pair.Value<HanamiBroadField::PerPatchMinimum",native)
        self.assertIn("STUDIO_HANAMI_BROAD_FIELD_ADMISSION",native)
        self.assertNotIn("Plan.Items.size()-SwardCount>TileBudget",native)
        self.assertIn("!Out.Components.IsEmpty()||!Root.IsRegistered()||Root.GetOwner()!=&Owner",native)
    def test_actual_native_scope_and_geometry(self):
        route=(S/"StudioRoute.h").read_text()
        self.assertIn("HanamiOpenMeadowWalkScope()&&HanamiMeadowEcotoneScope()",route)
        self.assertIn("-BroadField-",route)
        scope=route.split('inline bool HanamiBroadFieldScope()',1)[1].split('inline bool HanamiThe8CResearchScope()',1)[0]
        for flag in ('StudioHanamiMeadowSurface','StudioHanamiHabitatMosaic','StudioHanamiMappedPigment','StudioHanamiPhysicalGroundRelief'):
            self.assertIn(flag,scope)
        self.assertIn('TEXT("StudioHanamiBroadField")',route.split('inline bool LocalPreviewCommandScope()',1)[1])
        native=(S/"ForestArtNative.cpp").read_text(encoding="utf-8")
        self.assertIn("Group.Field?HanamiBroadField::Find",native)
        self.assertIn("Art->GetNumTriangles(0))>FieldSource->Triangles",native)
        self.assertIn("STUDIO_HANAMI_BROAD_FIELD_BATCH",native)
        self.assertIn("FieldSource->Tall?4200:2300",native)
        world=(S/"StudioWorld.cpp").read_text(encoding="utf-8")
        self.assertIn("RouteCrowns.HanamiBroadField=false",world)
        self.assertIn("STUDIO_HANAMI_BROAD_FIELD_TILE",world)
        self.assertLess(world.index("STUDIO_HANAMI_BROAD_FIELD_TILE"),world.index("Tiles.Add(Key,MoveTemp(Tile))"))
if __name__=="__main__":unittest.main()
