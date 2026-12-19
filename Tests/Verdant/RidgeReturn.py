"""Test two rejected journeys without storing either invalid destination."""
from pathlib import Path
import re
import sys
from Cove import book_route
from Package import wildwood_receipt

course=book_route("menu","Wildwood").split(",1200:",1)[0]+(
    ",1200:Genesis.BookRoute CheckReturn,1700:Shot,1740:Input.+key W,"
    "1800:Input.-key W,1880:Input.+key K,1881:Input.-key K,1950:Shot")
if len(sys.argv)==1:
    print(course)
else:
    text=Path(sys.argv[1]).read_text(errors="replace")
    assert "LogExit: Exiting." in text and not re.search(r"Fatal error|Ensure condition|: Error:",text)
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    assert ",".join(f"{i}:{cmd}" for cmd,i in events)==course
    start,first,restored=text.split("VALLEY_GENESIS recipe=8")
    assert first.count("WILDWOOD_FOREST digest=cdc194a5 ")==1
    assert wildwood_receipt(first,litter=True,ridge=True)
    assert "WILDWOOD_DRAFT consumed" not in restored
    assert "WILDWOOD_FOREST digest=cdc194a5 trees=1446 bodies=1366 " in restored
    assert "WILDWOOD_CANOPY parents=1446 snapshot=b9fac58170fe6347 " in restored
    assert "WILDWOOD_LITTER bound=1 " in restored
    uid,=re.findall(r"RIDGE_RETURN conflict=1 refused=1 restored=1 id=(\w{32})",restored)
    events=re.findall(r"VALLEY_RETURN action=(\w+) version=(\d+) id=(\w+) digest=(\w+) x=([-\d.]+) y=([-\d.]+)",text)
    assert [e[0] for e in events]==["saved","visited","saved"],events
    assert all(e[1:4]==("8",uid,"cdc194a5") for e in events)
    assert float(events[-1][4])>5200 and float(events[-1][5])>200
    print("PASS rejected conflicting 204, rolled back failed v7, kept same world and walked", events[-1])
