"""Run from repository root. Offline SM6 harness, not the editor or a GPU benchmark."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
from Tools.FootSoil import PINS, contact, layer
from Tools.Performance.Soil.ShaderTrial import HEADER, reconstruct
from Tools.StoneDetail import STONE
from Tools.Verdant.Aesthetica import Bake, Bedrock, Distance, Escarpment, Fissure, Ridge, Surfaces, Watershed
from Tools.Verdant.Aesthetica import Catchment, Facies, Fracture, Humus, Joints, LitterLayer
from Tools.Verdant.Aesthetica import BermLayer, DriftLayer, SodLayer, StoneSeat, Understory, SwaleLayer, Mulch, Headwall
from Tools.Verdant.Aesthetica import Massif, Colluvium, Ecotone, ForestFloor

F1 = json.loads(Path(Bake.__file__).with_name("F1.json").read_text())
F2 = json.loads(Path(Bake.__file__).with_name("F2.json").read_text())
SOURCE = {"Gneiss": STONE, "Duff": contact(reconstruct("StreamDeposits"), "M_StreamDeposits")}


class SurfaceTests(unittest.TestCase):
    def test_understory(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        litter = LitterLayer.derive(Catchment.derive(Fracture.derive(cliff)))
        parent = DriftLayer.derive(litter)
        with self.assertRaises(ValueError):
            Understory.derive(litter)
        candidate = Understory.derive(parent)
        self.assertEqual(candidate.count("VlPigment.SampleGrad"),2)
        self.assertEqual(candidate.count("VlField.SampleGrad"),2)
        self.assertEqual(candidate.split("float reservoir =")[1],parent.split("float reservoir =")[1])
        self.assertEqual(candidate.split("float vlPick")[1].split("float vlAngle")[0],
                         parent.split("float vlPick")[1].split("float vlAngle")[0])
        self.assertIn("vmBlend = vmGround*vlHay",candidate)
        self.assertIn("vmGround = step(.5,HumusCover)",candidate)
        self.assertNotIn("ddx",Understory.PATCH)

    def test_berm(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        cover = Catchment.derive(Fracture.derive(cliff))
        litter = LitterLayer.derive(cover)
        stock = DriftLayer.derive(litter)
        for bad in (cover,litter,stock+"// changed"):
            with self.assertRaises(ValueError):
                BermLayer.derive(bad)
        derived = BermLayer.derive(stock)
        restored = derived.replace(BermLayer.PATCH,"").replace(BermLayer.REDUCED,BermLayer.PEBBLES)
        self.assertEqual(restored,stock)
        self.assertEqual(derived.count("VoField.SampleGrad(VgFieldSampler"),2)
        self.assertLess(derived.index(BermLayer.PATCH),derived.index("float reservoir ="))
        self.assertLess(derived.index("float2 voX = ddx"),derived.index("if (voBed>0.)"))
        self.assertEqual(derived.split("float2 printDelta=")[1],stock.split("float2 printDelta=")[1])

    def test_headwall(self):
        rock = Surfaces.derive("Gneiss",SOURCE["Gneiss"])
        mineral = Headwall.foliation(rock)
        self.assertNotIn("ddx(height)",mineral)
        self.assertNotIn("ddy(height)",mineral)
        self.assertEqual(rock[rock.index("SurfaceNormal ="):],mineral[mineral.index("SurfaceNormal ="):])
        self.assertEqual(mineral.count("Texture2DSample("),rock.count("Texture2DSample("))
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        litter = LitterLayer.derive(Catchment.derive(Fracture.derive(cliff)))
        ground = Headwall.regolith(litter)
        self.assertEqual(ground.replace(Headwall.THIN,""),litter)
        self.assertNotRegex(Headwall.THIN,"Sample|ddx|ddy|GroundWetness|Time|Camera|Position")
        with self.assertRaises(ValueError):
            Headwall.foliation(Ridge.shoulder(rock))
        with self.assertRaises(ValueError):
            Headwall.regolith(SwaleLayer.derive(litter))

    def test_forest_floor(self):
        parent = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        for layer in (Escarpment,Fracture,Catchment,LitterLayer,SwaleLayer,Mulch):
            parent = layer.derive(parent)
        with self.assertRaises(ValueError):
            ForestFloor.derive(Ecotone.derive(parent))
        trial = ForestFloor.derive(parent)
        self.assertEqual(trial.split(ForestFloor.END)[1],parent.split(ForestFloor.END)[1])
        self.assertLess(trial.index("float4 vlSite ="),trial.index(ForestFloor.FOOTPRINT))
        self.assertLess(trial.index(ForestFloor.FOOTPRINT),trial.index("VlPigment.GetDimensions"))
        self.assertLess(trial.index("vlBasin +="),trial.index(ForestFloor.DETAIL))
        self.assertEqual(trial.count(".Sample"),26)
        for edit in (ForestFloor.FOOTPRINT,ForestFloor.THATCH,ForestFloor.DETAIL):
            self.assertEqual(trial.count(edit),1)
            self.assertNotRegex(edit,r"Sample|ddx|ddy|Seed|Time|Camera|Position|discard|Ecotone")
            trial = trial.replace(edit,"")
        self.assertEqual(trial,parent)

    def test_ecotone(self):
        parent = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        for layer in (Escarpment,Fracture,Catchment,LitterLayer,SwaleLayer,Mulch):
            parent = layer.derive(parent)
        with self.assertRaises(ValueError):
            Ecotone.derive(parent+" ")
        trial = Ecotone.derive(parent)
        self.assertEqual(trial.split(Ecotone.END)[1],parent.split(Ecotone.END)[1])
        self.assertLess(trial.index("if (vlLayer>0.)"),trial.index(Ecotone.ROOM))
        self.assertLess(trial.index("float vlMass ="),trial.index(Ecotone.CLEARING))
        self.assertLess(trial.index("vlBasin +="),trial.index(Ecotone.FLOOR))
        for insert in (Ecotone.ROOM,Ecotone.CLEARING,Ecotone.FLOOR):
            self.assertEqual(trial.count(insert),1)
            self.assertNotRegex(insert,r"Sample|ddx|ddy|Seed|Time|Camera|Position|discard")
            trial = trial.replace(insert,"")
        self.assertEqual(trial,parent)

    def test_colluvium(self):
        parent = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        for layer in (Escarpment,Fracture,Catchment,LitterLayer,SwaleLayer,Mulch):
            parent = layer.derive(parent)
        trial = Colluvium.derive(parent)
        with self.assertRaises(ValueError):
            Colluvium.derive(Massif.derive(parent))
        self.assertEqual(trial.replace(Colluvium.RECOVER,""),parent)
        self.assertLess(trial.index("float vlDrop ="),trial.index("float2 vuLoad ="))
        self.assertIn("1.-smoothstep(.08,.24,veSlope)",Colluvium.RECOVER)
        self.assertIn("1.-smoothstep(.08,.24,veSlope)",trial.split("float vlLayer =")[1].split(";",1)[0])
        self.assertEqual(trial.split("float vkNap =")[1],parent.split("float vkNap =")[1])
        self.assertNotRegex(Colluvium.RECOVER+Colluvium.VERTEX,r"Sample|ddx|ddy|Seed|Camera|Position|Time")

    def test_massif(self):
        parent = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        for layer in (Escarpment,Fracture,Catchment,LitterLayer,SwaleLayer,Mulch):
            parent = layer.derive(parent)
        for bad in ("",parent+" ",parent.replace("saturate(CliffMix)","1.")):
            with self.assertRaises(ValueError):
                Massif.derive(bad)
        trial = Massif.derive(parent)
        self.assertEqual(trial.count("VxField.SampleGrad(VgFieldSampler,"),2)
        self.assertNotIn("VxFieldSampler",trial)
        self.assertLess(trial.index("float vcWet ="),trial.index("float vxBreak ="))
        self.assertLess(trial.index("float vxBreak ="),trial.index("base = lerp(base,vcRockColor"))
        self.assertEqual(trial.count("vcMask ="),parent.count("vcMask ="))
        for insert in (Massif.GATE,Massif.chart(0),Massif.chart(1),Massif.EXPOSURE):
            self.assertEqual(trial.count(insert),1)
            self.assertNotRegex(insert,r"ddx|ddy|Seed|Time|Camera|Position|discard")
            trial = trial.replace(insert,"")
        self.assertEqual(trial,parent)

    def test_mulch(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        litter = LitterLayer.derive(Catchment.derive(Fracture.derive(cliff)))
        swale = SwaleLayer.derive(litter)
        drift = DriftLayer.derive(litter)
        for bad in (litter,drift,swale+" ",Understory.derive(drift)):
            with self.assertRaises(ValueError):
                Mulch.derive(bad)
        combined = Mulch.derive(swale)
        self.assertEqual(combined.count(Mulch.FADE),1)
        self.assertIn("1.-smoothstep(.045,.121,vlWidth)",Mulch.FADE)
        self.assertEqual(combined.count("VlCanopy.SampleLevel(VgFieldSampler,vlGridUV,0.)"),1)
        self.assertEqual(combined.count("VlCanopy.SampleLevel"),2)
        self.assertNotRegex(Mulch.RETAIN,r"ddx|ddy|Seed|Time|Camera|GroundWetness|Position")
        self.assertLess(combined.index("vmHold *="),combined.index("float vlReplace"))
        self.assertIn("step(.999,CanopyValid)*saturate(LitterMix)*vkMix",Mulch.RETAIN)
        self.assertIn("*(1.-vmHold*vlNear)",Mulch.BROKEN)
        self.assertLess(combined.index("vlNear *="),combined.index(Mulch.BROKEN))
        # Recover the previous Mulch recipe at the same anchors. The new
        # gate can only add litter cover and mask the competing dry chips.
        restored = combined.replace(Mulch.BROKEN,Mulch.APRON).replace(Mulch.RETAIN,"")
        site = "[branch] if (vlLayer>0.)\n{\n"
        self.assertEqual(restored.count(site),1)
        restored = restored.replace(site,site+Mulch.SITE)
        self.assertEqual(restored.replace(Mulch.FADE,Mulch.TINT),
                         Understory.derive(drift).replace(SwaleLayer.OLD,SwaleLayer.NEW))
        self.assertEqual(restored.split("float reservoir =")[1],swale.split("float reservoir =")[1])
        self.assertEqual(restored.split("float vlDrop =")[0],swale.split("float vlDrop =")[0])
        self.assertEqual(combined.count("VrField.SampleGrad"),2)
        self.assertEqual(combined.count("VlPigment.SampleGrad"),2)
        self.assertEqual(combined.count("VlField.SampleGrad"),2)
        self.assertEqual(Mulch.PARAMS,{"HumusCover":1.,"LitterRetention":1.})

    def test_swale(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        parent = LitterLayer.derive(Catchment.derive(Fracture.derive(cliff)))
        drift = DriftLayer.derive(parent)
        trial = SwaleLayer.derive(parent)
        with self.assertRaises(ValueError):
            SwaleLayer.derive(drift)
        self.assertEqual(trial.count(SwaleLayer.NEW),1)
        self.assertEqual(trial.replace(SwaleLayer.NEW,SwaleLayer.OLD),drift)
        self.assertEqual(trial.count("VrField.SampleGrad"),2)

    def test_drift(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        cover = Catchment.derive(Fracture.derive(cliff))
        stock = LitterLayer.derive(cover)
        for bad in (cover,stock+"// changed"):
            with self.assertRaises(ValueError):
                DriftLayer.derive(bad)
        derived = DriftLayer.derive(stock)
        original = derived.replace(DriftLayer.PATCH,"").replace(DriftLayer.BANK,DriftLayer.NOTE)
        self.assertEqual(original.count("vrDry"),4)
        original = original.replace("vrDry",DriftLayer.STOCK)
        self.assertEqual(original.replace("vrOriginalBank",DriftLayer.WARP),stock)
        self.assertLess(derived.index("float vrOriginalBank ="),derived.index("field.yzw = lerp"))
        self.assertIn("BankUV.x*(1.-BankUV.x)*vrOriginalBank",derived)
        self.assertIn("field.yzw = lerp",DriftLayer.PATCH)
        self.assertNotIn("field.x =",DriftLayer.PATCH)
        self.assertLess(derived.index("float soak ="),derived.index(DriftLayer.BANK))
        self.assertNotIn("BankUV =",DriftLayer.BANK)
        self.assertEqual(derived.count("VrField.SampleGrad(VgFieldSampler"),2)
        self.assertNotIn("ddx",DriftLayer.PATCH)
        self.assertNotIn("ddy",DriftLayer.PATCH)
        self.assertLess(derived.index(DriftLayer.PATCH),derived.index("float grain ="))

    def test_sod(self):
        cliff = Escarpment.derive(Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"])))
        cover = Catchment.derive(Fracture.derive(cliff))
        stock = LitterLayer.derive(cover)
        for bad in (cover,stock+"// changed"):
            with self.assertRaises(ValueError):
                SodLayer.derive(bad)
        derived = SodLayer.derive(stock)
        self.assertEqual(derived.replace(SodLayer.ROOTS,"").replace(SodLayer.NEAR,""),stock)
        self.assertEqual(derived.split("float reservoir =")[1],stock.split("float reservoir =")[1])
        self.assertEqual(derived.count("VsField.SampleGrad(VgFieldSampler"),2)
        self.assertNotIn("ddx",SodLayer.ROOTS)
        self.assertNotIn("ddy",SodLayer.ROOTS)
        self.assertLess(derived.index(SodLayer.NEAR),derived.index("VlPigment.GetDimensions"))
        self.assertLess(derived.index("[branch] if (vlLayer>0.)"),derived.index(SodLayer.ROOTS))

    def test_stone_seat(self):
        stock = Surfaces.derive("Gneiss",SOURCE["Gneiss"])
        trial = StoneSeat.derive(stock)
        with self.assertRaises(ValueError):
            StoneSeat.derive(stock+"// changed")
        self.assertEqual(StoneSeat.PARAMS,{"SeatValid":0.,"SeatMix":1.})
        self.assertEqual(trial.count("SeatGrid.Load("),3)
        self.assertEqual(trial.split("float damp =")[1],stock.split("float damp =")[1])
        restored = trial
        for block in (StoneSeat.CONTACT,StoneSeat.EDGE,StoneSeat.MOSS):
            self.assertEqual(restored.count(block),1)
            restored = restored.replace(block,"")
        self.assertEqual(restored.replace("vsAltitude","localM.z"),stock)

    def test_catchment(self):
        base = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        control = Fracture.derive(Escarpment.derive(base))
        trial = Catchment.derive(control)
        for wrong in (control+"// edited", Facies.derive(control), Humus.derive(control)):
            with self.assertRaises(ValueError):
                Catchment.derive(wrong)
        # No new sample sites, derivatives, placements, banks or swash paths.
        blocks = (Catchment.COVER,Catchment.STRAND,Catchment.HABITAT,Catchment.DETAIL,
                  Catchment.FLOOR,Catchment.ROCK,Catchment.CLAST)
        restored = trial
        for block in blocks:
            self.assertEqual(restored.count(block),1)
            restored = restored.replace(block,"")
        self.assertEqual(restored,control)
        self.assertNotRegex("".join(blocks),r"(?i)\b(seed|camera|view|time|frac|floor|ddx|ddy)\b|\.Sample")
        self.assertEqual(trial.count("saturate(HabitatUV)"),1)
        self.assertLess(trial.index("base = lerp(base,vkSand"),trial.index("float mark = shape*mask"))
        self.assertLess(trial.index("loose *= saturate(1.-vkEarth-vkSkirt)"),trial.index("loose>0."))
        self.assertEqual(trial.split("float2 printDelta=")[1],control.split("float2 printDelta=")[1])
        self.assertEqual(trial.split("float reservoir =")[1].split("float3 vcDx")[0],
                         control.split("float reservoir =")[1].split("float3 vcDx")[0])
        self.assertEqual(Catchment.PARAMS,{"CatchmentMix":1.})
        h,bank,wet,enabled = np.meshgrid(np.linspace(-2.,12.,421),[0.,.0025,.5,1.],[0.,.5,1.],[0.,1.])
        for limit in (1.18,3.83,7.93):
            gain = enabled*wet*Bake.smooth(limit,limit+.58,h)*(1.-Bake.smooth(0.,.0025,bank))
            blocked = (h<=limit)|(bank>=.0025)|(wet==0.)|(enabled==0.)
            self.assertTrue(np.all(gain[blocked]==0.) and gain.max()==1.)

    def test_facies(self):
        base = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        control = Fracture.derive(Escarpment.derive(base))
        trial = Facies.derive(control)
        for wrong in (control+"// edited",Humus.derive(control)):
            with self.assertRaises(ValueError):
                Facies.derive(wrong)
        # Retain actual chart coordinates, mips, predicates, footprints
        # and all shore, film, ground water and foot contact calculations.
        def fixed(body):
            return [line for line in body.splitlines() if any(key in line for key in
                    (".Sample","[branch]","ddx(","ddy(","CliffMix","vaHigh =","vaAmount =",
                     "vcDip =","vcCut =","GroundWetness","vcRetention","vcWet ="))]
        self.assertEqual(fixed(control),fixed(trial))
        self.assertEqual(control.split("float veEarth =")[0],trial.split("float veEarth =")[0])
        self.assertEqual(control.split("float reservoir =")[1].split("    float3 veTilt")[0],
                         trial.split("float reservoir =")[1].split(Facies.ROCK)[0])
        self.assertEqual(control.split("float2 vbAlong")[1],trial.split("float2 vbAlong")[1])
        self.assertEqual(trial.count("(.58+viSize)*small.ba"),2)
        self.assertEqual(trial.count("(.59-viSize)*slope2"),2)
        added = Facies.LAND+Facies.DUFF+Facies.ROCK+Facies.STONE
        self.assertNotRegex(added,r"(?i)\b(seed|camera|view|frame|time|footprint)\b")
        h,coast,bank,region,enabled = np.meshgrid(
            [.2,1.19,3.6,4.1,4.6,6.,8.,10.],[1.,3.86,4.,4.5],[0.,.0025,.01,1.],
            [0.,.55,1.],[0.,1.])
        for line in (1.18,3.83,7.93):
            gate = enabled*region*Bake.smooth(line,line+.9,h)*Bake.smooth(3.86,4.48,coast)
            gate *= 1.-Bake.smooth(0.,.0025,bank)
            protected = (h<=line)|(coast<=3.86)|(bank>=.0025)|(region==0)|(enabled==0)
            self.assertTrue(np.all(gate[protected]==0.) and gate.max()==1.)
        hard = np.linspace(0.,1.,2001)
        sand,quartz = 1.-Bake.smooth(.36,.54,hard),Bake.smooth(.63,.81,hard)
        slate = 1.-sand-quartz
        size = .19*slate-.20*quartz-.08*sand
        joint = .19*quartz+.06*slate-.21*sand
        self.assertTrue(np.all((.42-size>0.) & (.58+size>0.) & (.59-size>0.) & (.79+size>0.)))
        self.assertTrue(np.allclose((.58+size)+(.42-size),1.))
        self.assertLess(np.abs(np.diff(size)).max(),.002)
        for v in (.31,1.31):
            self.assertTrue(np.all((v+joint*(v-.86)>.2)&(v+joint*(v-.86)<1.4)))

    def test_humus(self):
        base = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        control = Fracture.derive(Escarpment.derive(base))
        trial = Humus.derive(control)
        with self.assertRaises(ValueError):
            Humus.derive(control+"// edited")
        for edge in ("float reservoir =", "float3 vcDx =", "float vbShore ="):
            self.assertEqual(control.split(edge)[1],trial.split(edge)[1])
        self.assertEqual(control.split("float loose =")[0],trial.split(Humus.GATE)[0])
        self.assertEqual(control.split("float2 vaAxis")[1].split("base = lerp(base,vaFloor")[0],
                         trial.split("float2 vaAxis")[1].split(Humus.DUFF)[0])
        for token in (".SampleGrad(", "ddx(", "ddy(", "[branch]", "vaHigh =", "vaAmount ="):
            self.assertEqual(control.count(token),trial.count(token))
        self.assertNotRegex(Humus.DUFF+Humus.GATE, r"ddx|ddy|Sample|Clock|TimeOffset|frac\(")
        # Match the dry eligibility envelope against active swash, bank,
        # sand, rock and missing-site cases including moving sea level.
        h,coast,bank,slope,stone,site = np.meshgrid(
            [.1,1.25,3.6,4.1,4.6,6.,8.,10.],[1.,3.2,3.86,4.,4.24],[0.,.0025,.3,1.],
            [0.,.02,.035,.15,.9],[0.,1.],[0.,1.])
        for line in (1.18,3.83,7.93):
            gate = site*(1.-stone)*(1.-Bake.smooth(.018,.035,slope))
            gate *= Bake.smooth(3.86,4.23,coast)*Bake.smooth(line,line+.64,h)
            gate *= 1.-Bake.smooth(0.,.0025,bank)
            skip = (slope>=.035)|(bank>=.0025)|(h<=line)|(coast<=3.86)|(stone==1)|(site==0)
            self.assertTrue(np.all(gate[skip]==0.) and gate.max()==1.)

    def test_fracture(self):
        base = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        control = Escarpment.derive(base)
        trial = Fracture.derive(control)
        self.assertEqual(trial.count("VgField.SampleGrad("),2)
        self.assertEqual(trial.count("VfField.SampleGrad("),4)
        for key in ("GroundWetness","RunupCm","WetEdgeBreakupCm","WetEdgeBlendCm","SeaLevelCm"):
            self.assertEqual(control.count(key),trial.count(key))
        self.assertEqual(control.split("float3 vcDx =")[0],trial.split("float3 vcDx =")[0])
        self.assertEqual(control.split("float vbShore =")[1],trial.split("float vbShore =")[1])
        self.assertNotRegex(Fracture.DETAIL,r"ddx\(|ddy\(|frac\(|floor\(")
        with self.assertRaises(ValueError):
            Fracture.derive(base)
        # Tangent map of both fold waves including the oblique warp terms.
        x,y = np.meshgrid(np.linspace(-1.,1.,41),np.linspace(-1.,1.,41))
        det = 1.+(1.42*.187-.18*.093)*x+(-.43*.137+.92*.269)*y
        det += (1.42*.92+.43*.18)*(.187*.269+.137*.093)*x*y
        self.assertGreater(det.min(),.60)
        self.assertLess(det.max(),1.54)

    def test_joint_mips(self):
        manifest = json.loads(Path(Joints.__file__).with_name("Fracture.json").read_text())
        for file,digest in manifest["sources"].items():
            code = Path(Joints.__file__).with_name(file).read_bytes().replace(b"\r",b"")
            self.assertEqual(hashlib.sha256(code).hexdigest(),digest)
        raw = (Bake.DEST/"Fracture"/Joints.NAME).read_bytes()
        self.assertEqual(hashlib.sha256(raw).hexdigest(),manifest["sha256"])
        self.assertEqual(raw[12:18],bytes([0,8,0,8,32,40]))
        self.assertEqual(Joints.PITCH,.00625)
        field = np.frombuffer(raw,np.uint8,offset=18).reshape(Joints.N,Joints.N,4).astype(np.float32)/255.
        self.assertGreaterEqual(field[:,:,3].min(),.35)
        # Stored BGRA. Test every edge including strip boundaries.
        for level in range(7):
            for axis in (0,1):
                delta = np.abs(field-np.roll(field,1,axis)).mean(axis=(1-axis,2))
                self.assertLess(delta[::128>>level].max(),1.3*np.percentile(delta,99.5))
            self.assertGreater(field[:,:,0].std(),.057)
            n = len(field)//2
            field = field.reshape(n,2,n,2,4).mean((1,3))

    def test_escarpment(self):
        before = Watershed.from_duff(Surfaces.derive("Duff",SOURCE["Duff"]))
        after = Escarpment.derive(before)
        self.assertEqual(after.count("VfField.SampleGrad("),4)
        self.assertNotIn("vePart =",after)
        self.assertIn("veEarth*(1.-veNear)",after)
        self.assertNotRegex(Escarpment.WALL,r"ddx\(|ddy\(|frac\(|floor\(")
        self.assertEqual(after.split("float2 printDelta=")[1],before.split("float2 printDelta=")[1])
        self.assertEqual(after.count("GroundWetness"),before.count("GroundWetness"))
        self.assertEqual(after.count("BankUV"),before.count("BankUV"))
        with self.assertRaises(ValueError):
            Escarpment.derive(before+"// edited master")
        # Warp determinant over the full range of both sine derivatives.
        x,y = np.meshgrid(np.linspace(-1.,1.,41),np.linspace(-1.,1.,41))
        det = (1.+.88*.187*x)*(1.+.52*.269*y)+.88*.52*.093*.137*x*y
        self.assertGreater(det.min(),.70)
        self.assertLess(det.max(),1.36)

    def test_cliff_field(self):
        manifest = json.loads(Path(Fissure.__file__).with_name("Escarpment.json").read_text())
        for file, digest in manifest["sources"].items():
            code = Path(Fissure.__file__).with_name(file).read_bytes().replace(b"\r",b"")
            self.assertEqual(hashlib.sha256(code).hexdigest(),digest)
        src = (Bake.DEST/"Escarpment"/Fissure.NAME).read_bytes()
        self.assertEqual(hashlib.sha256(src).hexdigest(),manifest["sha256"])
        self.assertEqual(src[16:18],bytes([32,40]))
        rgba = np.frombuffer(src,np.uint8,offset=18).reshape(1024,1024,4)[:,:,[2,1,0,3]]
        self.assertGreaterEqual(rgba[:,:,3].min(),81)
        field = rgba.astype(np.float32)/255.
        # The 109 Divide view spans approximately half a metre per pixel.
        # Keep a broad signal after filtering to 37.5 and 75 cm texels.
        for level in range(6):
            for axis in (0,1):
                diff = np.abs(field-np.roll(field,1,axis))
                line = diff.mean(axis=(1-axis,2))
                self.assertLess(line[0],1.25*np.percentile(line,99.5))
            self.assertGreater(field[:,:,2].std(),.055)
            self.assertGreater(field[:,:,1].std(),.030)
            n = len(field)//2
            field = field.reshape(n,2,n,2,4).mean((1,3))

    def test_watershed(self):
        floor = Surfaces.derive("Duff",SOURCE["Duff"])
        base = Distance.derive("Bedrock",Bedrock.bedrock(floor))
        code = Watershed.from_duff(floor)
        with self.assertRaises(ValueError):
            Watershed.derive(base+"// local change")
        self.assertEqual(code.split(Watershed.FIELDS)[0],base[:base.index("float vcMask =")])
        tail = "float2 printDelta="
        self.assertEqual(code[code.index(tail):],base[base.index(tail):])
        self.assertEqual(code.count(".SampleGrad("),12)
        self.assertLess(code.index("float2 vbDX"),code.index("if (vbZone"))
        self.assertIn("strength*veRegion*veNear*max(max(gravel,vbShore)",code)
        self.assertIn("max(max(soak*gravel,damp),absorption)",code)
        self.assertIn("lerp(vcRock,max(veOutcrop*vcDryLand,veBluff),veRegion)",code)
        self.assertIn("float4(RockUV,SoilUV)",code)
        self.assertEqual(code.count("GroundWetness"),base.count("GroundWetness"))
        self.assertEqual(code.count("max(BankUV.x,BankUV.y)"),2)
        self.assertNotIn("ShingleRelief",code)

    def test_valley_bluff(self):
        # Every course terminates smoothly before either cell boundary.
        # Even a grazing ray must not reveal the course index transition.
        centre = .22+.56*np.arange(65536)/65535.
        for edge in (0.,1.):
            u = np.clip((edge-centre)/.205,-1.,1.)
            self.assertFalse(np.any(1.-u*u))
        self.assertNotRegex(Watershed.WALL,r"ddx\(|ddy\(|Sample")
        self.assertIn("float3(.09,-.118,1.)",Watershed.WALL)
        self.assertIn("float3(1.,.32,-.17)",Watershed.WALL)
        ss = Bake.smooth
        # Exclusive shoreline correction at neutral runup. Check both
        # protected water masks, the steep face and gently sloping apron.
        def toe(height, slope=.55, bank=0., sand=0.):
            return (ss(.17,.38,slope)*ss(1.18,2.38,height)*
                    (1.-ss(0.,.0025,bank))*(1.-ss(0.,.08,sand)))
        self.assertEqual(toe(3.),1.)
        for value in (toe(1.18),toe(3.,.15),toe(3.,bank=.0025),toe(3.,sand=.08)):
            self.assertEqual(value,0.)

    def test_watershed_range(self):
        # At an upland point, exhaust the material transitions, including
        # both limits of the band-limited triangle fields.
        hard,depth,wet,bed,slope,noise = np.meshgrid(
            [0.,.36,.45,.54,.63,.72,.81,1.],np.linspace(0.,1.,31),
            [0.,.18,.6,.86,1.],[0.,.36,.7,1.],[0.,.04,.15,.24,.37,.55,.92],
            [-.5,0.,.5],indexing="ij")
        ss = Bake.smooth
        sand = 1.-ss(.36,.54,hard)
        quartz = ss(.63,.81,hard)
        self.assertTrue(np.all(1.-sand-quartz>=0.))
        talus,fines = ss(.52,.86,depth),1.-ss(.14,.48,depth)
        self.assertFalse(np.any(talus*fines))
        loose = np.maximum(talus,.61*fines)*(1.-ss(.27,.51,slope))
        apron = ss(.085,.82,loose*(1.+1.25*noise))
        rock = ss(.20,.72,bed+.29*noise+.34*ss(.10,.37,slope))*ss(.035,.165,slope)*(1.-.84*apron)
        humus = np.clip(.13+.71*ss(.18,.86,wet)+.16*fines-.23*talus,0.,1.)
        duff,gravel = (1.-rock)*(1.-apron),(1.-rock)*apron
        for w in (duff,rock,gravel,humus):
            self.assertEqual((w.min(),w.max()),(0.,1.))
        np.testing.assert_allclose(duff+rock+gravel,1.)
        self.assertFalse(np.any(gravel[slope>=.51]))
        self.assertFalse(np.any(rock[slope==0.]))
        self.assertFalse(np.any(gravel[depth==.5]))

    def test_distance_pair(self):
        floor = Bedrock.bedrock(Surfaces.derive("Duff",SOURCE["Duff"]))
        for kind, before in (("Bedrock",floor),("Outcrop",Bedrock.OUTCROP)):
            after = Distance.derive(kind,before)
            self.assertEqual(after.replace(Distance.SECTION,Bedrock.SECTION),before)
            self.assertEqual(before.count(".SampleGrad("),after.count(".SampleGrad("))
            self.assertLess(after.index("if (vdGrain>0.)"),after.index("VcBaseMap.SampleGrad("))
            self.assertNotRegex(Distance.SECTION.split("if (vcMask>0.)")[1],r"ddx\(|ddy\(|fwidth\(")
            with self.assertRaises(ValueError):
                Distance.derive(kind,after)
        # Rotate a pixel footprint through both axes and grazing angles.
        # The oblique major axis cannot turn off the nearby rock section.
        for small in (.001,.004,.011,.021,.041,.16):
            for large in (small,3*small,50*small):
                for angle in np.arange(0,np.pi,.15):
                    c,s = np.cos(angle),np.sin(angle)
                    x,y = np.array([[c,-s,0.],[s,c,0.]])*[large,small,1.]
                    a,b,h = x@x,y@y,x@y
                    major2 = .5*(a+b+np.hypot(a-b,2*h))
                    width = np.linalg.norm(np.cross(x,y))/np.sqrt(max(1.e-14,major2))
                    self.assertAlmostEqual(width,small)
                    if small<=.004:
                        self.assertEqual(Bake.smooth(.0045,.021,width),0.)
                        self.assertEqual(1.-Bake.smooth(.0075,.041,width),1.)
                    if small>=.041:
                        self.assertAlmostEqual(Bake.smooth(.0045,.021,width),1.)
                        self.assertAlmostEqual(1.-Bake.smooth(.0075,.041,width),0.)

    def test_distance_variation(self):
        # Analytical vertical transects. F4's 1.36 rad/m iron sine dominated
        # the opposite ridge. Check for a coherent line at that frequency,
        # as well as the original 1.28 m grain, in F4B's far colour.
        def lattice(x,y,i):
            col,row = np.floor(x).astype(np.int32),np.floor(y).astype(np.int32)
            u,v = Bake.smooth(0.,1.,x-col),Bake.smooth(0.,1.,y-row)
            def value(a,b):
                k = ((col+a).astype(np.uint32)*0x8da6b343 ^
                     (row+b).astype(np.uint32)*0xd8163841 ^ (0x7a114b53+i))
                k = (k^(k>>16))*0x7feb352d
                return ((k^(k>>15))>>8)/16777216.-.5
            return ((1.-v)*((1.-u)*value(0,0)+u*value(1,0))+
                    v*((1.-u)*value(0,1)+u*value(1,1)))
        z = np.arange(0.,192.,.0625)
        x = np.linspace(-150.,180.,16)[:,None]
        y = -85.+.6*z
        p = z-.118*y
        slow = lattice(.031*x-.022*y+.008*z,.087*p,0)
        mid = lattice(.089*x+.141*y-.034*z+.93*slow,-.057*x+.026*y+.238*z-.58*slow,1)
        oxide = np.clip(.46+.94*slow-.61*mid,0.,1.)
        red = (.123+.051*oxide)*(1.+.37*slow+.32*mid)
        self.assertGreater(red.std(),.012)
        self.assertTrue(.064<red.min()<red.max()<.24)
        def amplitude(field,phase):
            return 2*abs(((field-field.mean(axis=1,keepdims=True))*np.exp(1j*phase)).mean(axis=1))
        old = .123+.051*Bake.smooth(-.71,.85,.67*np.sin((p+.29*np.sin(1.16*p)+.09*np.sin(2.6*p))*1.36)
                   +.44*np.sin(.53*x-.83*y+.45*z)+.21*np.sin(-.37*x+.21*y+1.17*z))
        self.assertLess(amplitude(red,1.36*p).mean(),.18*amplitude(old,1.36*p).mean())
        self.assertLess(amplitude(red,2*np.pi*p/1.28).max(),.001)

    def test_bedrock_paths(self):
        stock = Surfaces.derive("Duff", SOURCE["Duff"])
        code = Bedrock.bedrock(stock)
        with self.assertRaises(ValueError):
            Bedrock.bedrock(stock+"// changed inputs")
        self.assertIn(layer("M_StreamDeposits"), code)
        self.assertEqual(stock.split("float loose =")[0], code.split(Bedrock.MASK)[0])
        self.assertEqual(stock[stock.index("float2 printDelta="):],code[code.index("float2 printDelta="):])
        for text in (code, Bedrock.OUTCROP):
            self.assertEqual(text.count(Bedrock.SECTION),1)
            self.assertNotRegex(text,r"WorldPositionOffset|PixelDepthOffset|CameraPosition")
        self.assertLess(code.index("float3 vcDx"),code.index("if (vcMask>0.)"))
        self.assertLess(code.index("float2 vaDx"),code.index("if (vaAmount>0.)"))
        self.assertLess(code.index("turf *= 1.-vcMask;"),code.index("float vaAmount ="))
        self.assertEqual(code.count(".SampleGrad("),9)
        self.assertNotIn("Texture2DSample(",code)
        self.assertNotRegex(Bedrock.SECTION.split("if (vcMask>0.)")[1], r"ddx\(|ddy\(|fwidth\(")
        # Preserve the original shoreline, stream UV1, flat turf and
        # artist zeroes. Check T1's exposed RGB contract after quantization.
        def mask(z, nz, gb, bank, strength=.88, mix=1.):
            stone = 1.-Bake.smooth(.017,.063,gb)
            return (Bake.smooth(4.5,7.,z)*(1.-Bake.smooth(0.,.0025,bank))*
                    Bake.smooth(.02,.88,stone)*Bake.smooth(.06,.20,1.-nz)*
                    Bake.smooth(0.,.88,strength)*mix)
        for exclude in [(4.5,.6,.015,0.),(20.,1.,.015,0.),(20.,.6,.085,0.),
                        (20.,.6,.015,.0025),(73.,.6,.015,0.,0.),(73.,.6,.015,0.,.88,0.)]:
            self.assertEqual(mask(*exclude),0.)
        self.assertAlmostEqual(mask(7.,.80,.026,0.),1.)
        self.assertEqual(mask(10.,.784824,.022059,0.),1.)  # southern contact e6e671f6
        self.assertEqual(mask(72.,.606,4./255.,0.),1.)
        self.assertLess(.0025*(1.+.5*(.97+1.44+.71)),.01)
        self.assertTrue(np.all(np.diff(mask(72.,np.linspace(1.,.3,1001),.015,0.))>=0.))

    def test_windward_sections(self):
        # Sample the V01 north face as well as both signs of every compass
        # heading. A sign change must have zero blend weight on that chart.
        basis = np.asarray(Bedrock.FRAMES)
        u,v = basis[:,:,0],basis[:,:,1]
        self.assertLess(abs((u*v).sum(axis=-1)).max(),2.e-6)
        self.assertLess(abs(u @ [0.,-.118,1.]).max(),2.e-6)
        self.assertLess(abs(np.linalg.norm(basis,axis=-1)-1.).max(),2.e-6)
        planes = np.cross(u,v)
        headings = np.radians(np.arange(0,360,.5))
        z = np.linspace(.001,.94,80)[:,None]
        x,y = np.sqrt(1-z*z)*np.cos(headings),np.sqrt(1-z*z)*np.sin(headings)
        n = np.stack([x,y,np.broadcast_to(z,x.shape)],axis=-1)

        def check(normals):
            axis = normals[...,:2] @ np.array([[-.907735,.419543],[-.419543,-.907735]])
            power = axis**2
            a = Bake.smooth(.20,.80,power[...,0]/power.sum(axis=-1))
            for i,wgt in enumerate([a,1-a]):
                side = (axis[...,i]<0).astype(int)
                cosine = (normals*planes[i,side]).sum(axis=-1)
                self.assertGreater(cosine[wgt>0].min() if (wgt>0).any() else 1.,.35)
                self.assertTrue(np.all(wgt[abs(axis[...,i])<.001]==0))
            return a
        check(n)
        # Envelope from Terra's 44 V01 ray hits. A single three-read
        # projection, well-conditioned before intentional fine warping.
        import itertools
        samples = np.asarray(list(itertools.product((-.736,-.713),(-.350,-.313),(.589,.615))))
        samples /= np.linalg.norm(samples,axis=1,keepdims=True)
        self.assertTrue(np.all(check(samples)==1.))
        self.assertGreater((samples @ planes[0,0]).min(),.999)

    def test_pigment_range(self):
        # Stress-test dark fissures, quartz and both limits of a Terra
        # tint. These are linear values before lighting or tonemapping.
        self.assertIn("saturate(base/vcNeutral)", Bedrock.OUTCROP)
        self.assertIn("smoothstep(.05,.96,Edge)", Bedrock.OUTCROP)
        src = (Bake.DEST/"F1/T_Gneiss_Base.tga").read_bytes()
        c = np.frombuffer(src, np.uint8, offset=18).reshape(-1,3)[:,::-1].astype(np.float32)/255.
        linear = np.where(c<=.04045, c/12.92, ((c+.055)/1.055)**2.4)
        neutral = np.array([.146,.135,.116], np.float32)
        dark = np.maximum(.022, np.array([.123,.126,.110], np.float32)
                          + (linear-[.134,.130,.120])*.84)*(1.-.31)
        bright = np.array([.174,.144,.122]) + (linear-[.134,.130,.120])*.84
        self.assertGreater(np.count_nonzero(dark-.076*.59 < 0.),0)
        for field, shift in ((dark,-.076),(bright,.130)):
            mix = shift*.59*np.minimum(1.,field/neutral)
            self.assertTrue(np.array_equal(field+mix*Bake.smooth(.05,.96,0.),field))
            self.assertGreater(np.min(field+mix),.009)
            self.assertLess(np.max(field+mix),.62)
            self.assertGreater(np.min((field+mix)/field),.61)

    def test_fitted_shoulder(self):
        # Geometry only. _boulder is the pure source of SM_BoulderFit LOD0.
        # Neither the editor nor a cooked mesh is present in this test.
        with patch.dict(sys.modules, {"unreal": object()}):
            from Tools.GroveArt import _boulder
            b = _boulder()
        xyz, normals = np.asarray(b.points), np.asarray(b.normals)
        faces = np.asarray(b.faces)
        shared = {}
        for i, tri in enumerate(faces):
            for a, c in zip(tri, np.roll(tri,1)):
                shared.setdefault(tuple(sorted((a,c))),[]).append(i)
        edges, sides = map(np.array,zip(*[(edge,pair) for edge,pair in shared.items()
                                        if len(pair)==2 and min(xyz[list(edge),2])>0]))
        self.assertEqual(len(edges),200)
        local = xyz[edges].mean(axis=1)*.01
        bed = local @ [-.18,.067,1.]

        def unit(v):
            return v/np.linalg.norm(v,axis=-1,keepdims=True)

        def assess(yaw, roll, sy, sz, front=False):
            a,r = np.radians([yaw,-roll])
            rot = np.array([[np.cos(a),-np.sin(a),0],[np.sin(a),np.cos(a),0],[0,0,1]])
            rot = rot @ np.array([[1,0,0],[0,np.cos(r),-np.sin(r)],[0,np.sin(r),np.cos(r)]])
            tr = rot @ np.diag([1,sy,sz])
            f = (xyz @ tr.T)[faces]
            geom = np.abs(unit(np.cross(f[:,1]-f[:,0], f[:,2]-f[:,0])))[sides]
            n = unit(unit(normals @ np.linalg.inv(tr))[edges].sum(axis=1))
            top = n*n
            top[:,2] *= .16+.96*Bake.smooth(.53,.91,bed)
            # Chart contribution where a unit area shrinks more than 5x.
            def loss(weights):
                w = weights / weights.sum(axis=1,keepdims=True)
                value = ((geom<.20)*w[:,None,:]).sum(axis=2)
                if front:
                    value = value[(bed>.30)&(bed<.8)&((local @ tr.T)[:,0]>.22)]
                return value.ravel()
            return loss(n**4), loss(top*(.05+.95*top))

        # V05 is the (-2,3) Windward cell in CoastObstacle::BoulderAt.
        old,new = assess(52.5961,4.6312,.962954,.968100,True)
        self.assertLess(new.mean(),.5*old.mean())
        print("V05 lip mean chart weight below 0.20 projected area", old.mean(), new.mean())
        samples = [assess(yaw,*shape) for yaw in range(0,360,30) for shape in
                   ((0,1,1),(18,.86,1.2),(-18,1.15,.8))]
        old,new = [np.concatenate(group) for group in zip(*samples)]
        self.assertLess(new.mean(),old.mean())
        self.assertLess(np.percentile(new,95),np.percentile(old,95))

    def test_ridge(self):
        gneiss = Surfaces.derive("Gneiss", SOURCE["Gneiss"])
        shoulder = Ridge.shoulder(gneiss)
        with self.assertRaises(ValueError):
            Ridge.shoulder(gneiss+"// owner edit")
        self.assertEqual(shoulder.split("// Mips filter")[1], gneiss.split("// Mips filter")[1])
        self.assertIn("float2(vaUVW.y,-vaUVW.x)", shoulder)
        self.assertIn("float3(-vaN.y,vaN.x,0.)", shoulder)
        self.assertIn("smoothstep(.53,.91,bed)", shoulder)
        weights = shoulder.split("float3 vaWeight =")[1].split("float3 vaBase")[0]
        self.assertNotRegex(weights, r"dpdx|dpdy|ddx|ddy")
        self.assertEqual(Ridge.PARAMS["TileCm"]*10, F1["width_mm"])
        self.assertNotRegex(Ridge.LEDGE, r"GroundWetness|Camera|WorldPositionOffset|PixelDepthOffset|Time")
        # Test exposed, buried and partially covered stone using actual
        # linear F1 packed fields. Sweep rain through both endpoints.
        path = Bake.DEST / "F1/T_Gneiss_ORH.tga"
        data = np.frombuffer(path.read_bytes(), np.uint8, offset=18).reshape(1024,1024,3)
        height, rough, ao = data[::4,::4].transpose(2,0,1).astype(np.float32)/255
        crown = np.clip((height-.5)*2.4, -.39,.39)
        last = -1.
        for alpha in np.linspace(0.,1.,17,dtype=np.float32):
            cover = Bake.smooth(.08,.90,alpha+crown*alpha*(1-alpha)*1.6*Ridge.PARAMS["BedDetail"])
            self.assertTrue(np.all(cover>=last))
            if alpha in (0.,1.):
                self.assertTrue(np.all(cover==alpha))
            last = cover
            for z in (.0,.7,1.):
                water = Bake.mix(.76, Bake.sat(.83-.36*crown+.19*(1-ao)+.065*z), cover)
                dry = Bake.mix(.72,np.clip(rough+.042*(1-z),.41,.96),cover*Ridge.PARAMS["BedDetail"])
                wet = np.maximum(.24,dry-.34*water)
                self.assertTrue(np.all((wet>=.24)&(wet<dry)&(dry<=.96)))
                self.assertTrue(np.all((1-.35*water>=.65)&(1-.35*water<1)))

    def test_approved_sources_and_footprints(self):
        for kind, body in SOURCE.items():
            with self.assertRaises(ValueError):
                Surfaces.derive(kind, body+"// owner change")
            code = Surfaces.derive(kind, body)
            self.assertEqual(code.count("GroundWetness"), body.count("GroundWetness"))
            self.assertEqual(code.count("SurfaceAO ="), 1)
            mix_line, = [line for line in code.splitlines() if "float vaAmount =" in line]
            self.assertNotRegex(mix_line, r"footprint|vaReach")
            self.assertEqual(code.count("vaReach"), 2)  # declaration + fine normal only
            self.assertNotRegex(code, r"WorldPositionOffset|PixelDepthOffset")
            if kind == "Duff":
                self.assertIn(layer("M_StreamDeposits"), code)
                self.assertIn("soak*gravel", code)
                self.assertLess(code.index("vaHigh"), code.index("float reservoir"))
                self.assertLess(code.index("float reservoir"), code.index("float2 printDelta"))
            else:
                for key in ("VeinWidth", "StoneRelief", "LichenCover", "ContactDirt"):
                    self.assertIn(key, code)

    def test_bake(self):
        digest = hashlib.sha256(Path(Bake.__file__).read_bytes().replace(b"\r", b"")).hexdigest()
        self.assertEqual(digest, F1["source_sha256"])
        self.assertEqual(F1["width_mm"], Surfaces.PARAMS["TileCm"]*10)
        self.assertEqual(F1["seeds"], Bake.SEEDS)
        bars = Path(Bake.__file__).with_name("Shingle.py").read_bytes()
        self.assertEqual(hashlib.sha256(bars.replace(b"\r", b"")).hexdigest(), F2["source_sha256"])
        self.assertEqual(F2["width_mm"], Surfaces.BAR_PARAMS["ShingleCm"]*10)
        for kind in Bake.SEEDS | F2["seeds"]:
            edition, manifest = ("F2", F2) if kind == "Shingle" else ("F1", F1)
            arrays = {}
            for channel in Surfaces.CHANNELS:
                name = f"T_{kind}_{channel}.tga"
                binary = (Bake.DEST / edition / name).read_bytes()
                self.assertEqual(hashlib.sha256(binary).hexdigest(), manifest["files"][name]["sha256"])
                self.assertEqual(len(binary), manifest["files"][name]["bytes"])
                self.assertEqual(binary[:18], Bake.tga(np.zeros((1024, 1024, 3), np.uint8))[:18])
                field = np.frombuffer(binary, np.uint8, offset=18).reshape(1024, 1024, 3)
                arrays[channel] = field[..., ::-1].astype(np.float32)/255
                # A tile seam should be no stronger than other scanline changes.
                for axis in (0, 1):
                    f = arrays[channel]
                    line = np.mean(np.abs(f - np.roll(f, 1, axis)), axis=(1-axis, 2))
                    self.assertLess(line[0], 1.15*np.percentile(line, 99.5), (kind, channel, axis))
            norm = 2*arrays["Normal"]-1
            self.assertLess(np.max(np.abs(np.linalg.norm(norm, axis=2)-1)), .008)
            self.assertGreater(norm[..., 2].min(), .1)
            ao, rough, height = arrays["ORH"].transpose(2, 0, 1)
            self.assertGreater(rough.min(), .35)
            self.assertLess(rough.max(), .98)
            self.assertGreater(ao.mean(), .74)
            self.assertGreater(np.std(height), .04)
            self.assertLess(np.mean((height == 0) | (height == 1)), .001)
            for k, axis in enumerate((1, 0)):
                slope = np.roll(height, -1, axis)-np.roll(height, 1, axis)
                # Includes wraparound. Reversing the green channel fails Y.
                self.assertLess(np.corrcoef(slope.ravel(), norm[..., k].ravel())[0, 1], -.90)
            print(kind, "roughness, AO, height mm (p05/50/95)",
                  np.round([np.percentile(v, [5, 50, 95]) for v in (rough, ao, 32*height-16)], 3))

    def test_bank(self):
        floor = Surfaces.derive("Duff", SOURCE["Duff"])
        shingle = Surfaces.with_shingle(floor)
        self.assertEqual(shingle.replace(Surfaces.SHINGLE, ""), floor)
        self.assertLess(shingle.index("float2 vbDX"), shingle.index("if (vbZone"))
        self.assertLess(shingle.index("float vbWet"), shingle.index("float2 printDelta"))
        self.assertIn("max(gravel,vbShore)", shingle)
        self.assertIn("max(max(soak*gravel,damp),absorption)", shingle)
        with self.assertRaises(ValueError):
            Surfaces.with_shingle(shingle)

    def test_wrapped_height_normal(self):
        tile = Bake.Tile(9, 64)
        h = 4*np.sin(2*np.pi*tile.v)
        normal = Bake.pack(tile, np.zeros_like(h)[..., None], h, np.ones_like(h)*.8)["Normal"]
        self.assertTrue(np.all(normal[[0, -1], :, 1] < 128))
        self.assertTrue(np.all(normal[32, :, 1] > 128))


def compile_body(dxc, kind, original, candidate, distance=False):
    berm = kind=="Berm"
    mulch = kind in ("Mulch","Massif","Colluvium","Ecotone","ForestFloor")
    understory = kind=="Understory" or mulch
    drift = kind in ("Drift","Swale") or berm or understory
    litter = kind in ("Litter","Sod","Regolith") or drift
    habitat = kind=="Catchment" or litter
    fracture = habitat or kind in ("Fracture","Humus","Facies")
    cliff = kind=="Escarpment" or fracture
    valley = kind=="Watershed" or cliff
    if valley:
        code = Watershed.from_duff(Surfaces.derive("Duff", original))
        if cliff:
            code = Escarpment.derive(code)
        if fracture:
            code = Fracture.derive(code)
        if kind=="Humus":
            code = Humus.derive(code)
        if kind=="Facies":
            code = Facies.derive(code)
        if habitat:
            code = Catchment.derive(code)
        if litter:
            code = LitterLayer.derive(code)
        if kind=="Regolith":
            code = Headwall.regolith(code)
        if kind=="Sod":
            code = SodLayer.derive(code)
        if drift:
            code = SwaleLayer.derive(code) if kind=="Swale" or mulch else DriftLayer.derive(code)
        if berm:
            code = BermLayer.derive(code)
        if understory:
            code = Mulch.derive(code) if mulch else Understory.derive(code)
        if kind=="Massif":
            code = Massif.derive(code)
        if kind=="Colluvium":
            code = Colluvium.derive(code)
        if kind=="Ecotone":
            code = Ecotone.derive(code)
        if kind=="ForestFloor":
            code = ForestFloor.derive(code)
    elif kind == "Bedrock":
        code = Bedrock.bedrock(Surfaces.derive("Duff", original))
    elif kind == "Outcrop":
        code = Bedrock.OUTCROP
    elif kind == "Shingle":
        code = Surfaces.with_shingle(Surfaces.derive("Duff", original))
    elif kind == "Shoulder":
        code = Ridge.shoulder(Surfaces.derive("Gneiss", original))
    elif kind == "Foliation":
        code = Headwall.foliation(Surfaces.derive("Gneiss", original))
    elif kind == "StoneSeat":
        code = StoneSeat.derive(Surfaces.derive("Gneiss", original))
    elif kind == "Ledge":
        code = Ridge.LEDGE
    else:
        code = Surfaces.derive(kind, original) if candidate else original
    if distance:
        code = Distance.derive(kind, code)
    head = HEADER.split("void main")[0]
    head += "cbuffer Extra { float TileCm, SurfaceMix, ReliefGain, Roughness, Variation;\n"
    head += "float LichenCover, ContactDirt, StoneRelief, VeinWidth; float3 Tint, Palette;\n"
    head += "float " + ",".join(Surfaces.BAR_PARAMS) + "; float BedDetail, Wetness;\n"
    head += "float " + ",".join(Bedrock.PARAMS) + ", CliffMix;\n"
    if valley:
        head += "float " + ",".join(Watershed.PARAMS) + ";\n"
    if cliff:
        head += "float " + ",".join(Escarpment.PARAMS) + ";\n"
    if fracture:
        head += "float " + ",".join(Fracture.PARAMS) + ";\n"
    if kind=="Humus":
        head += "float " + ",".join(Humus.PARAMS) + ";\n"
    if kind=="Facies":
        head += "float " + ",".join(Facies.PARAMS) + ";\n"
    if habitat:
        head += "float " + ",".join(Catchment.PARAMS) + ";\n"
    if litter:
        head += "float4 VlOrigin; float " + ",".join(LitterLayer.PARAMS) + ";\n"
    if kind=="Sod":
        head += "float " + ",".join(SodLayer.PARAMS) + ";\n"
    if drift:
        head += "float " + ",".join(DriftLayer.PARAMS) + ";\n"
    if berm:
        head += "float " + ",".join(BermLayer.PARAMS) + ";\n"
    if understory:
        head += "float " + ",".join(Mulch.PARAMS if mulch else Understory.PARAMS) + ";\n"
    if kind=="Massif":
        head += "float " + ",".join(Massif.PARAMS) + ";\n"
    if kind=="Colluvium":
        head += "float " + ",".join(Colluvium.PARAMS) + ";\n"
    if kind=="Ecotone":
        head += "float " + ",".join(Ecotone.PARAMS) + ";\n"
    if kind=="ForestFloor":
        head += "float " + ",".join(ForestFloor.PARAMS) + ";\n"
    if kind=="StoneSeat":
        head += "float4 SeatOrigin; float " + ",".join(StoneSeat.PARAMS) + ";\n"
    head += "float SoilPrintCount; float4 " + ",".join(PINS[1:]) + "; };\n"
    if cliff:
        head += "Texture2D VfField; SamplerState VfFieldSampler;\n"
    if kind=="Massif":
        head += "Texture2D VxField;\n"
    if fracture:
        head += "Texture2D VgField; SamplerState VgFieldSampler;\n"
    if litter:
        head += "Texture2D " + ",".join(LitterLayer.MAPS) + ";\n"
    if kind=="Sod":
        head += "Texture2D VsField;\n"
    if drift:
        head += "Texture2D VrField;\n"
    if berm:
        head += "Texture2D VoField;\n"
    if kind=="StoneSeat":
        head += "Texture2D SeatGrid;\n"
    for prefix in ("Va", "Vb", "Vc"):
        for channel in Surfaces.CHANNELS:
            head += f"Texture2D {prefix}{channel}Map; SamplerState {prefix}{channel}MapSampler;\n"
    head += """
