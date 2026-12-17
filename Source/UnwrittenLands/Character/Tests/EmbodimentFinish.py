"""Expected portrait override for the shared Briar head in editor checks."""


ADAPTIVE = ("M_IrisFace","M_SableFace","M_SmileFace","M_ChestnutFace","M_LarkFace")


def fitting_color(material,name):
    """Recover the dry swatch from the actual rain-darkened parameter."""
    color = material.get_vector_parameter_value(name)
    if name=="HairColor":
        wet = material.get_scalar_parameter_value("HairWetness")
        assert 0.<=wet<=1.
        gain = 1.-.56*wet*(2.-wet)
        for component in "rgb":
            setattr(color,component,getattr(color,component)/gain)
    return color


def selected_override(args):
    flags = {s.lower().strip('"') for s in args}
    selected = [name for name in ("Hazel","Willow","Linden") if "-explorer"+name.lower() in flags]
    cuts = flags & {"-explorerrowan","-explorerash","-explorerelm","-explorerwren"}
    if cuts and (len(cuts)>1 or selected!=["Linden"]):
        raise ValueError("Choose one fitted cut with the Linden finish")
    if "-explorerfinch" in flags and "-explorerlark" not in flags:
        raise ValueError("Finch requires the radial Lark material")
    if "-explorerlark" in flags and "-explorerfullhair" not in flags:
        raise ValueError("Use moving layers for Lark")
    if "-explorerfullhair" in flags and not {"-explorerwren","-explorerchestnut"}<=flags:
        raise ValueError("Use the Wren head and Chestnut material for full hair")
    if "-explorerchestnut" in flags and "-explorersmile" not in flags:
        raise ValueError("Chestnut requires Smile")
    if "-explorersmile" in flags and "-explorersable" not in flags:
        raise ValueError("Smile requires Sable")
    if "-explorersable" in flags and "-exploreriris" not in flags:
        raise ValueError("Sable requires Iris")
    if "-exploreriris" in flags and selected!=["Linden"]:
        raise ValueError("Adaptive eyes require the Linden finish")
    if not selected:
        return None
    if len(selected)!=1 or "-explorerbriar" not in flags or "-explorerclassicportrait" in flags:
        raise ValueError("Choose a single material for the Briar mesh")
    if "-exploreriris" in flags:
        if "-explorersmile" in flags:
            if "-explorerlark" in flags:
                return "M_LarkFace"
            return "M_ChestnutFace" if "-explorerchestnut" in flags else "M_SmileFace"
        return "M_SableFace" if "-explorersable" in flags else "M_IrisFace"
    return "M_"+selected[0]+"Face"


def fitted_head(args):
    flags = {s.lower().strip('"') for s in args}
    if "-explorerfinch" in flags:
        return "SM_FinchFace"
    if "-explorerlark" in flags:
        return "SM_LarkFace"
    if "-explorerwren" in flags:
        return "SM_WrenFace"
    if "-explorerelm" in flags:
        return "SM_ElmFace"
    if "-explorerash" in flags:
        return "SM_AshFace"
    return "SM_RowanFace" if "-explorerrowan" in flags else "SM_BriarFace"


def desired_finish(u,args):
    try:
        return selected_override(args)
    except ValueError:
        if "-unattended" in args:
            u.SystemLibrary.quit_editor()
        raise
