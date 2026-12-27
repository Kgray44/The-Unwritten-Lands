"""F09 reviewed special native bridge. No worker, subprocess, lock or publication.
The operator supplies an immutable local binding outside contributions. The only
executable route is the already reviewed Hanami grouped driver; its existing
Package worker lock and runtime/asset/native gates remain sole authority.
"""
from pathlib import Path
import hashlib, json, re, sys, struct, zlib

KIND = 'foundry_hanami_grouped_v1'
CASE = 'HanamiArtCarpetBankTechnical'
PROFILE = 'hanami-art-carpet-bank-disposable'
DRIVER = 'studio-hanami-art-carpet-bank-astra-grouped-next.py'
ADMISSION_STATUS = 'EXACT_B904_NATURAL_ART_NATIVE_ADMISSION'
PASS = 'ACTUAL_COHESIVE_ART_RENDER_TECHNICAL_PASS_VISUAL_REVIEW_REQUIRED'
HOLDS = {'HOLD_ACTUAL_COHESIVE_ART_TECHNICAL','HOLD_ACTUAL_COHESIVE_ART_NATIVE'}
SHA = re.compile(r'[0-9a-f]{40}')
DIGEST = re.compile(r'[0-9a-f]{64}')
FEATURES = frozenset('''actual_art_substrate_master actual_canonical_self_mask actual_coherent_open_substrate actual_crown_air_curtain actual_crown_air_lod_raster actual_crown_fall actual_dry_cutbanks actual_fixed_auto_eyes actual_forest_soil actual_fresh_air actual_freshwater_scattering actual_frozen_field_route actual_grass_publish_accounting actual_group_frame_attribution actual_group_physical_walk_camera actual_human_landforms actual_inlet_meadow actual_known_wood_camera actual_leaf_color actual_living_surface_roles actual_local_water_field actual_low_forest_apron actual_low_sward actual_meadow_continuity actual_native_short_alder actual_open_area actual_open_substrate actual_outer_canopy actual_outer_lod_source actual_petal_undercoat actual_primary_ring_budget actual_renderer_startup actual_riparian_bank actual_root_moss_clasts actual_sediment_source_frame actual_sediment_water_independent actual_shared_canopy_air actual_stock_close_camera actual_tall_open_stock actual_water_cache_and_canopy actual_water_climate_admission_memo art_light authentic_dark_floor authentic_wild_grass calibrated_forest_eye carpet complete_fuller_air complete_physical_ground complete_registered_aprons complete_scope complete_settled_grass detached_air explicit_art_scope far_grass fern_low_leaf native_seat_timing natural_landforms_native_and_population physical_microgeometry pn_connected_infill same_frame_gbuffer_d source_relative_meso substrate_raw terrain_geomorphology actual_compact_manifest_scope actual_broad_rosette_native actual_fine_ecotone_native actual_crown_air_plume actual_vertex_living_meadow actual_riparian_nomination actual_bank_crown_over_water_optical'''.split())
assert len(FEATURES)==70

