import hashlib,json,tempfile,unittest
from pathlib import Path
from ArtEvidence import inspect_art,GROUND_ROLES
from TestArtEvidence import CROWNS,TREE,FERN
class GroundArtEvidence(unittest.TestCase):
    def test_exact_ground_roles_in_existing_tile_totals(self):
        # Parser-only synthetic fixture. Not actual native evidence and no
        # installed receipt. Existing CROWN/TREE/FERN data stays unchanged.
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent) as td:
            receipt=Path(td)/"synthetic.json";records=[];source_lines=[]
            for i,(asset,variants) in enumerate(GROUND_ROLES):
                for v,variant in enumerate(variants):
                    path=f"/Game/Foundry/StudioGroundArtCC0/{asset}/StaticMeshes/{asset}_2k_{asset}_{variant}"
                    mat=f"/Game/Foundry/StudioGroundArtCC0/{asset}/Materials/M_{asset}.M_{asset}"
                    records.append([path,mat,.4,.4,.4,0.,101+i+v,1])
                    source_lines.append(f"STUDIO_GROUND_ACCENT_SOURCE role={20+i} variant={v} mesh={path} material={mat} triangles={101+i+v} opaque=1 rooted={int(i!=0)}")
            receipt.write_text(json.dumps({"status":"APPROVED_PRIVATE_GROUND_ART_NATIVE_TRIAL_PENDING_RENDER","manifest_sha256":"d745f347f400ec740e8715f01b43c92dc65df5c20a08bba094f1539eb3e8a620","runtime_release_authority":False,"records":records}),encoding="utf8")
            h=hashlib.sha256(receipt.read_bytes()).hexdigest()
            prefix=f"STUDIO_GROUND_ART_TRIAL admitted=13 fresh_receipt_sha256={h} actual_visual_pending=1\n"+"\n".join(source_lines)+"\n"
            branch=records[1][0];tuft=records[3][0];broad=records[8][0]
            draws=f"STUDIO_ART_BATCH tile=-1,2 role=20 variant=1 source={branch} count=1 interaction=0\n"
            draws+=f"STUDIO_GROUND_ACCENT_ROOTED_BATCH role=21 variant=0 count=3 heel_z=0.0 height=12.0 heel_x=0.0 heel_y=0.0 wpo=1\nSTUDIO_ART_BATCH tile=-1,2 role=21 variant=0 source={tuft} count=3 interaction=1\n"
            draws+=f"STUDIO_GROUND_ACCENT_ROOTED_BATCH role=22 variant=0 count=2 heel_z=0.0 height=12.0 heel_x=0.0 heel_y=0.0 wpo=1\nSTUDIO_ART_BATCH tile=-1,2 role=22 variant=0 source={broad} count=2 interaction=1\n"
            near=FERN.replace("STUDIO_ART_TILE",draws+"STUDIO_ART_TILE").replace("instances=6","instances=12").replace("rooted=6","rooted=11").replace("placements=6","placements=12")
            near=near.replace("STUDIO_ART tile","STUDIO_GROUND_ACCENT_TILE tile=-1,2 branch=1 tuft=3 broadleaf=2 admitted=6 rejected=1 pending_visual=1\nSTUDIO_ART tile")
            raw=CROWNS+prefix+TREE+near+near
            def checked(text):return inspect_art(text,production=True,ground_art_receipt=receipt)
            out=checked(raw)
            self.assertEqual(out["unique_roles"],{"Spruce":2,"Fern":6,"GroundBranch":1,"GroundTuft":3,"GroundCelandine":2})
            self.assertEqual(out["repeat_visits"],1);self.assertEqual(out["native_contact_counts"]["rooted"],11)
            self.assertEqual(out["actual_ground_art_tiles"]["rendered_motion_contact"],"NOT_RUN")
            for bad in (raw.replace(branch,tuft),raw.replace("material="+records[3][1],"material="+records[8][1]),raw.replace("triangles=101 opaque","triangles=100 opaque"),raw.replace("admitted=6 rejected=1","admitted=7 rejected=1"),
                        raw.replace("role=20 variant=1 source="+branch+" count=1 interaction=0","role=20 variant=1 source="+branch+" count=1 interaction=1"),
                        raw.replace("role=21 variant=0 count=3 heel_z","role=21 variant=0 count=4 heel_z"),
                        raw.replace(source_lines[0],source_lines[0]+"\n"+source_lines[0]),raw.replace(source_lines[0],""),
                        raw.replace("instances=12","instances=11"),
                        raw+near.replace("ids=4567","ids=1111"),raw+near.replace("rejected=1","rejected=2"),
                        raw.replace("STUDIO_GROUND_ACCENT_TILE tile=-1,2","STUDIO_GROUND_ACCENT_TILE tile=-2,2"),
                        raw.replace("STUDIO_GROUND_ACCENT_ROOTED_BATCH","UNRELATED"),raw.replace(h,"0"*64)):
                with self.assertRaises(ValueError):checked(bad)
            with self.assertRaises(ValueError):inspect_art(raw,production=True)
            with self.assertRaises(ValueError):inspect_art(raw,ground_art_receipt=receipt)
            with self.assertRaises(ValueError):inspect_art(CROWNS+TREE+near,production=True)
            self.assertEqual(inspect_art(CROWNS+TREE+FERN)["unique_roles"],{"Spruce":2,"Fern":6})
            # Real-owner conversion metadata is bound to generic registered
            # new batch counts, separate from spare capacity; no fake extra IDs.
            replacement="STUDIO_GROUND_ACCENT_REPLACEMENT tile=-1,2 id=123456789abcdef0 old_role=5 old_variant=2 new_role=21 new_variant=0 xy_m=-2.00000,34.00000 old_scale=1.000000 new_scale=1.020000 same_root=1 native=1"
            varied=raw.replace("STUDIO_ART_BATCH tile=-1,2 role=21",replacement+"\nSTUDIO_ART_BATCH tile=-1,2 role=21").replace("admitted=6 rejected=1 pending_visual=1","admitted=6 rejected=1 pending_visual=1 added=5 replacements=1")
            self.assertEqual(checked(varied)["actual_ground_art_tiles"]["actual_unique_visual_substitutions"],1)
            for invalid in (varied.replace("old_role=5","old_role=6"),varied.replace("new_scale=1.020000","new_scale=2.0"),varied.replace("replacements=1","replacements=2"),varied.replace("same_root=1","same_root=0"),varied.replace(replacement,replacement+"\n"+replacement)):
                with self.assertRaises(ValueError):checked(invalid)

if __name__=="__main__":unittest.main()
