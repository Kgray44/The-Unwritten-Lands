"""Exact bank root dual native query source; no synthetic physical pass."""
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
t=(R/'ForestArtNative.cpp').read_text(encoding='utf8')
s=t.split('if(P.BankSeat.Valid){',1)[1].split('if(P.ExistingBankWetM>0.)',1)[0]
for token in ('SCENE_QUERY_STAT(HanamiBankTreeActualRoot),true','BankRootParams.AddIgnoredComponent(Trunk)','ExactShoreTerrainContact(*TerrainSurface','Ground.GetComponent()!=TerrainSurface','!Ground.bBlockingHit','HeelError>1.','RadiusCm>=100.*P.BankSeat.RootRadiusM','P.BankSeat.WetProbeM<=P.BankSeat.RootRadiusM','P.BankSeat.WetProbeM>P.BankSeat.EnvelopeRadiusM','Trunk->CanEverAffectNavigation()','Out.SeatedItems.Last().Id!=P.Id','Out.SeatedItems.Last().PhysicalCollider=Trunk','STUDIO_HANAMI_BANK_TREE_CONTACT_PAIR'):
    assert token in s,token
assert 'AddIgnoredActor' not in s and 'TerrainSurface->LineTraceComponent' not in s
h=(R/'StudioRiverShoreContactQuery.h').read_text(encoding='utf8')
for token in ('Surface.LineTraceComponent','LineTraceSingleByChannel(Blocking,Start,Stop,ECC_Visibility','Proof.ComponentIdentity','Proof.WorldIdentity','Proof.WorldBlocking','Proof.DeltaCm>1.5'):
    assert token in h,token
print('Bank exact component/world dual contact existing physical contract source PASS; native pending.')
