"""Audit the two camera holds in one completed Core FieldPair run, without images."""
from pathlib import Path
import argparse
import re


def audit(text):
    command, = re.findall(r"LogInit: Command Line: ([^\r\n]+)",text)
    required = {"-fieldcamera","-freegaze","-companiontest","-fieldedges","-multihome=127.0.0.1"}
    if not required <= set(command.lower().split()):
        raise ValueError("Expected joint loopback FieldPair")
    if (text.count("GENESIS_JOIN matched ")!=1 or text.count("Log file closed,")!=1
            or text.count("FIELD_PAIR PASS")!=1 or
            any(s in text for s in ("FIELD_PAIR FAIL","FIELD_PAIR DEFER","Ensure condition failed","Error:"))):
        raise ValueError("Missing completed joint session")
    _, first, second = text.split("FIELD_PAIR local=")
    host_first = "-fieldhostfirst" in command.lower().split()
    roles = ("host","peer") if host_first else ("peer","host")
    result = []
    for name, leg in zip(roles,(first,second)):
        if not leg.startswith("4 remote=4 fov=39.60 observer=90.00"):
            raise ValueError("Missing independent raised views")
        edges = re.findall(r"\[\s*(\d+)\]LogTemp: Display: FIELD_EDGE LeftMouseButton "
                           r"press=(\d) release=(\d) down=\d prior=\d goal=(\d)",leg)
        (press,p0,r0,g0),(release,p1,r1,g1) = edges
        if (p0,r0,p1,r1)!=("1","0","0","1") or g0!="2":
            raise ValueError("Expected one raised shutter action")
        photo, = re.findall(r"\[\s*(\d+)\]LogTemp: Display: FIELD_PRINT ok=1 size=\d+x\d+ throughVerificationMs=([\d.]+)",leg)
        modes=re.findall(r"FIELD_LATENCY ticket=\d+ mode=(\d+)",leg)
        if modes and modes != ["2" if name=="host" else "3"]:
            raise ValueError("Unexpected camera owner order")
        stow = leg.index("FIELD_EDGE C press=1 ")
        hold = leg[:stow]
        if not (hold.index("FIELD_EDGE LeftMouseButton press=1 ") < hold.index("FIELD_PRINT ok=1 ")
                and hold.count("FIELD_PRINT ")==1 and "FIELD_EDGE LeftMouseButton press=0 " in hold):
            raise ValueError("Missing print during hold")
        after = re.findall(r"FIELD_AFTER_PRINT local=(\d+) remote=(\d+) fov=([\d.]+) observer=([\d.]+)",hold)
        present = after==[("4","4","39.60","90.00")]
        failed = (g1!="2" or "FIELD_RELEASE " in hold or "FIELD_CUT " in hold or
                  (after and not present) or re.search(r"FIELD_LATENCY [^\r\n]*viewing=0",hold))
        status = "FAIL" if failed else "NOT RUN" if not present else "PASS"
        if present and hold.index("FIELD_AFTER_PRINT ") < hold.index("FIELD_PRINT "):
            raise ValueError("Early after-print check")
        result.append((name,status,int(press),int(release),int(photo[0]),int(g1),float(photo[1])))
    return result


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    rows = audit(parser.parse_args().log.read_text(encoding="utf-8", errors="replace"))
    for who, state, down, up, verified, intent, duration in rows:
        print(f"{who} {state} press={down} release={up} verified={verified} releaseIntent={intent} total_ms={duration}")
    raise SystemExit(0 if all(row[1]=="PASS" for row in rows) else 1)