# Reviewed grouped driver literal sequence; placeholders bind actual local paths and manifest bytes.
FLAGS = ('-game', '-unattended', '-RenderOffscreen', '-WaymarkTest', '-WayfinderReview', '-WildwoodStudioProject', '-StudioHanamiPreview02', '-StudioCC0Production', '-WildwoodStudioGroundTrial', '-StudioSeatWitness', '-StudioGroundFootprintWitness', '-StudioGroundLifeWitness', '-StudioLightingReadback', '-StudioBiomePopulationTrial', '-SaveToUserDir', '-UserDir={PROFILE}', '-ForceRes', '-ResX=1280', '-ResY=720', '-Windowed', '-NoSplash', '-NoSound', '-ABSLOG={GAME}', '-StudioHanamiPreview02ManifestSHA1={MANIFEST_SHA1}', '-WildwoodStudioCoverage', '-StudioHydraulicWitness', '-StudioHydraulicCloseWitness', '-StudioHanamiPreview02Grouped=ground-guild', '-StudioHanamiPreview02Landscape=candidate', '-StudioHanamiPreview02DryValleyWitness', '-StudioHanamiPreview02LandscapeGeoTriage', '-StudioHanamiPreview02RichVisual', '-StudioHanamiPreview02MappedWoodland', '-StudioHanamiPreview02TerrainRaw', '-StudioHanamiPreview02WoodlandMap=candidate', '-StudioHanamiPreview02AntiRepeat=candidate', '-StudioHanamiPreview02AntiRepeat3m=candidate', '-StudioHanamiPreview02RichMapComposite', '-StudioHanamiPreview02ContinuousDryValley', '-StudioHanamiPreview02RockMossFinish=candidate', '-StudioHanamiPreview02NaturalInletBanks', '-StudioHanamiPreview02MeadowRelief', '-StudioHanamiPreview02CompositeCalibrated', '-StudioHanamiPreview02BrackenD', '-StudioHanamiPreview02EyePair', '-StudioHanamiPreview02ArtOverhaul', '-StudioHanamiPreview02SoilMantle', '-StudioHanamiPreview02FloorAssemblies', '-StudioHanamiWildGrassSettledPrefix', '-StudioHanamiPreview02DetachedPetalsFuller', '-StudioHanamiPreview02NaturalDryLandforms', '-StudioHanamiPreview02DielectricWater', '-StudioHanamiPreview02PetalDepositUndercoat', '-StudioHanamiPreview02CalibratedForestEye', '-StudioHanamiPNConnectedInfill', '-StudioHanamiWildGrassHighArea', '-StudioHanamiPreview02CrownFallUndercoat', '-StudioHanamiPreview02CanopyPassage', '-StudioHanamiPreview02FreshwaterScattering', '-StudioHanamiPreview02LeafColorTransfer', '-StudioHanamiPreview02PhysicalMicroClasts', '-StudioHanamiWildGrassFar', '-StudioHanamiPreview02CrownAirLOD', '-StudioHanamiPreview02CrownAirRaster', '-StudioHanamiPreview02SharedCanopyAir', '-StudioHanamiPreview02ArtOpenSubstrate', '-StudioHanamiPreview02TerrainGeomorphology', '-StudioHanamiPreview02BankCutbanks', '-StudioHanamiPreview02ArtCoherentOpenSubstrate', '-StudioHanamiShoreDepositBands', '-StudioHanamiPreview02CrownAirCurtain', '-StudioHanamiFrameAttribution', '-StudioHanamiWildGrassLowSward', '-StudioHanamiOuterCanopyStock', '-StudioHanamiPreview02ArtLocalWater', '-StudioHanamiPreview02LivingSurfaceRoles', '-StudioHanamiPreview02HumanLandforms', '-StudioHanamiPreview02CrownAirFresh', '-StudioHanamiOuterCanopyLODStudy', '-StudioHanamiPreview02LivingMeadowContinuity', '-StudioHanamiPreview02StockCanopyCamera', '-StudioHanamiWildGrassTallOpenStock', '-StudioHanamiPreview02SedimentContour', '-StudioHanamiPreview02ForestSoilMicrorelief', '-StudioHanamiPreview02CrownAirPlume', '-StudioHanamiPreview02VertexLivingMeadow', '-StudioHanamiPNBroadRosettes', '-StudioHanamiPNFineEcotone', '-StudioHanamiRiparianNomination', '-StudioHanamiPreview02PhysicalPetalMantle')
# Per-gate structural anchors from the actual historical native receipt and current mantle/optical parsers.
ANCHORS = {'natural_landforms_native_and_population': ('scope', 'native_head', 'world'), 'calibrated_forest_eye': ('rows', 'fresh_registered', 'added_positive'), 'explicit_art_scope': (), 'actual_group_physical_walk_camera': ('terrain', 'actual_grouped_async', 'source_header_line_range'), 'actual_inlet_meadow': ('inlet', 'inlet_contacts', 'water'), 'source_relative_meso': (), 'authentic_dark_floor': (), 'actual_petal_undercoat': ('private', 'owner', 'textures'), 'authentic_wild_grass': ('admission', 'source', 'tiles'), 'pn_connected_infill': ('source', 'actual_tiles', 'actual_wind'), 'carpet': ('admission', 'source', 'rows', 'shared', 'backfill_rows', 'mask_rows', 'source_and_geometry_only'), 'fern_low_leaf': ('fern', 'low_leaf'), 'detached_air': ('admission', 'actual_field', 'status'), 'actual_sediment_source_frame': ('admission', 'terrain', 'forms'), 'art_light': ('admission', 'stages', 'release'), 'actual_renderer_startup': ('renderer', 'preconditions'), 'substrate_raw': ('rows', 'projection_rows', 'files'), 'actual_art_substrate_master': ('admitted', 'other_candidate_rows'), 'native_seat_timing': ('slow_tile_rows', 'slow_group_rows', 'positive_sample_observed'), 'complete_scope': (), 'complete_physical_ground': ('mantle', 'optional_shore_geometry_held'), 'complete_registered_aprons': ('parents', 'tiles', 'shared'), 'complete_settled_grass': ('admission', 'rings', 'tiles'), 'complete_fuller_air': ('admission', 'projection'), 'same_frame_gbuffer_d': ('frame', 'roi', 'log_sha256'), 'actual_fixed_auto_eyes': ('forest', 'field'), 'actual_crown_fall': ('halo', 'actual_mask', 'optical'), 'actual_freshwater_scattering': (), 'actual_open_area': ('tiles', 'stations', 'optical'), 'actual_low_forest_apron': ('sources', 'tiles', 'optical'), 'actual_known_wood_camera': ('actual_challenge', 'actual_registered_owner', 'actual_gameplay_clamp_claim'), 'actual_leaf_color': ('private', 'source', 'visual_accepted'), 'terrain_geomorphology': ('source', 'transects', 'visual_accepted'), 'physical_microgeometry': (), 'actual_root_moss_clasts': ('source', 'tiles'), 'far_grass': ('tiles', 'residency', 'retirements'), 'actual_crown_air_lod_raster': ('local', 'raster'), 'actual_shared_canopy_air': ('tiles', 'readback'), 'actual_open_substrate': ('private', 'source'), 'actual_dry_cutbanks': ('source', 'windows', 'contacts'), 'actual_coherent_open_substrate': (), 'actual_sediment_water_independent': (), 'actual_crown_air_curtain': ('curtain', 'actual_pre_aa_raster', 'lit_claim'), 'actual_group_frame_attribution': ('groups', 'rows', 'terminal'), 'actual_low_sward': ('sources', 'actual_tiles', 'actual_stations'), 'actual_primary_ring_budget': ('reserve', 'rebalances', 'far_retired'), 'actual_outer_canopy': ('native_stock', 'tiles', 'bank_sites'), 'actual_local_water_field': ('begin', 'actual_fields', 'uploads'), 'actual_living_surface_roles': ('private', 'actual_role_scalar', 'selected_original_material'), 'actual_grass_publish_accounting': ('grass_publish', 'forward_retire', 'low_litter_register'), 'actual_human_landforms': ('source', 'native'), 'actual_frozen_field_route': ('source', 'native_route', 'points'), 'actual_fresh_air': ('rows', 'visual_acceptance'), 'actual_canonical_self_mask': ('masks', 'restore', 'scope'), 'actual_meadow_continuity': ('grid_dry', 'gains10', 'prior_sum'), 'actual_outer_lod_source': ('audits', 'lods'), 'actual_water_cache_and_canopy': ('cache', 'unavailable_native_crown_snapshots', 'actual_known_required_by_independent_local_water_gate'), 'actual_native_short_alder': ('short_native_sources', 'not_an_optical_claim', 'unknown_halo_still_excluded'), 'actual_stock_close_camera': ('candidates', 'actual_envelope', 'physical_applied'), 'actual_water_climate_admission_memo': ('samples', 'max_admission_ms', 'uses'), 'actual_tall_open_stock': ('rows', 'source_projection_not_union', 'visual_accepted'), 'actual_forest_soil': ('source', 'native', 'visual_accepted'), 'actual_riparian_bank': ('status', 'unique', 'events'), 'actual_compact_manifest_scope': (), 'actual_broad_rosette_native': ('actual_sources', 'actual_tiles', 'stations'), 'actual_fine_ecotone_native': ('actual_tiles', 'positive_tile_events', 'optical_proven'), 'actual_crown_air_plume': ('actual_rows', 'emission_causal_or_optical_claim'), 'actual_vertex_living_meadow': ('actual_vertex', 'material_role_only', 'optical_proven'), 'actual_riparian_nomination': ('exact_aspen', 'actual_native_pairs', 'actual_all_new'), 'actual_bank_crown_over_water_optical': ('gate', 'actual_result', 'actual_crown_over_water', 'woody_branch_material_hold', 'visual_accepted', 'artifacts')}
assert set(ANCHORS)==FEATURES


