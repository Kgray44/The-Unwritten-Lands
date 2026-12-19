"""Ordinary Wildwood menu entry, then editor-only T01 observation and real key edges."""
from pathlib import Path
import sys
import re

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Verdant"))
from Cove import book_route


def route():
    actions = [book_route("menu","Wildwood").split("1120:Shot,")[0].rstrip(",")]
    def tap(frame, key, duration=2):
        actions.extend([f"{frame}:Input.+key {key}",f"{frame+duration}:Input.-key {key}"])
    actions += ["1120:Genesis.BookRoute HookStart","1150:Shot"]
    tap(1160,"Six")
    for t in (1180,1430):
        actions += [f"{t}:Genesis.BookRoute HookMiss",f"{t+8}:Genesis.BookRoute HookMiss",f"{t+12}:Input.+key RightMouseButton",f"{t+20}:Shot ShowUI"]
        tap(t+24,"LeftMouseButton")
        actions += [f"{t+30}:Shot",f"{t+84}:Genesis.BookRoute HookAim",f"{t+99}:Genesis.BookRoute HookAim",
                    f"{t+112}:Genesis.BookRoute HookAim",f"{t+118}:Genesis.BookRoute HookAim",
                    f"{t+121}:Shot ShowUI",f"{t+124}:Genesis.BookRoute HookAim"]
        tap(t+126,"LeftMouseButton")
        actions += [f"{t+128}:Shot",f"{t+142}:Shot ShowUI",f"{t+152}:Genesis.BookRoute HookLook",f"{t+166}:Shot"]
        tap(t+174,"Seven")
        actions += [f"{t+177}:Shot"]
        tap(t+192,"Seven")
        actions += [f"{t+200}:Input.-key RightMouseButton",f"{t+204}:Shot"]
        if t==1180:
            tap(t+208,"V")
    tap(1650,"Six")
    actions += ["1670:Shot"]
    return ",".join(actions)


def timing(active):
    """Same menu, collision-checked setup, V switch and view commands. No captures."""
    commands = []
    for item in route().split(","):
        frame, command = item.split(":", 1)
        if command.startswith("Shot") or command == "Genesis.BookRoute Frame":
            continue
        if not active and int(frame)>1150 and command.startswith("Input.") and not command.endswith(" V"):
            continue
        commands.append(item)
    return ",".join(commands)


def verify(data):
    assert "LogExit: Exiting" in data and "TETHER_START feet=" in data
    assert not re.search(r"REGION_REJECT|: Error:|Fatal error|Ensure condition failed",data)
    assert data.count("TETHER_DRAW ")==1 and data.count("TETHER_STOW ")==1
    rows=re.findall(r"TETHER_CUE generation=(\d+) seq=(\d+) cue=(\d+) stage=(\d+) paid=([.\d]+) slack=([.\d]+).*?first=(\d)",data)
    assert len({r[0] for r in rows})==1
    assert [int(r[1]) for r in rows]==list(range(1,len(rows)+1))
    for first in ("0","1"):
        events=[(int(r[2]),int(r[3])) for r in rows if r[-1]==first]
        assert events==[(1,2),(4,4),(8,1),(1,2),(5,3),(6,4),(8,1)],events
        catch=next(r for r in rows if r[-1]==first and r[2]=="5")
        assert 0<float(catch[5])<float(catch[4])<=24
    print("PASS two shot cycles in each perspective. Check visual alignment and sound separately.")


if __name__=="__main__":
    if len(sys.argv)==1:
        print(route())
    elif sys.argv[1] in ("--rest", "--draw"):
        print(timing(sys.argv[1]=="--draw"))
    else:
        verify(Path(sys.argv[1]).read_text(errors="replace"))
