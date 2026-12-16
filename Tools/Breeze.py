"""Build independent wind-responsive masters in a rendered UE 5.9 editor.

Run create_breeze() after the original grove and inlet have been authored.
No game-side Python, per-instance updates, mesh edits or map writes.
"""
import unreal as ue

from CoastMaterials import MEL, ROOT


def _travelling_wave(code, lag):
    # Both original Custom nodes already compute speed and dir. Use the
    # unshifted server clock here: foliage's local t includes travel already.
    # The old custom pin is now fed by GustGain, not a global envelope.
    token = "saturate(GustStrength)"
    if code.count(token) != 1 or "float2 dir =" not in code:
        raise RuntimeError("Unexpected wind graph. Review the edited material first.")
    wave = (
        "saturate(GustStrength) * smoothstep(0.2, 1.0, sin(0.42 * "
        f"(ClockSeconds + TimeOffset - dot(PositionCm.xy * 0.01, dir) / 12.0 - {lag:.2f})))"
    )
    # The base shader multiplies this response by wind speed. At calm it
    # contributes zero bend and zero wind chop, preserving offshore swell.
    return code.replace(token, f"({wave})")


def _wind_nodes(material, prop):
    motion = MEL.get_material_property_input_node(material, prop)
    if not isinstance(motion, ue.MaterialExpressionCustom):
        raise RuntimeError(f"Missing wind node in {material.get_path_name()}")
    gain = [node for node in MEL.get_inputs_for_material_expression(material, motion)
            if isinstance(node, ue.MaterialExpressionScalarParameter)
            and str(node.get_editor_property("parameter_name")) == "GustStrength"]
    if len(gain) != 1:
        raise RuntimeError(f"Expected one gust input on {material.get_path_name()}")
    return motion, gain[0]


def _derive(kind, prop, lag):
    name = "M_Breeze" + kind
    path = ROOT + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        existing = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(existing, ue.Material):
            raise RuntimeError(f"Occupied material path {path}")
        ue.log(f"Preserved {path}")
        return existing

    original = ue.EditorAssetLibrary.load_asset(ROOT + "/M_" + kind)
    if not isinstance(original, ue.Material):
        raise RuntimeError(f"Missing original M_{kind}")
    old_motion, old_gain = _wind_nodes(original, prop)
    code = _travelling_wave(old_motion.get_editor_property("code"), lag)
    material = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset(name, ROOT, original)
    if not material or material == original:
        raise RuntimeError(f"Could not duplicate M_{kind}")
    motion, gain = _wind_nodes(material, prop)
    if motion == old_motion or gain == old_gain:
        raise RuntimeError("Unexpected shared graph, originals preserved")
    gain.set_editor_property("parameter_name", "GustGain")
    gain.set_editor_property("default_value", 1.0)
    motion.set_editor_property("code", code)
    errors = MEL.recompile_material(material)
    if errors or not ue.EditorAssetLibrary.save_loaded_asset(material, False):
        raise RuntimeError(f"Failed to compile or save {path}: {errors}")
    ue.log(f"Created {path} with {lag:.2f} s response lag")
    return material


def create_breeze():
    """Return grass, spruce and inlet. Drive WindVelocity (m/s) and TimeOffset (s).

    GustGain is the local gust amplitude in [0,1]. Leave it at 1 for the
    shared wave, or use 0 to inspect the underlying steady wind and swell.
    """
    foliage = ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    return (_derive("Grass", foliage, 0.10),
            _derive("Spruce", foliage, 0.65),
            _derive("Inlet", ue.MaterialProperty.MP_BASE_COLOR, 0.35))