def require(ok, reason):
    if not ok: raise ValueError(reason)

def sha(path):
    with path.open('rb') as f: return hashlib.file_digest(f,'sha256').hexdigest()

def pin(path, digest, limit=None):
    require(isinstance(digest,str) and DIGEST.fullmatch(digest), 'exact reviewed SHA256 required')
    require(path.is_file() and path.resolve()==path, 'exact local file required')
    if limit is not None: require(0<path.stat().st_size<=limit, 'file outside reviewed size bound')
    require(sha(path)==digest,'local identity mismatch: '+path.name)
    return path

def local_json(path,digest,limit): return json.loads(pin(path,digest,limit).read_bytes())

def root_guard(root):
    require(root.is_absolute() and root.resolve()==root and root.is_dir(),'exact local host root')
    require(not (root/'gaming-mode.gate').exists(),'gaming mode; no evidence hashing/routing')

def binding(root, operator_descriptor, operator_descriptor_sha, request):
    """Trusted explicit operator input only: never deserialize a descriptor/path from a submission.
    The request is a deliberately tiny typed selector, not commands or flags.
    """
    root_guard(root);e=root/'Evidence';require(operator_descriptor.parent==e, 'trusted local descriptor only')
    d=local_json(operator_descriptor,operator_descriptor_sha,64*1024)
    require(set(d)=={'version','kind','case','profile','source','public','driver_sha256','common_sha256','physical_parser_sha256','extra_parser_sha256','astra_parser_sha256','native_group_only','owner_activation','publication','s02_admitted','lease_owner','status'},'exact binding fields; no arbitrary executable or paths')
    require(type(d['version']) is int and d['version']==1 and d['kind']==KIND and d['case']==CASE and d['profile']==PROFILE and d['native_group_only'] is True and all(d[k] is False for k in ('owner_activation','publication','s02_admitted')) and d['lease_owner']=='existing_hanami_package_worker' and d['status']=='REVIEWED_LOCAL_SPECIAL_ADAPTER_PENDING_ACTUAL_ADMISSION','exact special profile and lease authority')
    require(all(isinstance(d[k],str) and SHA.fullmatch(d[k]) for k in ('source','public')) and d['source']!=d['public'],'source and public parent identity')
    require(all(isinstance(d[k],str) and DIGEST.fullmatch(d[k]) for k in ('driver_sha256','common_sha256','physical_parser_sha256','extra_parser_sha256','astra_parser_sha256')),'reviewed tool identities')
    require(request=={k:d[k] for k in ('kind','case','profile','source','public')},'typed request differs from operator binding; no metadata commands/extra fields')
    return d

