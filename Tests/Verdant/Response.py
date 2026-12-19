"""Windward planted foot, beach and trout contact. Controlled locations in disposable PIE."""
import math
import unreal as u

v = u.Vector
gs = u.GameplayStatics


def wait(n):
    for _ in range(n):
        yield


def review(world, pawn, land, command, flags):
    control = "-HerbControl" in flags
    pc = pawn.get_controller()
    camera = pawn.get_component_by_class(u.CameraComponent)
    manager = gs.get_player_camera_manager(world, 0)
    camera.set_editor_property("use_pawn_control_rotation", False)
    camera.set_absolute(True, True, False)
    origin = land.get_actor_location()
    batches = {}
    for c in land.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
        mesh = c.get_editor_property("static_mesh")
        if mesh and "/UnwrittenLands/Landscape/" in mesh.get_path_name():
            batches[mesh.get_name()[3:]] = c

    def roots(names):
        for name in names:
            if name in batches:
                c = batches[name]
                assert c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
                for i in range(c.get_instance_count()):
                    yield c.get_instance_transform(i, True).translation

    def floor(p, h):
        env = land.sample_environment(p)
        assert env.valid
        return v(p.x, p.y, env.floor_z+h)

    def place(p):
        pawn.set_actor_location(floor(p, 103.), False, True)

    def view(p, offset, height, fov):
        nonlocal eye
        eye = floor(p+offset, offset.z)
        focus = floor(p,height)
        camera.set_world_location_and_rotation(eye, u.MathLibrary.find_look_at_rotation(eye,focus), False,True)
        command(f"FOV {fov}")
        camera.set_field_of_view(float(fov))

    def shot(name, i):
        assert (manager.get_camera_location()-eye).length()<3., (name,eye,manager.get_camera_location())
        command(f"Shot filename=R106-{name}-{i:03d}.png -nosuffix")

    eye = None
    target = origin+v(6214.5,177.3,0.)
    plant = min(roots(["Fireweed"]),key=lambda p:(p-target).length())
    mat = batches["Fireweed"].get_material(0)
    u.log(f"HERB target={plant} parent={mat.get_editor_property('parent').get_name()}")
    if not control:
        for group, names in enumerate(("Yarrow Fireweed Bilberry Sapling Reed","Oat Fescue Sedge Lyme","Fern Sorrel"),1):
            for key in names.split():
                m = batches[key].get_material(0)
                assert m.get_editor_property("parent").get_name()=="M_HerbWind",key
                assert m.get_scalar_parameter_value("StemClass")==group
    land.set_editor_property("wind_adjustment_seconds", .25)
    place(plant-v(220.,10.,0.))
    pc.set_control_rotation(u.Rotator(roll=0.,pitch=0.,yaw=0.))
    view(plant,v(0.,-228.,60.),48.,52)
    yield from wait(36)
    command("CsvProfile Start")
    for wind in (6.32,0.):
        assert land.set_face_wind(wind)
        yield from wait(28)
        vec = mat.get_vector_parameter_value("Wind")
        assert abs(math.hypot(vec.r,vec.g)-wind)<.08,vec
        for i in range(72 if wind else 12):
            shot("Wind" if wind else "Still",i)
            yield
    nearest = 1.e6
    prints = 0
    command("Input.+key W")
    for i in range(110):
        pos = pawn.get_actor_location()
        if i==34:
            command("Input.-key W")
        if not control:
            for field in ("Leg","Print"):
                for j in range(int(mat.get_scalar_parameter_value("Grass"+field+"Count"))):
                    p = mat.get_vector_parameter_value("Grass"+field+str(j))
                    d = math.hypot(p.r-plant.x,p.g-plant.y)
                    if field=="Leg" and p.b>.2:
                        nearest = min(nearest,d)
                    if field=="Print" and d<50 and p.b>.005:
                        prints+=1
        if i%6==0:
            u.log(f"HERB step={i} dx={pos.x-plant.x:.2f} dy={pos.y-plant.y:.2f} nearest={nearest:.2f} prints={prints}")
        shot("Boot",i)
        yield
    if not control:
        assert nearest<35. and prints>0 and mat.get_scalar_parameter_value("GrassPrintCount")==0.,(nearest,prints)
    assert pos.x>plant.x+110.
    u.log(f"HERB PASS control={control} nearest={nearest:.3f} print_samples={prints}")
    assert land.set_face_wind(6.32)
    for family, names in (("Timber","Wrack Crook Splitwood Brushwood"),("Stone","Shale SlateFans Washstones QuartzChips")):
        if not control:
            assert set(names.split())<=set(batches)
        # Keep the first two pans identical to the original response run.
        sites = [p for p in roots(names.split()) if p.x>origin.x and p.z<origin.z+180. and p.z>origin.z+12.]
        site = min(sites,key=lambda p:abs(p.y-origin.y))
        u.log(f"BEACH {family} site={site}")
        place(site+v(-350.,0.,0.))
        view(site,v(-185.,-160.,120.),10.,61)
        yield from wait(44)
        for i in range(60):
            view(site,v(-185.+i*3.,-160.,120.),10.,61)
            yield
            shot(family,i)
    wild=gs.get_actor_of_class(world,u.LivingWilds)
    pool=min(wild.review_sites(4), key=lambda p:(p-origin).length())
    place(pool+v(0.,-800.,0.))
    view(pool,v(70.,-345.,615.),17.,86)
    yield from wait(50)
    tag=f"Pool_{math.floor(pool.x+.5)}_{math.floor(pool.y+.5)}"
    school,=[m for m in wild.get_components_by_class(u.ProceduralMeshComponent)
             if m.is_visible() and tag in map(str,m.get_editor_property("component_tags"))]

    def fish():
        verts=list(u.ProceduralMeshLibrary.get_section_from_procedural_mesh(school,0)[0])
        assert len(verts)>0 and len(verts)%3==0 and school.is_visible()
        body=verts[:len(verts)//3]
        return school.get_world_location()+v(*[.5*(max(getattr(q,k) for q in body)+min(getattr(q,k) for q in body)) for k in "xyz"])

    for event in range(3):
        member=fish()
        place(member if event<2 else pool+v(0.,-1350.,0.))
        for i in range(144 if event<2 else 240):
            if i%3==0:
                shot("Fish",event*144+i)
                q=fish()
                pos=pawn.get_actor_location()
                gap=math.hypot(pos.x-q.x,pos.y-q.y)
                if event<2:
                    # Require real overlap and visible separation from a stationary walker.
                    if i==0:
                        contact=pos
                        assert gap<5.,(event,gap)
                    if i>=24:
                        drift=math.hypot(pos.x-contact.x,pos.y-contact.y)
                        assert drift<10. and gap>100.,(event,i,drift,gap)
                u.log(f"RESPONSE take={event} frame={i} gap_cm={gap:.2f} fish={q} pawn={pos}")
            yield
    command("CsvProfile Stop")
    yield from wait(28)
    # Separate close views after timing, so the same trout sees the same approach clock.
    if not control:
        for name in ("Crook","Splitwood","Brushwood","SlateFans","Washstones","QuartzChips"):
            site = min(roots([name]),key=lambda p:(p-origin).length())
            u.log(f"BEACH_DETAIL {name} site={site}")
            place(site+v(-350.,0.,0.))
            view(site,v(-124.,-105.,100.),8.,59)
            yield from wait(18)
            shot(name,0)
            yield from wait(2)
    u.log("RESPONSE done")
