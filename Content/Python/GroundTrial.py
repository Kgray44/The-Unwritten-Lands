"""Temporary comparison variants in unattended PIE, without saving the map."""
import unreal as u


def apply_ground(island, options):
    assert "-unattended" in options
    path = "/Game/UnwrittenLands/Environment/"
    if "-MarramTrial" in options:
        mesh = u.load_asset(path+"SM_Marram")
        assert mesh
        island.set_editor_property("grass", mesh)
        island.set_editor_property("grass_cover", 2.35)
        island.set_editor_property("follow_grass_slope", True)
    if "-GroundTrial" in options:
        soil = u.load_asset(path+("MI_DuneFloor" if "-DuneFloor" in options else "M_GroundDetail"))
        assert soil
        island.set_editor_property("terrain_material", soil)
