"""Expected portrait override for the shared Briar head in editor checks."""


def selected_override(args):
    flags = {s.lower().strip('"') for s in args}
    selected = [name for name in ("Hazel","Willow","Linden") if "-explorer"+name.lower() in flags]
    if "-explorerrowan" in flags and selected!=["Linden"]:
        raise ValueError("The tucked cut needs the Linden finish")
    if "-exploreriris" in flags and selected!=["Linden"]:
        raise ValueError("Adaptive eyes require the Linden finish")
    if not selected:
        return None
    if len(selected)!=1 or "-explorerbriar" not in flags or "-explorerclassicportrait" in flags:
        raise ValueError("Choose a single material for the Briar mesh")
    if "-exploreriris" in flags:
        return "M_IrisFace"
    return "M_"+selected[0]+"Face"


def fitted_head(args):
    return "SM_RowanFace" if "-explorerrowan" in {s.lower().strip('"') for s in args} else "SM_BriarFace"


def desired_finish(u,args):
    try:
        return selected_override(args)
    except ValueError:
        if "-unattended" in args:
            u.SystemLibrary.quit_editor()
        raise
