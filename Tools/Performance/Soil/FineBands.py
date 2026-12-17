"""Read-only custom expression transform. Core chooses any trial asset creation."""
import hashlib


# Normalized full reconstructed graph, including afterwash, rain and output logic.
# Fail closed on any unreviewed changes, including reads after the loop.
REVIEWED = {
    "Loam": "197a9cf41b69871653a1702663be8cd1af447f629166e0e84b5db5ff1ecc9368",
    "StreamDeposits": "2790ddb4483aaf23ef99bdf2ea22bee686f0b7259697dae69c3ada02aad29b2c",
}
START = "[unroll] for (int i=0; i<4; ++i)\n{\n"
WEIGHT = "    float visible = 1.-smoothstep(.24,.84,footprint*frequency);\n"
GATE = "    [branch] if (i>=2 && visible==0.) break;\n"


def faded(source, lineage):
    """Gate the two fine bodies only. Leave derivatives and coarse work unconditional."""
    code = source.replace("\r\n", "\n")
    if hashlib.sha256(code.encode()).hexdigest() != REVIEWED.get(lineage):
        raise ValueError("Review the actual source material before deriving a trial")
    if code.count(START) != 1 or code.count(WEIGHT) != 1:
        raise ValueError("Unexpected band layout")
    return code.replace(WEIGHT, "").replace(START, START + WEIGHT + GATE)
