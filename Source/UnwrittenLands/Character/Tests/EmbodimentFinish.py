"""Expected portrait override for the shared Briar head in editor checks."""


def selected_override(args):
    flags = {s.lower().strip('"') for s in args}
    selected = [name for name in ("Hazel","Willow","Linden") if "-explorer"+name.lower() in flags]
    if not selected:
        return None
    if len(selected)!=1 or "-explorerbriar" not in flags or "-explorerclassicportrait" in flags:
        raise ValueError("Choose a single material for the Briar mesh")
    return "M_"+selected[0]+"Face"


def desired_finish(u,args):
    try:
        return selected_override(args)
    except ValueError:
        if "-unattended" in args:
            u.SystemLibrary.quit_editor()
        raise