def paths(root,d):
    e=root/'Evidence';s=d['source'];p=root/'Tests'/f'WayfinderTest-Studio-Review-Preview02-{s[:4]}-ArtCarpetBank-r01'
    label=f'studio-native-{s[:8]}-preview02-art-carpet-bank-astra-r01-grouped'
    return dict(driver=e/DRIVER,common=e/f'studio-art-carpet-bank-astra-{s[:4]}-common-next.py',admission=e/f'studio-{s[:8]}-art-carpet-bank-astra-admission.json',profile=p,result=e/(label+'-result.json'),raw=e/(label+'-Game.log'),riparian=root/'Coordination/HanamiRiparianLattice/final-a529-r05-run.log',mantle=e/'studio-hanami-physical-petal-mantle-portable-result01.json')

def checked_admission(root,d,p,admission_sha):
    a=local_json(p['admission'],admission_sha,4<<20)
    require(a['status']==ADMISSION_STATUS and a['source']==d['source'] and a['public']==d['public'] and type(a['headers']) is int and a['headers']==38 and type(a['content_count']) is int and a['content_count']==1738 and a['s02_directional_apron_admitted'] is False and a['carpet_bank_astra_source_receipts'] and a['carpet_bank_astra_external_source_receipts'],'exact actual common admission, not a generic Foundry DLL')
    require(all(isinstance(a[k],str) and DIGEST.fullmatch(a[k]) for k in ('copy_sha','dll_sha','content_map','plan_sha','owner05_feedback_approval_sha256','prior_art_surface_group_sha256')),'actual reviewed copy/DLL/retention identities')
    require(isinstance(a['retention'],dict) and a['retention'],'protected owner/ordinary retention')
    return a

