from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=root/'Source/UnwrittenLands/WildwoodStudio'
world=(src/'StudioWorld.cpp').read_text()
native=(src/'StudioSharedSwardNative.cpp').read_text()
pure=(src/'BermudaSharedSeatAtlas.h').read_text()
binding=world.split('if(Run.SharedSward.Active()&&Surface){',1)[1].split('if(Run.BermudaTrial.Active&&Surface)',1)[0]
assert 'PopulationSite(Run,X,Y)' in binding and 'ArtSite(Run,X,Y)' not in binding
assert 'return Run.Biome.Sample(Run.Field,X,Y,Physical)' in world
assert 'MapInactive' in pure and '!Site.Biome.Active' in pure and '!(Site.Biome.Grass>0.)' in pure and '!(L>=MinLight)' in pure
assert 'MinLight=.72' in pure and 'MinAcceptedFraction=.40' in pure
assert 'G::Discover(Key.X,Key.Y,Seed,S.Data,Sample,Light,Patch,BladeClear,&D)' in native
assert all(field in native for field in ('first_tick=1','map_inactive=%u','grass_absent=%u','light_rejected=%u','physical_rejected=%u','clearance_rejected=%u','no_stock=%u','incomplete_halo=%u','tile_budget=%u','global_budget=%u'))
print('PASS authoritative mapped physical sample binding and exact real rejection telemetry; no native claim')