#define Texture2DSample(T,S,Q) T.Sample(S,Q)
float4 UnpackNormalMap(float4 t) {
    float2 xy=t.xy*2-1;
    return float4(xy,sqrt(saturate(1-dot(xy,xy))),1);
}
void main(float3 PositionCm:TEXCOORD0, float4 VertexData:COLOR0, float2 BankUV:TEXCOORD1,
          float3 LocalCm:TEXCOORD2, float3 RockNormal:TEXCOORD3,
          out float4 A:SV_Target0, out float4 B:SV_Target1) {
    float SandPotential=VertexData.a, SurfaceRough, SurfaceAO=1;
    float3 SurfaceNormal;
"""
    if valley:
        head = head.replace("float3 RockNormal:TEXCOORD3,", "float3 RockNormal:TEXCOORD3, "
                            "float2 RockUV:TEXCOORD4, float2 SoilUV:TEXCOORD5,")
    if habitat:
        head = head.replace("float2 SoilUV:TEXCOORD5,", "float2 SoilUV:TEXCOORD5, float2 HabitatUV:TEXCOORD6,")
    if kind=="Colluvium":
        head = head.replace("float2 HabitatUV:TEXCOORD6,", "float2 HabitatUV:TEXCOORD6, float2 VuCover:TEXCOORD7,")
    if valley or kind in ("Bedrock","Outcrop"):
        head += """
    struct PixelInputs { float3x3 TangentToWorld; } Parameters;
    Parameters.TangentToWorld = float3x3(float3(1,0,0),float3(0,1,0),RockNormal);
"""
    if kind in ("Ledge","Outcrop"):
        head += """
    float3 Point=PositionCm, RidgeNormal=RockNormal, Pigment=VertexData.rgb;
    float Edge=VertexData.a;
    float3 ShelfNormal;
    float ShelfRough, ShelfAO;
"""
    before, expr = code.split("return saturate(")
    harness = head + before + "A=float4(saturate(" + expr.strip().removesuffix(";")
    prefix = "Shelf" if kind == "Ledge" else "Surface"
    harness += f",{prefix}Rough); B=float4({prefix}Normal,{prefix}AO); }}\n"
    with tempfile.TemporaryDirectory(dir=Bake.DEST) as temp:
        src, asm = Path(temp)/"shader.hlsl", Path(temp)/"shader.asm"
        if kind=="Colluvium":
            vs = Path(temp)/"load.hlsl"
            vs.write_text("float2 main(float2 DepositUV:TEXCOORD5):TEXCOORD7 {\n"+Colluvium.VERTEX+"\n}")
            subprocess.run([dxc,"-T","vs_6_0","-O3","-E","main",str(vs),"-Fo",str(vs.with_suffix(".dxil"))],
                           check=True)
        src.write_text(harness, encoding="utf-8")
        subprocess.run([dxc, "-T", "ps_6_0", "-O3", "-E", "main", str(src),
                        "-Fc", str(asm), "-Fo", str(src.with_suffix(".dxil"))], check=True)
        output = asm.read_text()
        samples = len(re.findall(r"call .*@dx\.op\.sample(?:Grad|Level)?\.", output))
        print(kind, "F4B" if distance else "candidate" if candidate else "baseline", "sample calls", samples,
              "DXIL bytes", src.with_suffix(".dxil").stat().st_size)
        reads = {"Gneiss": 9, "Duff": 3, "Shingle": 6, "Shoulder": 9, "Ledge": 3,
                 "Bedrock": 9, "Outcrop": 6, "Watershed": 12, "Escarpment": 16, "Fracture": 18,
                 "Humus": 18, "Facies": 18, "Catchment": 18, "Litter": 22, "StoneSeat": 9,
                 "Sod": 24, "Drift": 24, "Swale": 24, "Berm": 26, "Understory": 26, "Mulch": 26,
                 "Foliation": 9, "Regolith": 22, "Massif": 28, "Colluvium": 26, "Ecotone": 26, "ForestFloor": 26}
        if kind=="StoneSeat" and len(re.findall(r"call .*@dx\.op\.textureLoad\.",output))!=3:
            raise ValueError("Missing dry contact triangle")
        if samples != (reads[kind] if candidate else 0):
            raise ValueError("Unexpected sample count")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dxc", type=Path)
    args = parser.parse_args()
    if args.dxc:
        for k, s in SOURCE.items():
            for upgraded in (False, True):
                compile_body(args.dxc, k, s, upgraded)
        compile_body(args.dxc, "Shingle", SOURCE["Duff"], True)
        compile_body(args.dxc, "Shoulder", SOURCE["Gneiss"], True)
        compile_body(args.dxc, "Ledge", None, True)
        compile_body(args.dxc, "Bedrock", SOURCE["Duff"], True)
        compile_body(args.dxc, "Outcrop", None, True)
        compile_body(args.dxc, "Bedrock", SOURCE["Duff"], True, distance=True)
        compile_body(args.dxc, "Outcrop", None, True, distance=True)
        compile_body(args.dxc, "Watershed", SOURCE["Duff"], True)
        compile_body(args.dxc, "Escarpment", SOURCE["Duff"], True)
        compile_body(args.dxc, "Fracture", SOURCE["Duff"], True)
        compile_body(args.dxc, "Humus", SOURCE["Duff"], True)
        compile_body(args.dxc, "Facies", SOURCE["Duff"], True)
        compile_body(args.dxc, "Catchment", SOURCE["Duff"], True)
        compile_body(args.dxc, "Litter", SOURCE["Duff"], True)
        compile_body(args.dxc, "StoneSeat", SOURCE["Gneiss"], True)
        compile_body(args.dxc, "Sod", SOURCE["Duff"], True)
        compile_body(args.dxc, "Drift", SOURCE["Duff"], True)
        compile_body(args.dxc, "Swale", SOURCE["Duff"], True)
        compile_body(args.dxc, "Berm", SOURCE["Duff"], True)
        compile_body(args.dxc, "Understory", SOURCE["Duff"], True)
        compile_body(args.dxc, "Mulch", SOURCE["Duff"], True)
        compile_body(args.dxc, "Massif", SOURCE["Duff"], True)
        compile_body(args.dxc, "Colluvium", SOURCE["Duff"], True)
        compile_body(args.dxc, "Ecotone", SOURCE["Duff"], True)
        compile_body(args.dxc, "ForestFloor", SOURCE["Duff"], True)
        compile_body(args.dxc, "Foliation", SOURCE["Gneiss"], True)
        compile_body(args.dxc, "Regolith", SOURCE["Duff"], True)
    unittest.main(argv=[sys.argv[0]], verbosity=2)