def route(root, operator_descriptor, operator_descriptor_sha, request, *, admission_sha, r05_sha, mantle_sha, operator_native_reviewed=False):
    """Return a reviewed route, NEVER launch or acquire Foundry/UnrealLease.
    Calling this inside a worker lock before native dispatch is prohibited: the
    specialized driver owns the existing worker lock and native yield policy.
    The grouped driver's own inspect/run performs deeper live verification.
    """
    d=binding(root,operator_descriptor,operator_descriptor_sha,request);p=paths(root,d);e=root/'Evidence'
    pin(p['driver'],d['driver_sha256'],128<<10);pin(p['common'],d['common_sha256'],128<<10)
    for name,key in (('studio-hanami-art-carpet-bank-physical-evidence-next.py','physical_parser_sha256'),('studio-hanami-art-carpet-bank-extra-evidence-r03.py','extra_parser_sha256'),('studio-astra-s03s06-readback-next.py','astra_parser_sha256')):pin(e/name,d[key],128<<10)
    a=checked_admission(root,d,p,admission_sha);pin(p['riparian'],r05_sha,16<<20);pin(p['mantle'],mantle_sha,4<<20)
    require(not p['profile'].exists() and not p['result'].exists() and not p['raw'].exists(),'fresh exact grouped fixture; existing result must be separately imported')
    require(type(operator_native_reviewed) is bool,'explicit operator review boolean')
    argv=[sys.executable,'-B',str(p['driver']),'--common',str(p['common']),'--common-sha',d['common_sha256'],'--admission',str(p['admission']),'--admission-sha',admission_sha,'--source',d['source'],'--public',d['public'],'--riparian-r05-sha',r05_sha,'--physical-mantle-portable-sha',mantle_sha,'--astra-readback','--owner-native-slot-reviewed' if operator_native_reviewed else '--inspect']
    return dict(kind=KIND,case=CASE,profile=str(p['profile']),source=d['source'],public=d['public'],copy=a['copy_sha'],dll=a['dll_sha'],admission_sha256=admission_sha,argv=argv,lease_owner='existing_hanami_package_worker',acquire_foundry_lease=False,operator_native_reviewed=operator_native_reviewed,actual_native_executed=False,release_eligible=False)

def exact_flags(profile, manifest):
    replacements={'{PROFILE}':str(profile),'{GAME}':str(profile/'Game.log'),
                  '{MANIFEST_SHA1}':hashlib.sha1(manifest.read_bytes()).hexdigest()}
    return [next((flag.replace(k,v) for k,v in replacements.items() if k in flag),flag) for flag in FLAGS]

def proof_roster(payload):
    require(isinstance(payload,dict),'actual evidence object required')
    passed=payload.get('independent_feature_evidence',{});held=payload.get('independent_feature_holds',{})
    require(type(passed) is dict and type(held) is dict and set(passed).isdisjoint(held) and
            (set(passed)|set(held))<=FEATURES,'actual named native proof roster')
    for k,v in passed.items():
        keys=ANCHORS[k]
        if keys:
            require(type(v) is dict and all(x in v and v[x] is not None for x in keys),'missing native gate payload: '+k)
        else:
            require(type(v) is list and bool(v) and all(type(x) is dict and bool(x) for x in v),'missing native gate rows: '+k)
    require(all(type(v) is str and bool(v.strip()) for v in held.values()),'actual hold reasons required')
    return passed,held

