"""Linden surface controls. Keep the Briar mesh, iris and Willow skin."""

# Work in head-local cm. Keep pinned roots, parting, the short protective
# underlayer near the jaw and free ends outside the correction. Damp locks
# move a little closer to the skull without suppressing the existing springs.
LINDEN_ARC = """
float flare = freeTip*smoothstep(.005,.135,Weight)*(1.-smoothstep(.50,.86,Weight))
            * smoothstep(7.4,9.8,abs(LocalCm.y))*smoothstep(.5,4.,LocalCm.z)
            * (1.-smoothstep(11.5,15.8,LocalCm.z))*smoothstep(-5.,3.,LocalCm.x);
comb -= right * (sign(LocalCm.y)*flare*clamp(Inset,0.,.64)*(.84+.16*cling));
"""

# Use the existing filtered comb signal, preserving smaller changes in gloss
# when wet without broad streaks turning into a hard white patch.
LINDEN_GLOSS = """
strandGloss = lerp(strandGloss,lerp(.728,.655,rain)+.033*channel,saturate(Diffusion));
"""

LINDEN_REFLECTION = """
hair = lerp(hair,lerp(.041,.067+.024*saturate(Damp),saturate(SignOfFace)),saturate(Diffusion));
"""

LINDEN_NORMAL = """
tilt *= 1.-.50*saturate(Diffusion);
"""
