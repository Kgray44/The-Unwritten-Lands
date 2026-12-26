from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
a=(S/"StudioRiverShoreContactQuery.h").read_text();b=(S/"StudioRiverDryNative.cpp").read_text();c=(S/"StudioRiverSmallRockNativeWitness.cpp").read_text()
for x in ("Surface.LineTraceComponent(Geometry","Geometry.GetComponent()==&Surface","LineTraceSingleByChannel(Blocking","Blocking.GetComponent()==&Surface","Proof.WorldBlocking=Blocking.bBlockingHit","Proof.DeltaCm>1.5","Surface.GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block","!Proof.ComponentReported","!Proof.WorldBlocking"):
 assert x in a,x
assert "!Proof.ComponentBlocking" not in a
assert b.count("ExactShoreTerrainContact(Surface,")==2 and "STUDIO_SHORE_CONTACT_PAIR_HOLD" in b and "STUDIO_SHORE_CONTACT_PAIR_FIRST" in b
assert "ExactShoreTerrainContact(Surface,Expected" in c
assert "MaxDelta>1.5" in b and "ShoreOrnamentalCrestFits" in b
print("SHORE_NATIVE_CONTACT_PAIR_SOURCE_PASS")