def verified_png(path, digest, width, height):
    """Decode the complete native noninterlaced 8-bit RGB/RGBA PNG stream.
    A CRC-checked header or a valid hash alone cannot prove an image exists.
    Exact dimensions bound deflate output; no external codec or subprocess.
    """
    limit=32<<20
    require(type(digest) is str and DIGEST.fullmatch(digest),'exact PNG digest required')
    require(path.is_file() and path.resolve()==path and 0<path.stat().st_size<=limit,'exact local bounded PNG required')
    with path.open('rb') as f:data=f.read(limit+1)
    require(0<len(data)<=limit and hashlib.sha256(data).hexdigest()==digest,'PNG bytes or digest changed')
    require(data[:8]==bytes.fromhex('89504e470d0a1a0a'),'PNG signature required')
    off=8;header=False;palette=False;transparency=False;ended=False;pixels=[];idat=False;idat_closed=False;channels=0;chunks=0
    while off<len(data):
        chunks+=1
        require(chunks<=4096 and off+12<=len(data),'PNG chunk count or truncated chunk')
        n=struct.unpack_from('>I',data,off)[0];kind=data[off+4:off+8];end=off+12+n
        require(end<=len(data) and n<=limit and re.fullmatch(rb'[A-Za-z]{2}[A-Z][A-Za-z]',kind),'PNG chunk length/type')
        payload=data[off+8:off+8+n];crc=struct.unpack_from('>I',data,off+8+n)[0]
        require((zlib.crc32(kind+payload)&0xffffffff)==crc,'PNG chunk CRC mismatch')
        require(not ended and (header or kind==b'IHDR'),'PNG first/final chunk order')
        if kind==b'IHDR':
            require(not header and n==13,'PNG exact single IHDR')
            w,h,depth,color,compression,filtering,interlace=struct.unpack('>IIBBBBB',payload)
            require((w,h)==(width,height) and depth==8 and color in (2,6) and compression==filtering==interlace==0,
                    'PNG expected native RGB/RGBA8 noninterlaced raster')
            channels=3 if color==2 else 4;header=True
        elif kind==b'PLTE':
            require(not idat and not palette and 0<n<=768 and n%3==0,'PNG palette ordering/length')
            palette=True
        elif kind==b'tRNS':
            require(not idat and not transparency and channels==3 and n==6,'PNG transparency ordering/length')
            require(all(v<256 for v in struct.unpack('>HHH',payload)),'PNG transparency sample range')
            transparency=True
        elif kind==b'IDAT':
            require(not idat_closed,'PNG IDAT must be consecutive')
            idat=True;pixels.append(payload)
        elif kind==b'IEND':
            require(idat and n==0 and end==len(data),'PNG missing data or trailing bytes after IEND')
            ended=True
        else:
            # Ancillary metadata cannot substitute for image data. Reject any
            # unrecognized critical chunk or animated/multiple-frame payload.
            require(kind[0]&32 and kind not in (b'acTL',b'fcTL',b'fdAT'),'PNG unsupported critical/animated chunk')
        if idat and kind!=b'IDAT':idat_closed=True
        off=end
    require(header and idat and ended and any(pixels),'PNG complete IHDR/IDAT/IEND required')
    stride=1+width*channels;expected=height*stride
    try:
        z=zlib.decompressobj()
        raster=z.decompress(b''.join(pixels),expected+1)
    except zlib.error as exc:
        raise ValueError('PNG invalid deflate stream') from exc
    require(len(raster)==expected and z.eof and not z.unused_data and not z.unconsumed_tail,
            'PNG truncated, overlong or incomplete scanline stream')
    # Every byte of every scanline is present, with a legal PNG filter.
    # Filters 0..4 have a total deterministic modulo-256 inverse for RGB8/
    # RGBA8; no pixel-color inference is made for optical or visual claims.
    require(all(v<=4 for v in raster[::stride]),'PNG invalid scanline filter')
    return len(data)

def screenshot_files(profile, images):
    require(type(images) is dict and 0<len(images)<=512,'actual screenshot map required')
    screen=profile/'Saved/Screenshots';seen=set()
    for name,digest in images.items():
        require(type(name) is str and name and len(name)<=240,'exact relative screenshot name')
        parts=name.replace(chr(92),'/').split('/')
        require(all(x and x not in ('.','..') and not any(c in x for c in ':<>|"*?') for x in parts)
                and parts[-1].lower().endswith('.png'),'unsafe screenshot path')
        canonical='/'.join(parts).casefold()
        require(canonical not in seen,'duplicate screenshot identity');seen.add(canonical)
        verified_png(screen.joinpath(*parts),digest,1280,720)
    actual={q.relative_to(screen).as_posix().casefold() for q in screen.rglob('*.png') if q.is_file()}
    require(actual==seen,'screenshot manifest must cover exact local PNG inventory')
    return len(seen)

