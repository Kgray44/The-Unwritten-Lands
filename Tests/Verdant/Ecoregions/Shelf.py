"""Wildwood Shelf preflight in island metres. Stock box 923 remains unresolved."""
MOVES = "ENNNEEEEENENESEEEEEEEEEEESSSEEEEEENEENNWNNNWWWWNNEENNENEENNNEENEEENEESEEEENNNENN"
STOPS = [0, 12, 28, 47, 80]
ADDED = {
    (52, -20): 9.74,
    (52, -16): 8.58,
    (52, -12): 7.47,
    (40, 16): 11.88,
    (44, 20): 13.51,
    (48, 20): 13.38,
    (72, 40): 33.57,
    (76, 40): 35.32,
    (80, 40): 37,
}


def shelf_study(rows):
    """Pass original primary rows in forward order. Reverse only after decoding."""
    if (len(rows) != 77 or any(r["Digest"] != "845b1ddb" or r["Survey"] != "0" or
            r["Snapshot"] != "7a44f0a524e30890" or int(r["Index"]) != i for i, r in enumerate(rows))):
        raise ValueError("wrong primary control")
    old = {(int(r["X"]), int(r["Y"])): r for r in rows}
    x, y = -56, -28
    seen = set()
    result = []
    yaw = {"E": 0, "N": 90, "W": 180, "S": -90}
    for i, move in enumerate(MOVES+"-"):
        if (x, y) in seen:
            raise ValueError("repeated vertex")
        seen.add((x, y))
        row = old.get((x, y))
        if row is None:
            row = dict(X=str(x), Y=str(y), GroundM=str(ADDED[x, y]), Station="",
                       Digest="845b1ddb", Survey="0", Snapshot="7a44f0a524e30890")
        result.append(dict(row, Index=str(i), Side="3",
                           ForwardYawDeg=str(yaw[move]) if move != "-" else "",
                           ReverseYawDeg=str((yaw[MOVES[i-1]] + 270) % 360 - 90) if i else ""))
        x += 4*((move == "E")-(move == "W"))
        y += 4*((move == "N")-(move == "S"))
    if [i for i, r in enumerate(result) if r["Station"]] != STOPS:
        raise ValueError("station mismatch")
    for i, j in zip(STOPS, (0, 12, 28, 45, 76)):
        for field in ("X", "Y", "Station", "GroundM", "ForwardYawDeg", "ReverseYawDeg"):
            if result[i][field] != rows[j][field]:
                raise ValueError("station pose changed")
    return result
