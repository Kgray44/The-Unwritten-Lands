"""Opt-in private Lantern Hollow content stage (never a Git binary input)."""
from __future__ import annotations
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import tempfile
import AspenAdmission
import AlderNativeAdmission
import OrganicFloorAdmission as Organic
import RayFallbackAdmission
import InstancedMaterialAdmission
import RayProxyAdmission

ROOTS = ("Foundry", "BlackAlder", "MSPresets", "Megaplant_Library")
REFERENCE_MAP = "/Game/Foundry/L_LanternHollow"
REQUIRED = {"Content/Foundry/L_LanternHollow.umap", "Content/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_WildwoodLantern_ORH.uasset", "Content/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_WildwoodLantern_CliffORH.uasset"}
SPRUCE_BASE = "Content/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/"
RUNTIME_SPRUCE = {
    SPRUCE_BASE + f"Tree_Norway_Spruce_01_{variant}{suffix}.uasset"
    for variant in "ABCD" for suffix in ("", "_Skeleton")
}
EDITOR_GRAPH = SPRUCE_BASE + "PVE_Norway_Spruce_01.uasset"
SPRUCE_MASTER_SOURCE = "/ProceduralVegetationEditor/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
SPRUCE_MASTER_RUNTIME = "/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
MATERIAL_ROOT = "Content/Megaplant_Library/RuntimeMaterials/"
SPRUCE_INSTANCES = {
    "Content/Megaplant_Library/Tree_Norway_Spruce/Materials/" + name + ".uasset"
    for name in ("MI_Norway_Spruce_Bark_01","MI_Norway_Spruce_Foliage_01")
}
REQUIRED |= RUNTIME_SPRUCE | SPRUCE_INSTANCES | {"Content/"+SPRUCE_MASTER_RUNTIME.removeprefix("/Game/")+".uasset"}
REQUIRED_HISM_MATERIALS = {
    "Content/Foundry/Scans/Fern/fern_02_2k/Materials/fern_02.uasset",
    "Content/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01.uasset",
    "Content/Foundry/Scans/Moss/rock_moss_set_01_2k/Materials/rock_moss_set_01.uasset",
    "Content/Foundry/Scans/Flower/dandelion_01_2k/Materials/dandelion_01.uasset",
    "Content/Foundry/Scans/Stone/SM_xlnkecr_tier_2/Materials/MI_xlnkecr.uasset",
    "Content/Foundry/Scans/Cliff/xibjbg3_tier_1/Materials/MI_xibjbg3.uasset",
    "Content/Foundry/Scans/Log/dead_tree_trunk_2k/Materials/dead_tree_trunk.uasset",
    "Content/Foundry/Scans/Roots/pine_roots_2k/Materials/pine_roots_a.uasset",
    "Content/Foundry/Scans/Roots/pine_roots_2k/Materials/pine_roots_b.uasset",
}
REQUIRED |= REQUIRED_HISM_MATERIALS
GROUND_SOURCE_MASTER="/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/M_Mulch"
GROUND_SOURCE_INSTANCE="/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch"
GROUND_RUNTIME_MASTER="/Game/Foundry/RuntimeTerrain/M_LanternWildwoodGround"
GROUND_RUNTIME_INSTANCE="/Game/Foundry/RuntimeTerrain/MI_LanternWildwoodGround"
GROUND_RUNTIME_ROOT="Content/Foundry/RuntimeTerrain/"
GROUND_REQUIRED={
    GROUND_RUNTIME_ROOT+"M_LanternWildwoodGround.uasset":("2521440cff9d67da629a5425cad1ed1f23ad2539bdafd5960b0c472485122dba",125815),
    GROUND_RUNTIME_ROOT+"MI_LanternWildwoodGround.uasset":("8f56bf8896abc38b839464dfcd0a9bc914ccc4da5dbc3dc0e221874084ff2083",11592),
}
GROUND_SOURCE_CODE_SHA="48cc113ae7ba661ce52d0bf8cb1dd9124d69c64dda9c027a2e85c6a50f18a788"
GROUND_RUNTIME_CODE_SHA="783384001735bfad6e2a31b32ac603188d505f8f7fb4c879d86bf9ed29331e08"
GROUND_VIBRANT_CODE_SHA="e16f04aa8516e210f36b254f067f20c3be66c8f2b8d408866153f63600f6ef50"
GROUND_ECOLOGY_POLICY="habitat_litter_scan_composite_v3"
GROUND_V2_BINDINGS={"LanternGroundMix":"MaterialExpressionScalarParameter","LanternReliefCm":"MaterialExpressionScalarParameter","LanternCameraCm":"MaterialExpressionCameraPositionWS"}
GROUND_V3_BINDINGS={**GROUND_V2_BINDINGS,"LanternEcology":"MaterialExpressionScalarParameter"}
GROUND_DERIVATION="Exact copied private comparison ground shader with native scan microrelief; semantic/physical overrides unchanged"
REQUIRED |= set(GROUND_REQUIRED)
GRASS_SOURCE="/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01"
GRASS_OPAQUE="/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque"
GRASS_OPAQUE_FILE="Content/Foundry/RuntimeFoliage/MI_LanternGrassOpaque.uasset"
GRASS_GLTF_SHA="aed63929a83fb694e6884e3a5c0fdb962ab8cf9153830247c8201a482ff02664"
GRASS_COLOR_SHA="f768aa68daf14f37a92dd96621628a5252b169f4d94b4d1cc830d62cd3ac9e68"
GRASS_DERIVATION="Exact source grass MIC opacity-only correction: RGB JPEG and all 17 native polygon meshes have alpha 1"
GRASS_NATIVE_TEXTURE="/Game/Foundry/Scans/Grass/grass_medium_01_2k/Textures/grass_medium_01_diff-grass_medium_01_alpha"
GRASS_NATIVE_TEXTURE_SHA="8c8f7133b8fd0fb78c5def206b383ddcaa0dfd42540fcb6458572d1e129786bc"
GRASS_NATIVE_ALPHA_PNG_SHA="1d8e2055ee0616067b9ae6a73120d4ccc164652271739e7ab38447331a56f6a8"
GRASS_NATIVE_AUDIT_SHA="17a8411788ec41f2f7fd48567deeb9288cea21c29fecf4406c2eeecc137b252f"
ALDER_WIND_ROOT="Content/BlackAlder/RuntimeWind/"
ALDER_WIND_SOURCE_FUNCTION="/Game/MSPresets/MS_Foliage_Material/MaterialFunctions/Foliage/MF_SimpleWind"
ALDER_WIND_SOURCE_MASTER="/Game/MSPresets/MS_Foliage_Material/MasterMaterials/MA_Foliage"
ALDER_WIND_GRAPH_SHA="79fa936c40176ea65e81cc8d64d0b1196d3bbdbadc9dd08d81f52febf896793f"
ALDER_WIND_MASTER_SHA="b2f3de5a8b230b1ec5dc829242d62aa350785a2e73cb9e503e070d93ded7213f"
ALDER_WIND_SHADER_SHA="0ba30485f4693fa106d630b66a980db7bf0ccdbed1591fa31660adf5b0606fdb"
ALDER_BOUNDED_SHADER_SHA="57903d0479f38810e1f070a1ee6a0fc22807cc0b49b979ea59642e952c683a10"
ALDER_FLUTTER_SHADER_SHA="5874e9033ebdef0a75c1a58c78f786b757f827a309d0c792c9e8f1ec1116032f"
ALDER_WIND_MIS={"/Game/BlackAlder/Materials/SimpleWind/MI_BlackAlder_"+n for n in
    ("Decoration","Sapling_TwoSided","Tileable","Trunk_01","Trunk_02","TwoSided")}