def verify_crown(profile, payload, native):
    v=payload['independent_feature_evidence']['actual_bank_crown_over_water_optical']
    require(v['actual_crown_over_water'] is True and v['woody_branch_material_hold'] is True and
            v['visual_accepted'] is False,'crown depth pass is not visual/branch acceptance')
    require(type(v['actual_result']) is list and len(v['actual_result'])==1 and type(v['actual_result'][0]) is dict and
            v['gate'].get('crown_over_water')=='1' and v['gate'].get('woody_branch_review_hold')=='1',
            'exact independent crown gate records required')
    result=v['actual_result'][0]
    required={'id':'d99bacf856f32f8b','same_capture_view':'1','actual_tree_depth':'1','actual_water_depth_pass':'1',
              'actual_terrain_depth':'1','control_substrate_proxy':'1','calibrated':'1','crown_over_water':'1',
              'branch_material_id':'0','woody_branch_review_hold':'1','player_camera_changed':'0',
              'scene_visibility_mutated':'0','post_performance':'1','release':'0'}
    require(result==native and all(result.get(k)==x for k,x in required.items()),'actual result row must match independent raw native optical marker')
    for k in ('crown_pixels','largest','open_rock_control','game_frame'):
        require(type(result.get(k)) is str and re.fullmatch('[0-9]+',result[k]),'actual optical numeric field '+k)
    require(int(result['crown_pixels'])>=int(result['largest'])>=64 and int(result['open_rock_control'])>=64 and int(result['game_frame'])>0,
            'unchanged physical crown/control area threshold')

    a=v['artifacts'];expected={'depth-and-physical.f32':512*512*9*4,'labels.u8':512*512,'actual-lit.png':None,'receipt.txt':None}
    require(type(a) is dict and set(a)==set(expected),'exact independent crown artifact roster')
    for name,n in expected.items():
        row=a[name];require(type(row) is dict and type(row.get('bytes')) is int and row['bytes']>0 and
                           (n is None or n==row['bytes']),'actual crown artifact byte count')
        path=profile/'Saved/BankOpticalWitness'/name
        if name=='actual-lit.png':
            require(verified_png(path,row.get('sha256'),512,512)==row['bytes'],'actual crown PNG size changed')
            continue
        f=pin(path,row.get('sha256'),32<<20)
        require(f.stat().st_size==row['bytes'],'actual crown artifact size changed')
        if name=='receipt.txt':
            rec=dict(re.findall(r'(\w+)=([^\s]+)',f.read_text(encoding='utf-8-sig')))
            exact={'id':result['id'],'width':'512','height':'512','min_crown_pixels':'64','min_control_pixels':'64',
                   'frame':result['game_frame'],'crown_pass':'1','woody_branch_material_hold':'1','calibrated':'1'}
            for k in ('crown_pixels','largest','open_rock_control'):exact[k]=result[k]
            require(all(rec.get(k)==x for k,x in exact.items()),'independent native receipt must match raw optical result')

    require(payload.get('woody_branch_material_review')==dict(status='HOLD_NO_ACTUAL_BRANCH_MATERIAL_CLASSIFICATION',art_accepted=False),
            'explicit separate woody branch review hold required')

def terminal_log(path):
    # Exact markers from native log, not result status alone. No reexecution of
    # parsers: exact operator-reviewed parser/receipt hashes still bind full proof.
    need={'STUDIO_HANAMI_ART_CARPET_BANK_ADMISSION':{'exact_profile':'1','full_hst_soil_base':'1','manifest_optional_bits':'31','physical_mantle':'1','bank_nomination':'1','owner':'0','release':'0'},
          'STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE_PASS':{'mask':'2447','single_world':'1','owner_activation':'0','release':'0'},
          'STUDIO_HANAMI_BANK_OPTICAL_GATE':{'crown_over_water':'1','woody_branch_review_hold':'1','post_performance':'1','release':'0'}}
    found={k:0 for k in need};optical=[]
    with path.open('r',encoding='utf-8',errors='replace') as f:
        for line in f:
            if 'STUDIO_HANAMI_BANK_OPTICAL_RESULT ' in line:
                optical.append(dict(re.findall(r'(\w+)=([^\s]+)',line.split('STUDIO_HANAMI_BANK_OPTICAL_RESULT ',1)[1])))
            for tag,fields in need.items():
                if tag+' ' in line:
                    actual=dict(re.findall(r'(\w+)=([^\s]+)',line.split(tag+' ',1)[1]))
                    require(all(actual.get(k)==v for k,v in fields.items()),'native terminal marker mismatch: '+tag)
                    found[tag]+=1
    require(all(n==1 for n in found.values()) and len(optical)==1,'exact native terminal/optical markers absent or duplicated')
    return optical[0]

