import ast
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class WoodOcclusionSource(unittest.TestCase):
    def test_author_exact_wood(self):
        src=(ROOT/"Tools/WildwoodStudio/AuthorStudioWoodOcclusion.py").read_text()
        fresh=(ROOT/"Tools/WildwoodStudio/VerifyStudioWoodOcclusion.py").read_text()
        ast.parse(src);ast.parse(fresh)
        for token in ("SOURCE_MODEL","delete_triangles_by_material_id","removed==n","compact_mesh(dm)","sparse.get(-1,0)==excluded","histogram(dm)=={0:original[0]}","verify_wood_source_build_settings","PRIVATE_EXACT_TREE_SOURCE_COPY","publication_authority"):
            self.assertIn(token,src)
        self.assertIn("verify_wood_distance_field",fresh)
        native=(ROOT/"Source/CanopyReview/Private/StudioWoodReadback.cpp").read_text()
        for token in ("VerifyWoodSourceBuildSettings","GetSourceModel(0).BuildSettings","DistanceFieldResolutionScale","bGenerateDistanceFieldAsIfTwoSided","STUDIO_WOOD_SOURCE_BUILD"):
            self.assertIn(token,native)
        self.assertNotIn("u.get_editor_subsystem",src)
        self.assertIn("proof is True",fresh)
    def test_runtime_scoped_no_visible_or_collision(self):
        src=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWoodOcclusion.h").read_text()
        native=(ROOT/"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp").read_text()
        for token in ("StudioWoodOcclusionTrial","IsUnattended","GetNetMode()!=NM_Standalone","HW->GetInt()!=0","SetHiddenInGame(true)","SetRenderInDepthPass(false)","bCastHiddenShadow=false","SetVisibleInRayTracing(false)","SetAffectIndirectLightingWhileHidden(true)","ECollisionEnabled::NoCollision","SupportsDistanceFieldRepresentation","IsVisibleInLumenScene"):
            self.assertIn(token,src)
        self.assertIn("WoodOcclusionRequested()&&Mature(Group.Kind)",native)
        self.assertIn("SamePose(Actual,Poses[J])",native)
if __name__=="__main__":unittest.main()
