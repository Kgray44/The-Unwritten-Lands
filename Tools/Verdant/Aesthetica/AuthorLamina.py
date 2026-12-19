"""Private editor on Core signal only. One field, no material edits."""
from hashlib import sha256
import json
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
from Author import PROJECT, STAGE, require, texture

require(PROJECT.parent==STAGE and (PROJECT/"VASurfaces.uproject").is_file(),"Private project only")
require({"-unattended","-RenderOffscreen","-AuthorVerdantLamina"}<=
        set(ue.SystemLibrary.get_command_line().split()),"Isolated lease only")
info = json.loads(Path(__file__).with_name("Lamina.json").read_text())
path = PROJECT/"Tests/Verdant/Aesthetica/Generated/Lamina/T_Lamina_Field.tga"
require((info["name"],info["size_px"],info["width_m"])==(path.name,1024,48.),"Metric section")
require(sha256(path.read_bytes()).hexdigest()==info["sha256"],"Unverified Lamina source")
field = texture("Lamina","Field","Lamina")
require(not field.get_editor_property("compression_no_alpha"),"Missing ambient visibility")
ue.log("VA_LAMINA_AUTHORED")