def translate(root, operator_descriptor, operator_descriptor_sha, request, *, admission_sha, r05_sha, mantle_sha, result_sha):
    """Import an actual terminal receipt, NOT a native executor or replacement validator.
    Compact evidence references preserve the full private source receipt and raw log locally.
    """
    d=binding(root,operator_descriptor,operator_descriptor_sha,request);p=paths(root,d)
    a=checked_admission(root,d,p,admission_sha);raw=local_json(p['result'],result_sha,64<<20)
    require(raw['status'] in HOLDS|{PASS},'nonterminal or unknown result; do not attest')
    require(raw['source']==a['source'] and raw['public']==a['public'] and raw['copy_sha256']==a['copy_sha'] and raw['dll_sha256']==a['dll_sha'] and raw['content_map']==a['content_map'] and raw['profile']==str(p['profile']) and type(raw['mask']) is int and raw['mask']==2447 and raw['retention_before']==raw['retention_after']==a['retention'] and all(raw[k] is False for k in ('release_eligible','publication_authority','owner_activated','art_accepted','same_camera_claim','individual_causal_claim')),'actual exact source/module/profile/retention, no owner/visual claim')
    game=raw.get('actual_game_exit');require(game is None or type(game) is int,'native exit must be exact integer or absent')
    payload=raw.get('actual',{});passed,held=proof_roster(payload)
    require(game is not None or not (passed or held),'unstarted native cannot attest native gates')
    evidence=[dict(path=str(p['result']),sha256=result_sha),dict(path=str(p['admission']),sha256=admission_sha)]
    if game is not None:
        require(raw['actual_log']==str(p['raw']),'actual fixed raw path');pin(p['raw'],raw['actual_log_sha256'],128<<20)
        evidence.append(dict(path=str(p['raw']),sha256=raw['actual_log_sha256']))
        require(raw['actual_r05_riparian_sha256']==r05_sha and raw['actual_physical_mantle_portable_sha256']==mantle_sha and raw['physical_parser_sha256']==d['physical_parser_sha256'] and raw['extra_parser_sha256']==d['extra_parser_sha256'] and raw['astra_parser_sha256']==d['astra_parser_sha256'] and type(raw['optional_mask']) is int and raw['optional_mask']==31 and raw['diagnostic_timing_overhead_not_isolated'] is True,'actual physical/source/parser provenance')
        manifest=p['profile']/'HanamiPreview02.manifest';lines=pin(manifest,raw['manifest_sha256'],4096).read_text(encoding='utf8').splitlines()
        require(len(lines)==9 and lines[:3]==['HANAMI_PRIVATE_PREVIEW02','fixture',d['source']] and re.fullmatch('[a-f0-9]{40}',lines[3]) and lines[4:]==[a['copy_sha'],a['content_map'],'2447','ART_CARPET_BANK_V1','31'],'actual exact profile manifest')
        require(raw.get('flags')==exact_flags(p['profile'],manifest),'actual exact grouped flags/values/path/manifest SHA1')
        pin(p['riparian'],r05_sha,16<<20);pin(p['mantle'],mantle_sha,4<<20)
        pin(p['driver'],d['driver_sha256'],128<<10);pin(p['common'],d['common_sha256'],128<<10)
        for name,key in (('studio-hanami-art-carpet-bank-physical-evidence-next.py','physical_parser_sha256'),('studio-hanami-art-carpet-bank-extra-evidence-r03.py','extra_parser_sha256'),('studio-astra-s03s06-readback-next.py','astra_parser_sha256')):
            pin(root/'Evidence'/name,d[key],128<<10)
        if 'actual_images' in payload:screenshot_files(p['profile'],payload['actual_images'])
    complete=(game==0 and set(passed)==FEATURES and not held and bool(payload.get('actual_images')))
    require(raw['status']!=PASS or complete,'terminal technical pass requires all seventy independent proof names, actual native exit and screenshots')
    if raw['status']==PASS:
        native=terminal_log(p['raw']);verify_crown(p['profile'],payload,native)
    outcome='pass' if raw['status']==PASS else ('blocked' if game is None else 'interrupted' if game in (75,124) else 'fail')
    # Preserve per-gate names without enlarging ordinary Foundry's 64KiB record.
    checks={name:('pass' if name in passed else 'hold' if name in held else 'not_run_or_incomplete') for name in sorted(FEATURES)}
    return dict(kind=KIND,case=CASE,source=d['source'],public=d['public'],profile=str(p['profile']),copy=a['copy_sha'],dll=a['dll_sha'],content_map=a['content_map'],outcome=outcome,technical_only=True,actual_game_exit=game,feature_checks=checks,actual_pass_count=len(passed),actual_hold_count=len(held),evidence=evidence,visual_acceptance='PENDING_INDEPENDENT_ACTUAL_REVIEW',woody_branch_material='HOLD_NO_ACTUAL_BRANCH_MATERIAL_CLASSIFICATION',astra_diagnostics='SEPARATE_SOURCE_PROXIES_ONLY',diagnostic_timing_overhead_isolated=False,normal_foundry_write_read_case=False,owner_activation=False,release_eligible=False,publication_authority=False)
