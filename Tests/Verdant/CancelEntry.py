"""Run the real valley picker, cancel its pending ticket, then leave time for late callbacks."""
import re
import sys
from pathlib import Path

from Cove import book_route

choice=sys.argv[1]
assert choice in ("Corrie","Wildwood")
commands=book_route("menu",choice).split(",390:",1)[0]+",291:Genesis.BookRoute Escape,305:Genesis.BookRoute Frame,525:Genesis.BookRoute Frame"
if len(sys.argv)==2:
    print(commands)
else:
    text=Path(sys.argv[2]).read_text(errors="replace")
    assert "LogExit: Exiting." in text and not re.search(r"Fatal error|Ensure condition|: Error:",text)
    keys=re.findall(r"GENESIS_BOOK key=(\w+) handled=1",text)
    assert keys==re.findall(r"Genesis.BookRoute (Down|Enter|Escape)",commands)
    assert text.count("WILDWOOD_ENTRY requested=1")==1
    assert text.index('Genesis.BookRoute Enter" [Frame 290]')<text.index("WILDWOOD_ENTRY requested=1")<text.index("GENESIS_BOOK key=Escape handled=1")
    assert 'Genesis.BookRoute Frame" [Frame 525]' in text
    for event in ("WILDWOOD_TRAVEL","WILDWOOD_ENTRY ready=","WILDWOOD_DRAFT consumed=","VALLEY_GENESIS recipe=8","VALLEY_RETURN action="):
        assert event not in text,event
    print("PASS",choice,"cancelled before transfer, no later valley or save")
