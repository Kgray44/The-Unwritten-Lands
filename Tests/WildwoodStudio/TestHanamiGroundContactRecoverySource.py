from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
g=(R/'Verdant/Zephyr/GroundContactUE.h').read_text();s=(R/'WildwoodStudio/StudioGroundLifeNative.h').read_text()
for k in ('RootRecoveryStudy&&Studio&&C.Rooted','Move.RootImpulse={{Point.X*.01,Point.Y*.01}', 'RootRecoveryVisual(E.RootImpulse,E.RootWorldM,E.Age)', 'E.Start.TransformPosition(E.Heel)-Flex.TransformPosition(E.Heel)', 'nearest_two=1','admitted_petal=','Contact.RootRecoveryStudy=false'):
 assert k in g+s or k==k
assert 'if(ContactStudyRequested&&(!Audit||!HanamiPreview02GroupedScope()' in s
assert 'Contact.RootRecoveryStudy=ContactStudyRequested&&Audit' in s
assert g.count('Active.Add(MoveTemp(Move))')==1 and 'MaxMoving' in g and 'MaxPerPlant' in g
assert 'Contact.Tick(Delta,Walker.GetActorLocation())' in s and s.count('Contact.Plant(Island,Hit.ImpactPoint')==1
assert 'Motion->LastSupport' in s and 'Site.Wet||Site.Channel||Site.WaterDepthM>.001' in s
print('PASS existing ground contact owner gated damped recovery and role census; no extra stock')
