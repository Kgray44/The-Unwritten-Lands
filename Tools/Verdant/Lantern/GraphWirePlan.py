"""Pure exact wire restoration planner for private native material migration."""
def plan_rewires(expected,actual):
    if len(expected)!=len(actual):raise ValueError('Expression count changed')
    repairs=[]
    for i,(want,have) in enumerate(zip(expected,actual)):
        if want==have:continue
        want_by={pin:(src,out) for pin,src,out in want};have_by={pin:(src,out) for pin,src,out in have}
        if len(want_by)!=len(want) or len(have_by)!=len(have) or set(want_by)!=set(have_by):
            raise ValueError(f'Unmatched or ambiguous input pins at expression {i}: {want!r} != {have!r}')
        for pin,(src,out) in want_by.items():
            if src is not None and not 0<=src<len(expected):raise ValueError('Source node outside graph')
            if have_by[pin]!=(src,out):repairs.append((i,pin,src,out))
    return repairs

def normalized(rows):return [sorted(row,key=lambda x:x[0]) for row in rows]