ALDER_WIND_PARENT="/Game/BlackAlder/Materials/SimpleWind/MAI_BlackAlder"
ALDER_WIND_SOURCES=ALDER_WIND_MIS|{ALDER_WIND_PARENT,ALDER_WIND_SOURCE_FUNCTION,ALDER_WIND_SOURCE_MASTER}

GROUND_V4_BINDINGS={**GROUND_V3_BINDINGS,**Organic.BINDINGS}

def ground_ecology_version(ground):
    """Admit exactly the previous V2 or source-authentic V3 composition."""
    if not isinstance(ground,dict):return None
    if (ground.get("runtime_code_sha256")==GROUND_RUNTIME_CODE_SHA
            and ground.get("new_input_bindings")==GROUND_V2_BINDINGS
            and not any(name in ground for name in ("ecology_policy","ecology_default","prior_runtime_code_sha256","minimum_scan_share","actual_source_channels"))):return 2
    if (ground.get("runtime_code_sha256")==GROUND_VIBRANT_CODE_SHA
            and ground.get("new_input_bindings")==GROUND_V3_BINDINGS
            and ground.get("ecology_policy")==GROUND_ECOLOGY_POLICY
            and type(ground.get("ecology_default")) in (float,int) and ground["ecology_default"]==1.
            and ground.get("prior_runtime_code_sha256")==GROUND_RUNTIME_CODE_SHA
            and ground.get("minimum_scan_share")==.42
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 3
    if (ground.get("runtime_code_sha256")==Organic.UPLAND_SM5_SHA
            and ground.get("new_input_bindings")=={**GROUND_V3_BINDINGS,**Organic.UPLAND_BINDINGS}
            and ground.get("ecology_policy")==Organic.UPLAND_SM5_POLICY and ground.get("prior_runtime_code_sha256")==Organic.UPLAND_SHA
            and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 8
    if (ground.get("runtime_code_sha256")==Organic.UPLAND_SHA
            and ground.get("new_input_bindings")=={**GROUND_V3_BINDINGS,**Organic.UPLAND_BINDINGS}
            and ground.get("ecology_policy")==Organic.UPLAND_POLICY and ground.get("prior_runtime_code_sha256")==Organic.GLADE_SHA
            and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 7
    if (ground.get("runtime_code_sha256")==Organic.GLADE_SHA
            and ground.get("new_input_bindings")=={**GROUND_V3_BINDINGS,**Organic.GLADE_BINDINGS}
            and ground.get("ecology_policy")==Organic.GLADE_POLICY and ground.get("prior_runtime_code_sha256")==Organic.FINISH_SHA
            and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 6
    if (ground.get("runtime_code_sha256")==Organic.FINISH_SHA
            and ground.get("new_input_bindings")=={**GROUND_V3_BINDINGS,**Organic.FINISH_BINDINGS}
            and ground.get("ecology_policy")==Organic.FINISH_POLICY and ground.get("prior_runtime_code_sha256")==Organic.SHA
            and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 5
    if (ground.get("runtime_code_sha256")==Organic.SHA and ground.get("new_input_bindings")==GROUND_V4_BINDINGS
            and ground.get("ecology_policy")==Organic.POLICY and ground.get("prior_runtime_code_sha256")==Organic.PRIOR
            and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
            and ground.get("actual_source_channels")==["color","normal","roughness","occlusion"]):return 4
    return None


def verify_grass_opaque(raw,filemap):
    extra={p for p in filemap if p.startswith("Content/Foundry/RuntimeFoliage/")}
    data=raw.get("runtime_grass_opaque")
    if not extra and data is None:return False
    source=filemap.get("Content/"+GRASS_SOURCE.removeprefix("/Game/")+".uasset")
    runtime=filemap.get(GRASS_OPAQUE_FILE)
    native_source=filemap.get("Content/"+GRASS_NATIVE_TEXTURE.removeprefix("/Game/")+".uasset")
    if (extra!={GRASS_OPAQUE_FILE} or not isinstance(data,dict) or not source or not runtime
            or data.get("source_package")!=GRASS_SOURCE or data.get("derived_package")!=GRASS_OPAQUE
            or data.get("gltf_sha256")!=GRASS_GLTF_SHA or data.get("base_color_sha256")!=GRASS_COLOR_SHA
            or data.get("mesh_primitives")!=17 or data.get("vertex_attributes")!=["NORMAL","POSITION","TEXCOORD_0"]
            or data.get("alpha_mode")!="BLEND" or type(data.get("source_alpha")) not in (float,int) or data["source_alpha"]!=1
            or data.get("base_color_jpeg_components")!=3 or data.get("metallic_factor")!=0 or data.get("double_sided") is not True
            or not native_source or native_source["sha256"]!=GRASS_NATIVE_TEXTURE_SHA
            or data.get("native_texture")!=GRASS_NATIVE_TEXTURE or data.get("native_texture_sha256")!=GRASS_NATIVE_TEXTURE_SHA
            or data.get("native_alpha_export_format")!="PNG_RGBA8" or data.get("native_alpha_export_sha256")!=GRASS_NATIVE_ALPHA_PNG_SHA
            or data.get("native_alpha_audit_sha256")!=GRASS_NATIVE_AUDIT_SHA
            or data.get("native_alpha")!={"width":2048,"height":2048,"pixels":4194304,"minimum":255,"maximum":255,"explicit_alpha_bits":8}
            or data.get("native_export_transparent_control")!={"width":4096,"height":4096,"pixels":16777216,"minimum":0,"maximum":255,"explicit_alpha_bits":8}
            or data.get("new_blend_mode")!="OPAQUE" or data.get("native_source_blend")!="TRANSLUCENT" or data.get("native_derived_blend")!="OPAQUE"
            or not all(data.get(x) is True for x in ("parameter_overrides_preserved","two_sided_preserved","shading_model_preserved","instanced_static_meshes","nanite_usage_preserved","source_package_unchanged","serialized_reopen_verified","native_pre_save_blend_override","native_post_save_blend_override","native_fresh_process_blend_override"))
            or type(data.get("dependency_packages_checked")) is not int or data["dependency_packages_checked"]<1 or data.get("missing_dependencies")!=[]
            or data.get("source_sha256")!=source["sha256"] or data.get("runtime_sha256")!=runtime["sha256"]
            or runtime.get("derived") is not True or runtime.get("derivation")!=GRASS_DERIVATION
            or runtime.get("source_sha256")!=source["sha256"] or runtime.get("source_bytes")!=source["bytes"] or runtime["sha256"]==source["sha256"]):
        raise ValueError("Private exact opacity-only grass proof missing")
    return True


def bounded_alder_wind(wind):
    if not isinstance(wind,dict):return False
    proof=wind.get("bounded_source_v2")
    if wind.get("shader_sha256")==ALDER_WIND_SHADER_SHA:
        if proof is not None or wind.get("young_flutter_v3") is not None:raise ValueError("Private Alder unexpected bounded receipt on original shader")
        return False
    if (wind.get("shader_sha256") not in (ALDER_BOUNDED_SHADER_SHA,ALDER_FLUTTER_SHADER_SHA) or not isinstance(proof,dict)
        or proof.get("previous_shader_sha256")!=ALDER_WIND_SHADER_SHA
        or not re.fullmatch(r"[0-9a-f]{64}",proof.get("prior_receipt_sha256",""))
        or sorted(proof.get("only_changed_runtime_packages",[]))!=sorted(ALDER_WIND_ROOT+x+".uasset" for x in ("MF_SimpleWind","MA_Foliage"))
        or proof.get("exact_topology_unchanged") is not True or proof.get("native_compile_errors")!=[]
        or proof.get("original_author_and_masks_preserved") is not True):
        raise ValueError("Private exact bounded Alder native source proof missing")
    flutter=wind.get("young_flutter_v3")
    if wind["shader_sha256"]==ALDER_FLUTTER_SHADER_SHA:
        if (not isinstance(flutter,dict) or flutter.get("previous_shader_sha256")!=ALDER_BOUNDED_SHADER_SHA
            or not re.fullmatch(r"[0-9a-f]{64}",flutter.get("prior_receipt_sha256",""))
            or sorted(flutter.get("only_changed_runtime_packages",[]))!=sorted(ALDER_WIND_ROOT+x+".uasset" for x in ("MF_SimpleWind","MA_Foliage"))
            or flutter.get("exact_topology_unchanged") is not True or flutter.get("native_compile_errors")!=[]
            or flutter.get("original_author_and_masks_preserved") is not True
            or flutter.get("fresh_saved_node_verified") is not True
            or flutter.get("fresh_saved_shader_sha256")!=ALDER_FLUTTER_SHADER_SHA):
            raise ValueError("Private exact juvenile flutter native source proof missing")
    elif flutter is not None:
        raise ValueError("Unexpected juvenile flutter receipt on earlier shader")
    return True

def verify_alder_wind(raw,filemap):
    # Old genuine preview receipts remain admissible before this art option
    # exists; any partially installed derived package fails closed.
    present={p for p in filemap if p.startswith(ALDER_WIND_ROOT)}
    wind=raw.get("runtime_alder_wind")
    if not present and wind is None:return
    if (not isinstance(wind,dict) or wind.get("source_graph_sha256")!=ALDER_WIND_GRAPH_SHA
            or wind.get("shader_sha256") not in (ALDER_WIND_SHADER_SHA,ALDER_BOUNDED_SHADER_SHA,ALDER_FLUTTER_SHADER_SHA)
            or wind.get("direction_units") not in ("turns","radians","degrees")
            or wind.get("source_unchanged") is not True or wind.get("author_parameter_overrides_preserved") is not True
            or wind.get("native_compile_errors")!=[] or set(wind.get("actual_source_materials",[]))!=ALDER_WIND_MIS
            or set(wind.get("preserved_distant_impostors",[]))!={"/Game/BlackAlder/Materials/Impostor/MI_Impostor_Forest_0"+str(i) for i in range(1,7)}
            or not isinstance(wind.get("assets"),list)):
        raise ValueError("Private Alder native rooted shader proof missing")
    bounded_alder_wind(wind)
    if {x.get("source") for x in wind["assets"]}!=ALDER_WIND_SOURCES or len(wind["assets"])!=len(ALDER_WIND_SOURCES):
        raise ValueError("Private Alder exact source ancestry mismatch")
    expected={ALDER_WIND_ROOT+p.rsplit("/",1)[1]+".uasset" for p in ALDER_WIND_SOURCES}
    if present!=expected:raise ValueError("Private Alder partial or unexpected derivative set")
    for item in wind["assets"]:
        src=item["source"];runtime="/Game/BlackAlder/RuntimeWind/"+src.rsplit("/",1)[1]
        source=filemap.get("Content/"+src.removeprefix("/Game/")+".uasset")
        target=filemap.get("Content/"+runtime.removeprefix("/Game/")+".uasset")
        if (not source or not target or item.get("runtime")!=runtime or item.get("sha256")!=target["sha256"]
                or item.get("source_sha256")!=source["sha256"] or target.get("source_sha256")!=source["sha256"]
                or target.get("source_bytes")!=source["bytes"] or target.get("source_package")!=src
                or target.get("derived") is not True or source["sha256"]==target["sha256"]
                or type(item.get("dependency_count")) is not int or item["dependency_count"]<1):
            raise ValueError("Private Alder derived graph/material provenance mismatch")
        if (src==ALDER_WIND_SOURCE_FUNCTION and source["sha256"]!=ALDER_WIND_GRAPH_SHA
                or src==ALDER_WIND_SOURCE_MASTER and source["sha256"]!=ALDER_WIND_MASTER_SHA):
            raise ValueError("Private Alder exact author shader source package mismatch")

FLOOR = 30 * 1024**3


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024**2), b""):
            h.update(block)
    return h.hexdigest()


def beneath(root: Path, path: Path) -> Path:
    root = root.resolve()
    path = path.absolute()
    if not path.is_relative_to(root) or not path.resolve().is_relative_to(root):
        raise RuntimeError(f"Private Lantern path escapes its reviewed root: {path}")
    for parent in (path, *path.parents):
        if parent == root:
            break
        if parent.is_symlink() or (hasattr(parent, "is_junction") and parent.is_junction()):
            raise RuntimeError(f"Private Lantern reparse point refused: {parent}")
    return path


def entry_name(name: str) -> PurePosixPath:
    if not isinstance(name, str) or "\\" in name or ":" in name:
        raise ValueError("Private Lantern receipt contains invalid package path")
    p = PurePosixPath(name)
    if p.is_absolute() or len(p.parts) < 3 or p.parts[0] != "Content" or p.parts[1] not in ROOTS or ".." in p.parts or p.suffix not in (".uasset", ".umap", ".uexp", ".ubulk", ".uptnl") or str(p) != name:
        raise ValueError(f"Private Lantern package outside admitted roots: {name}")
    return p


def manifest(receipt: Path) -> list[dict]:
    raw = json.loads(receipt.read_text(encoding="utf-8"))
    files = raw.get("files")
    if not isinstance(files, list) or not files:
        raise ValueError("Private Lantern receipt lacks files")
    seen = set()
    for row in files:
        name = str(entry_name(row["package"]))
        if name.casefold() in seen or type(row.get("bytes")) is not int or row["bytes"] < 1 or not re.fullmatch(r"[0-9a-f]{64}", row.get("sha256", "")):
            raise ValueError("Invalid or duplicate private Lantern receipt entry")
        seen.add(name.casefold())
    if not REQUIRED.issubset({row["package"] for row in files}):
        raise ValueError("Private Lantern reference map or derived ORH package missing")
    # The source authoring graph is editor-only and fails packaged cook.
    # Require a native derivation witness, exact retained wind count, an
    # independently preserved original graph, and source identities.
    audit = raw.get("runtime_mesh_derivation")
    if (not isinstance(audit, dict)
            or audit.get("metadata_removed") != "ProceduralVegetationLink"
            or type(audit.get("audited_assets")) is not int
            or audit["audited_assets"] < len(RUNTIME_SPRUCE)
            or audit.get("retained_dynamic_wind") != 4
            or audit.get("authoring_graph_referencers") != []
            or audit.get("editor_plugin_referencers") != []):
        raise ValueError("Private Lantern native runtime derivation/wind witness missing")
    excluded = raw.get("excluded_editor_packages")
    if not isinstance(excluded, list) or len(excluded) != 1:
        raise ValueError("Private Lantern editor graph exclusion missing")
    graph = excluded[0]
    if (graph.get("package") != EDITOR_GRAPH
            or type(graph.get("bytes")) is not int or graph["bytes"] < 1
            or not re.fullmatch(r"[0-9a-f]{64}", graph.get("sha256", ""))
            or not isinstance(graph.get("reason"), str) or not graph["reason"]
            or EDITOR_GRAPH.casefold() in seen):
        raise ValueError("Private Lantern editor graph exclusion invalid")
    for row in files:
        if row["package"] in RUNTIME_SPRUCE:
            if (row.get("derived") is not True
                    or row.get("derivation") != "Strip editor-only ProceduralVegetationLink only"
                    or type(row.get("source_bytes")) is not int or row["source_bytes"] < 1
                    or not re.fullmatch(r"[0-9a-f]{64}", row.get("source_sha256", ""))
                    or row["source_sha256"] == row["sha256"]):
                raise ValueError("Private Lantern mandatory spruce provenance missing")
    material_audit=raw.get("runtime_material_derivation")
    if (not isinstance(material_audit,dict)
            or material_audit.get("source_master") != SPRUCE_MASTER_SOURCE
            or material_audit.get("runtime_master") != SPRUCE_MASTER_RUNTIME
            or type(material_audit.get("copied_assets")) is not int
            or material_audit["copied_assets"] < 1
            or material_audit.get("reparented_instances") != 2
            or material_audit.get("remaining_editor_dependencies") != []):
        raise ValueError("Private Lantern exact native material graph witness missing")
    material_copies=[r for r in files if r["package"].startswith(MATERIAL_ROOT) and r["package"].endswith(".uasset")]
    if len(material_copies)!=material_audit["copied_assets"]:
        raise ValueError("Private Lantern runtime material closure count differs")
    for row in files:
        if row["package"] in SPRUCE_INSTANCES or row in material_copies:
            if (row.get("derived") is not True or type(row.get("source_bytes")) is not int
                    or row["source_bytes"] < 1
                    or not re.fullmatch(r"[0-9a-f]{64}",row.get("source_sha256",""))):
                raise ValueError("Private Lantern source material provenance missing")
    # Native 250 demonstrated nine visible fallback materials despite
    # legitimate source assets. Require an audited live HISM usage
    # witness tied to every exact admitted package, not an assumption.
    hism=raw.get("runtime_hism_material_usage")
    if (not isinstance(hism,dict) or hism.get("required_usage")!="InstancedStaticMeshes"
            or type(hism.get("audited_assets")) is not int or hism["audited_assets"]<17
            or not isinstance(hism.get("materials"),list)
            or len(hism["materials"])!=hism["audited_assets"]):
        raise ValueError("Private Lantern native HISM material usage witness missing")
    filemap={x["package"]:x for x in files}
    verified=set()
    for item in hism["materials"]:
        name=item.get("file")
        row=filemap.get(name)
        expected_name="/Game/"+str(PurePosixPath(name).relative_to("Content").with_suffix("")) if row else None
        if (not row or name in verified or item.get("package")!=expected_name
                or item.get("runtime_sha256")!=row["sha256"]
                or item.get("source_sha256")!=row.get("source_sha256",row["sha256"])
                or item.get("instanced_static_meshes") is not True
                or item.get("nanite_preserved") is not True
                or item.get("parameter_overrides_preserved") is not True):
            raise ValueError("Private Lantern HISM usage provenance mismatch")
        if not item.get("had_usage") and (row.get("derived") is not True or row.get("source_sha256")==row["sha256"]):
            raise ValueError("Private Lantern newly enabled HISM usage missing actual derivation")
        verified.add(name)
    if not REQUIRED_HISM_MATERIALS.issubset(verified):
        raise ValueError("Private Lantern known fallback materials not all qualified")
    ground=raw.get("runtime_ground_derivation")
    if (not isinstance(ground,dict)
            or ground.get("source_master")!=GROUND_SOURCE_MASTER or ground.get("source_instance")!=GROUND_SOURCE_INSTANCE
            or ground.get("runtime_master")!=GROUND_RUNTIME_MASTER or ground.get("runtime_instance")!=GROUND_RUNTIME_INSTANCE
            or ground.get("source_code_sha256")!=GROUND_SOURCE_CODE_SHA
            or ground.get("microrelief_cm")!=2.8 or type(ground.get("parallax_steps")) is not int or ground["parallax_steps"]!=6
            or ground.get("height_channel")!="VaORHMap.B" or ground.get("actual_normal")!="VaNormalMap"
            or ground.get("original_custom_wires_preserved") is not True
            or ground_ecology_version(ground) not in (2,3,4,5,6,7,8)
            or ground["source_code_sha256"]==ground["runtime_code_sha256"]
            or ground.get("semantic_overrides_preserved") is not True or ground.get("source_packages_unchanged") is not True
            or type(ground.get("dependency_packages_checked")) is not int or ground["dependency_packages_checked"]<=0
            or ground.get("missing_dependencies")!=[]):
        raise ValueError("Private Lantern exact source-authentic ground derivation witness missing")
    if {p for p in filemap if p.startswith(GROUND_RUNTIME_ROOT)}!=set(GROUND_REQUIRED):
        raise ValueError("Private Lantern exactly two reviewed ground packages required")
    for package,(source_hash,source_bytes) in GROUND_REQUIRED.items():
        row=filemap[package]
        if (row.get("derived") is not True or row.get("derivation")!=GROUND_DERIVATION
                or row.get("source_sha256")!=source_hash or row.get("source_bytes")!=source_bytes
                or row["sha256"]==source_hash):
            raise ValueError("Private Lantern exact source ground package provenance mismatch")
    if ground_ecology_version(ground) in (4,5,6,7,8):
        validate=Organic.validate_upland_sm5 if ground_ecology_version(ground)==8 else Organic.validate_upland if ground_ecology_version(ground)==7 else Organic.validate_glade if ground_ecology_version(ground)==6 else Organic.validate_finish if ground_ecology_version(ground)==5 else Organic.validate
        try: validate(ground,filemap,json.loads(Path(__file__).with_name('OrganicFloorSourcePins.json').read_text(encoding='utf8')))
        except (AssertionError,KeyError,TypeError,ValueError) as exc:raise ValueError('Organic floor exact source or fresh native proof mismatch') from exc
    elif any(k.startswith(Organic.ROOT) for k in filemap):raise ValueError('Unqualified organic floor packages')
    verify_grass_opaque(raw,filemap)
    verify_alder_wind(raw,filemap)
    if raw.get("bytes") != sum(row["bytes"] for row in files):
        raise ValueError("Private Lantern receipt byte count mismatch")
    AspenAdmission.validate(raw,files)
    try: AlderNativeAdmission.validate(raw,files)
    except (AssertionError,KeyError,TypeError,ValueError) as exc:raise ValueError('Native Alder exact private trial closure mismatch') from exc
    try: RayFallbackAdmission.validate(raw,files,sha(receipt))
    except (AssertionError,KeyError,TypeError,ValueError,OSError) as exc:raise ValueError("Exact native ray fallback trial receipt not admitted") from exc
    try: InstancedMaterialAdmission.validate(raw,files,sha(receipt))
    except (AssertionError,KeyError,TypeError,ValueError,OSError) as exc:raise ValueError("Exact native instanced material trial receipt not admitted") from exc
    return files


def requested(root: Path, env=os.environ) -> dict | None:
    trial=env.get("UNWRITTEN_LANTERN_ASPEN_TRIAL")=="1"
    alder_trial=env.get("UNWRITTEN_LANTERN_NATIVE_ALDER_TRIAL")=="1"
    if alder_trial and not trial:raise RuntimeError("Native Alder trial requires explicit Aspen comparison")
    if env.get("UNWRITTEN_LANTERN_PRIVATE") != "1":
        if trial:raise RuntimeError("Aspen trial requires explicit private stage")
        return None
    root = root.resolve()
    stage_value = env.get("UNWRITTEN_LANTERN_STAGE")
    if not stage_value:
        raise RuntimeError("Explicit reviewed private Lantern stage required")
    stage = beneath(root, Path(stage_value))
    if stage == root or stage == root / "Source":
        raise RuntimeError("Refuse canonical source as private stage")
    receipt = beneath(stage, stage / "Saved/LanternPrivate/receipt.json")
    rows = manifest(receipt)
    raw=json.loads(receipt.read_text(encoding="utf-8"))
    version=ground_ecology_version(raw["runtime_ground_derivation"])
    ray_fallback=RayFallbackAdmission.validate(raw,rows,sha(receipt))
    material_usage=InstancedMaterialAdmission.validate(raw,rows,sha(receipt))
    if material_usage!=(env.get("UNWRITTEN_LANTERN_RT_INSTANCED_MATERIAL_TRIAL")=="1") or (material_usage and ray_fallback):
        raise RuntimeError("Explicit independent non-publishing instanced material diagnostic required")
    if ray_fallback!=(env.get("UNWRITTEN_LANTERN_RT_FALLBACK_TRIAL")=="1"):
        raise RuntimeError("Explicit non-publishing ray fallback diagnostic required")
    if (version in (7,8))!=(env.get("UNWRITTEN_LANTERN_UPLAND_TRIAL")=="1"):
        raise RuntimeError("Explicit non-publishing V7 upland diagnostic required")
    ecology=version in (3,4,5,6,7,8)
    opaque=verify_grass_opaque(raw,{r["package"]:r for r in rows})
    if env.get("UNWRITTEN_LANTERN_ECOLOGY")=="1" and not ecology:
        raise RuntimeError("Explicit Lantern V3 ground ecology author receipt required")
    if env.get("UNWRITTEN_LANTERN_GRASS_OPAQUE")=="1" and not opaque:
        raise RuntimeError("Explicit native opacity-only grass author receipt required")
    aspen=AspenAdmission.validate(raw,rows)
    if trial and not aspen:raise RuntimeError("Aspen trial requires actual native source receipt")
    alder=AlderNativeAdmission.validate(raw,rows)
    if alder_trial and not alder:raise RuntimeError("Native Alder trial requires fresh exact private closure")
    if alder and not alder_trial:raise RuntimeError("Native Alder study is not release-authorized")
    pivot=AlderNativeAdmission.validate_original_pivot(raw,rows)
    explicit_pivot=env.get("UNWRITTEN_LANTERN_ORIGINAL_PIVOT_TRIAL")=="1"
    if pivot!=explicit_pivot or (pivot and not alder_trial):raise RuntimeError("Explicit non-release original pivot diagnostic required")
    proxy=None
    if env.get("UNWRITTEN_LANTERN_RT_EXACT_PROXY_TRIAL")=="1":
        if not material_usage or env.get("UNWRITTEN_LANTERN_RT_ROSTER_DIAGNOSTIC")!="1":
            raise RuntimeError("Exact proxy is an independent nonpublishing corrected material diagnostic")
        proxy,extra=RayProxyAdmission.inspect(stage,rows,sha(receipt));rows=rows+extra
    total = sum(x["bytes"] for x in rows)
    if shutil.disk_usage(root).free < FLOOR + 3*total:
        raise RuntimeError("Private Lantern copy/cook estimate would breach 30 GiB D: reserve")
    return {"stage_relative": stage.relative_to(root).as_posix(), "receipt_sha256": sha(receipt), "files": len(rows), "bytes": total,
            "alder_wind_derived":any(row["package"].startswith(ALDER_WIND_ROOT) for row in rows),
            "ground_ecology_derived":ecology,"grass_opaque_derived":opaque,
            **({"ground_organic_derived":True} if version in (4,5,6,7,8) else {}),
            **({"ground_organic_finish":True} if version in (5,6,7,8) else {}),
            **({"ground_organic_glade":True} if version in (6,7,8) else {}),
            **({"ground_organic_upland":True} if version in (7,8) else {}),
            **({"ground_sm5_sampler":True} if version==8 else {}),
            **({"ray_fallback_trial":True} if ray_fallback else {}), **({"instanced_material_trial":True} if material_usage else {}),
            **({"exact_proxy_trial":proxy} if proxy else {}),
            **({"alder_wind_bounded":True} if bounded_alder_wind(raw.get("runtime_alder_wind")) else {}),
            **({"aspen_derived":True} if aspen else {}),**({"aspen_trial":True} if trial else {}),**({"native_alder_trial":True} if alder_trial else {}),**({"original_pivot_trial":True} if pivot else {})}


def _write_ledger(path: Path, rows: list[dict]) -> None:
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps({"files": rows}, indent=2), encoding="utf-8")
    os.replace(tmp, path)


def _matches(path: Path, row: dict) -> bool:
    return path.is_file() and path.stat().st_size == row["bytes"] and sha(path) == row["sha256"]


def cleanup(root: Path, dest: Path) -> None:
    """Remove only reviewed temporary canonical copies, never the private stage."""
    root = root.resolve(); dest = beneath(root, dest)
    ledger = beneath(root, root / "lantern-private-installed.json")
    if not ledger.exists():
        return
    rows = json.loads(ledger.read_text(encoding="utf-8"))["files"]
    for row in rows:
        p = beneath(dest, dest.joinpath(*entry_name(row["package"]).parts))
        if p.exists() and not _matches(p, row):
            raise RuntimeError(f"Modified canonical private asset preserved for review: {p}")
    for row in rows:
        p = beneath(dest, dest.joinpath(*entry_name(row["package"]).parts))
        if p.exists():
            p.unlink()
    ledger.unlink()


def verify_aspen_ticket(ticket,rows):
    present=any(r["package"].startswith(AspenAdmission.ROOT) for r in rows)
    if bool(ticket.get("aspen_derived"))!=present or (ticket.get("aspen_trial") and not present):
        raise RuntimeError("Private Aspen ticket differs from exact receipt")
    pivot=any(r["package"]=="Content/BlackAlder/Geometry/PivotPainter/SM_BlackAlder_Forest_04_PP.uasset" for r in rows)
    if bool(ticket.get("original_pivot_trial"))!=pivot or (pivot and not ticket.get("native_alder_trial")):raise RuntimeError("Original pivot diagnostic ticket mismatch")
    alder=any(r["package"].startswith(AlderNativeAdmission.PREFIX) for r in rows)
    if bool(ticket.get("native_alder_trial"))!=alder or (alder and not ticket.get("aspen_trial")):
        raise RuntimeError("Private native Alder trial ticket differs from exact receipt")

def install(root: Path, dest: Path, ticket: dict) -> list[str]:
    root = root.resolve(); dest = beneath(root, dest)
    rel = PurePosixPath(ticket["stage_relative"])
    if rel.is_absolute() or ".." in rel.parts:
        raise ValueError("Invalid private Lantern stage reference")
    stage = beneath(root, root.joinpath(*rel.parts))
    if stage == dest:
        raise RuntimeError("Refuse canonical source as private stage")
    receipt = beneath(stage, stage / "Saved/LanternPrivate/receipt.json")
    if sha(receipt) != ticket["receipt_sha256"]:
        raise RuntimeError("Private Lantern receipt changed after request")
    rows = manifest(receipt)
    raw=json.loads(receipt.read_text(encoding="utf-8"))
    version=ground_ecology_version(raw["runtime_ground_derivation"])
    if bool(ticket.get("ray_fallback_trial"))!=RayFallbackAdmission.validate(raw,rows,sha(receipt)):raise RuntimeError("Ray fallback diagnostic ticket mismatch")
    if bool(ticket.get("instanced_material_trial"))!=InstancedMaterialAdmission.validate(raw,rows,sha(receipt)):raise RuntimeError("Instanced material diagnostic ticket mismatch")
    ecology=version in (3,4,5,6,7,8)
    if bool(ticket.get('ground_organic_derived'))!=(version in (4,5,6,7,8)) or bool(ticket.get('ground_organic_finish'))!=(version in (5,6,7,8)) or bool(ticket.get('ground_organic_glade'))!=(version in (6,7,8)) or bool(ticket.get('ground_organic_upland'))!=(version in (7,8)) or bool(ticket.get('ground_sm5_sampler'))!=(version==8):raise RuntimeError('Private organic ground ticket mismatch')
    opaque=verify_grass_opaque(raw,{r["package"]:r for r in rows})
    if bool(ticket.get("ground_ecology_derived",False))!=ecology or bool(ticket.get("grass_opaque_derived",False))!=opaque:
        raise RuntimeError("Private ground/grass material ticket differs from exact receipt")
    rows=RayProxyAdmission.augment(stage,rows,sha(receipt),ticket.get("exact_proxy_trial"))
    if len(rows) != ticket["files"] or sum(x["bytes"] for x in rows) != ticket["bytes"]:
        raise RuntimeError("Private Lantern request differs from receipt")
    verify_aspen_ticket(ticket,rows)
    if bool(ticket.get("alder_wind_bounded"))!=bounded_alder_wind(raw.get("runtime_alder_wind")):raise RuntimeError("Bounded Alder receipt ticket mismatch")
    cleanup(root, dest)
    expected = {r["package"].casefold() for r in rows}
    for name in ROOTS:
        directory = beneath(dest, dest / "Content" / name)
        if directory.exists():
            for p in directory.rglob("*"):
                beneath(dest, p)
                if p.is_file() and p.relative_to(dest).as_posix().casefold() not in expected:
                    raise RuntimeError(f"Unexpected existing private package preserved: {p}")
    for row in rows:
        src = beneath(stage, stage.joinpath(*entry_name(row["package"]).parts))
        target = beneath(dest, dest.joinpath(*entry_name(row["package"]).parts))
        if not _matches(src, row):
            raise RuntimeError(f"Private Lantern source mismatch: {src}")
        if target.exists() and not _matches(target, row):
            raise RuntimeError(f"Existing private package would be overwritten: {target}")
    # Record ownership before copying. Existing byte-identical files may be
    # borrowed but never deleted by this installer.
    owned = [r for r in rows if not dest.joinpath(*entry_name(r["package"]).parts).exists()]
    ledger = beneath(root, root / "lantern-private-installed.json")
    _write_ledger(ledger, owned)
    try:
        for row in owned:
            p = dest.joinpath(*entry_name(row["package"]).parts)
            src = beneath(stage, stage.joinpath(*entry_name(row["package"]).parts))
            p.parent.mkdir(parents=True, exist_ok=True)
            beneath(dest, p.parent)
            fd, temp_name = tempfile.mkstemp(prefix=".lantern-stage-", dir=p.parent)
            os.close(fd); temp = Path(temp_name)
            try:
                shutil.copyfile(src, temp)
                if not _matches(temp, row):
                    raise RuntimeError(f"Copied private Lantern file did not match receipt: {p}")
                if p.exists():
                    raise RuntimeError(f"Private package target appeared during copy: {p}")
                os.replace(temp, p)
            finally:
                if temp.exists(): temp.unlink()
    except BaseException:
        cleanup(root, dest)
        raise
    print(f"Private Lantern stage verified: {len(rows)} files / {ticket['bytes']} bytes", flush=True)
    return [row["package"] for row in rows]


def cook_args(job: dict, src: Path) -> list[str]:
    ticket=job.get("lantern_private") or {}
    if ticket.get("ray_fallback_trial") or ticket.get("instanced_material_trial") or job.get("ray_roster_matched_diagnostic"):raise RuntimeError("Ray fallback/roster diagnostic has no package authority")
    if ticket.get("ground_organic_upland") and not (job.get("lantern_test_preview") is True and job.get("owner_v7_roster_preview") is True and ticket.get("ground_sm5_sampler") is True and ticket.get("receipt_sha256")==Organic.preview_receipt_sha() and ticket.get("aspen_trial") is True and not ticket.get("native_alder_trial")):
        raise RuntimeError("V7 is a native diagnostic only; no package authority except exact owner preview")
    if not job.get("lantern_private"):
        return []
    # UAT BuildCookRun parses one + separated cookdir argument (verified
    # against installed UE5.9 AutomationTool BuildCookRun.Automation.cs).
    return ["-cookdir=" + "+".join((src / "Content" / name).as_posix() for name in ROOTS)]


def ensure(root: Path, dest: Path, ticket: dict) -> None:
    root=root.resolve(); dest=beneath(root,dest)
    rel=PurePosixPath(ticket["stage_relative"])
    if rel.is_absolute() or ".." in rel.parts:raise ValueError("Invalid private stage")
    stage=beneath(root,root.joinpath(*rel.parts)); receipt=beneath(stage,stage/"Saved/LanternPrivate/receipt.json")
    if sha(receipt)!=ticket["receipt_sha256"]:raise RuntimeError("Private Lantern receipt changed")
    rows=manifest(receipt)
    version=ground_ecology_version(json.loads(receipt.read_text(encoding='utf8'))['runtime_ground_derivation'])
    if bool(ticket.get("ray_fallback_trial"))!=RayFallbackAdmission.validate(json.loads(receipt.read_text(encoding="utf8")),rows,sha(receipt)):raise RuntimeError("Ray fallback diagnostic ticket mismatch")
    if bool(ticket.get("instanced_material_trial"))!=InstancedMaterialAdmission.validate(json.loads(receipt.read_text(encoding="utf8")),rows,sha(receipt)):raise RuntimeError("Instanced material diagnostic ticket mismatch")
    if bool(ticket.get('ground_organic_derived'))!=(version in (4,5,6,7,8)) or bool(ticket.get('ground_organic_finish'))!=(version in (5,6,7,8)) or bool(ticket.get('ground_organic_glade'))!=(version in (6,7,8)) or bool(ticket.get('ground_organic_upland'))!=(version in (7,8)) or bool(ticket.get('ground_sm5_sampler'))!=(version==8):raise RuntimeError('Private organic ground ticket mismatch')
    verify_aspen_ticket(ticket,rows)
    if bool(ticket.get("alder_wind_bounded"))!=bounded_alder_wind(json.loads(receipt.read_text(encoding="utf8")).get("runtime_alder_wind")):raise RuntimeError("Bounded Alder receipt ticket mismatch")
    rows=RayProxyAdmission.augment(stage,rows,sha(receipt),ticket.get("exact_proxy_trial"))
    if len(rows)!=ticket["files"] or sum(r["bytes"] for r in rows)!=ticket["bytes"]:raise RuntimeError("Private Lantern receipt totals differ")
    if not all(_matches(beneath(dest,dest.joinpath(*entry_name(r["package"]).parts)),r) for r in rows):install(root,dest,ticket)

def configure_renderer(job: dict, src: Path) -> None:
    """Private source-scan spruce requires the reference project's voxel path.

    Apply to the temporary snapshot only; the public source setting is untouched.
    """
    if not job.get("lantern_private"):
        return
    # Keep the authoring plugin enabled in the private derivation workspace,
    # but exclude its editor-only sample content from the packaged snapshot.
    # DynamicWind is a separate runtime plugin and must remain enabled.
    project = beneath(src, src / "UnwrittenLands.uproject")
    descriptor = json.loads(project.read_text(encoding="utf-8-sig"))
    plugins = descriptor["Plugins"]
    authoring = [x for x in plugins if x.get("Name") == "ProceduralVegetationEditor"]
    wind = [x for x in plugins if x.get("Name") == "DynamicWind"]
    if len(authoring) != 1 or len(wind) != 1 or wind[0].get("Enabled") is not True:
        raise ValueError("Private Lantern authoring/wind plugin configuration changed")
    if authoring[0].get("Enabled") is not False:
        authoring[0]["Enabled"] = False
        project.write_text(json.dumps(descriptor,indent=2)+"\n",encoding="utf-8")
    p = beneath(src, src / "Config/DefaultEngine.ini")
    text = p.read_text(encoding="utf-8-sig")
    start = "[/Script/Engine.RendererSettings]"
    if text.count(start) != 1:
        raise ValueError("Renderer settings section absent or duplicated")
    before, section = text.split(start, 1)
    end = re.search(r"(?m)^\[", section)
    body, after = (section[:end.start()], section[end.start():]) if end else (section, "")
    body = re.sub(r"(?m)^r\.Nanite\.Allow(?:Voxels|Assemblies)\s*=.*\n?", "", body)
    body = "\nr.Nanite.AllowVoxels=1\nr.Nanite.AllowAssemblies=1\n" + body.lstrip("\n")
    p.write_text(before + start + body + after, encoding="utf-8")