"""Portable defensive counterpart to the native source hierarchy preflight."""
import math,struct

def decode_parent(alpha,pivot):
    if not math.isfinite(alpha):raise ValueError("nonfinite parent")
    bits=struct.unpack("<I",struct.pack("<f",alpha))[0]
    exponent=((bits>>23)&0xff)-127+15
    if not 0<=exponent<=30:raise ValueError("invalid half exponent")
    half=((bits>>16)&0x8000)|(exponent<<10)|((bits>>13)&0x3ff)
    if half<1024:raise ValueError("invalid encoded parent")
    parent=half-1024
    return 0 if parent==pivot else parent

def validate(parents,vertex_influences):
    if parents.get(0)!=-1:raise ValueError("invalid root")
    children=set(parents.values())
    counts={"trunk":0,"branch":0,"leaf":0}
    for pivot,parent in parents.items():
        if pivot==0:continue
        if parent not in parents:raise ValueError("missing parent")
        if parent and parents[parent]>=parent:raise ValueError("native parent numeric order unsafe")
        chain=set();current=pivot
        while current!=-1:
            if current in chain or current not in parents:raise ValueError("cyclic/missing chain")
            chain.add(current);current=parents[current]
        counts["trunk" if parent==0 else "branch" if pivot in children else "leaf"]+=1
    if not all(counts.values()):raise ValueError("missing complete tree hierarchy")
    for influences in vertex_influences:
        ids=set(influences)
        if not ids or not ids<=parents.keys() or len(ids)>3:raise ValueError("native 3-slot influence limit")
    return counts
