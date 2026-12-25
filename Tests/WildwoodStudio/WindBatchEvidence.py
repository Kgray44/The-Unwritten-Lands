"""Actual per-world provider identity and real renderer capacity evidence."""
import re

LIMIT = (2**22 - 2)//2
POSES = 8

def inspect(data, stages, visits, oak_receipt=None):
    from OakCohortEvidence import OakProof,OBJECT
    oak=OakProof(oak_receipt);expected=9 if oak.sha else 8
    if re.search(r"(?:Transform|Object.space|Bone hierarchy) skinning buffer reached max capacity", data, re.I):
        raise ValueError("Actual renderer skinning capacity exceeded; ref pose not qualified")
    owners = list(re.finditer(r"STUDIO_WIND_SHARED_PROVIDER begin provider_id=(\d+) world=(\S+)", data))
    endings = list(re.finditer(r"STUDIO_WIND_SHARED_PROVIDER end provider_id=(\d+) sources=(\d+) transforms=(\d+)", data))
    if len(owners) != visits or len(endings) != visits:
        raise ValueError("Exact native shared provider lifetime missing")
    result, lifetimes = {}, []
    for i, (owner, end) in enumerate(zip(owners, endings)):
        if not owner.end() < end.start() or (i and endings[i-1].end() > owner.start()):
            raise ValueError("Overlapping or unbalanced provider ownership")
        provider = int(owner[1])
        if provider <= 0 or int(end[1]) != provider or int(end[2]) != expected:
            raise ValueError("World provider identity or eight-asset retirement differs")
        body = data[owner.end():end.start()]
        admissions = re.findall(r"STUDIO_WIND_ADMISSION path=(\S+) asset_id=(\d+) provider_id=(\d+) raw_bones=(\d+) poses=(\d+) transforms=(\d+) total_transforms=(\d+) total_hierarchy=(\d+) total_object_space=(\d+) limit=(\d+) sources=(\d+) metadata_bones=(\d+)", body)
        if len(admissions) != expected:
            raise ValueError("Actual eight-source transform admission absent")
        cost, hierarchy, objectspace = 0, 0, 0
        admitted = {}
        metadata_counts = {}
        ids = set()
        for index, row in enumerate(admissions, 1):
            path = row[0]
            asset, pid, bones, poses, transforms, total, hier, obj, limit, count, metadata = map(int, row[1:])
            cost += 2*bones*poses
            hierarchy += bones
            objectspace += 10*bones
            if (path in admitted or asset in ids or asset <= 0 or pid != provider or not 0 < bones <= 65535
                or poses != POSES or metadata < 0 or metadata > bones or transforms != 2*bones*poses
                or (total, hier, obj, limit, count) != (cost, hierarchy, objectspace, LIMIT, index)
                or max(cost, hierarchy, objectspace) > LIMIT):
                raise ValueError("Actual source budget/metadata mismatch")
            admitted[path] = bones
            metadata_counts[path] = {"mesh_baked_bones":metadata,"raw_bones":bones,"force_bake_count_matches":metadata==bones}
            ids.add(asset)
        if oak.sha and (admitted.get(OBJECT)!=636 or metadata_counts[OBJECT]["mesh_baked_bones"]!=636):raise ValueError("Actual ninth Oak shared provider source missing")
        if not oak.sha and OBJECT in admitted:raise ValueError("Unapproved Oak shared provider source")
        if int(end[3]) != cost:
            raise ValueError("Actual budget retirement mismatch")
        rows = re.findall(r"STUDIO_WIND_BATCH stage=(\S+) path=(\S+) batches=(\d+) instances=(\d+) provider_count=(\d+) provider_id=(\d+) raw_bones=(\d+) poses=(\d+) missing=(\d+)", body)
        current = {}
        for stage, path, *values in rows:
            batches, instances, count, pid, bones, poses, missing = map(int, values)
            frame = current.setdefault(stage, {})
            if stage not in stages or path in frame or path not in admitted or batches <= 0 or instances < batches or count != 1 or pid != provider or bones != admitted[path] or poses != POSES or missing:
                raise ValueError("Actual registered source did not share the admitted provider")
            frame[path] = {"batches":batches,"instances":instances,"raw_bones":bones,"poses":poses}
        for stage, sources in current.items():
            if stage in result:
                raise ValueError("Duplicate actual wind stage")
            nanite_paths = re.findall(r"STUDIO_NANITE_SOURCE stage="+re.escape(stage)+r" path=(\S+) batches=(\d+) instances=(\d+)", data)
            if {row[0] for row in nanite_paths} != set(sources) or len(nanite_paths) != len(sources):
                raise ValueError("Actual wind and renderer stage owner sets differ")
            if any((sources[path]["batches"],sources[path]["instances"]) != (int(b),int(n)) for path,b,n in nanite_paths):
                raise ValueError("Actual wind and renderer instance counts differ")
            result[stage] = {"provider_id":provider,"sources":sources}
        lifetimes.append({"provider_id":provider,"sources":len(admitted),"transforms":cost,"hierarchy":hierarchy,"object_space":objectspace,"limit":LIMIT,"mesh_baked_metadata":metadata_counts})
    if set(result) != set(stages):
        raise ValueError("Actual registered stage wind proof missing")
    return {"lifetimes":lifetimes,"stages":result,"renderer_capacity_error":False,"optical_branch_motion_claim":False,"force_solver_qualified":False}
