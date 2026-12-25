"""Exact native Oak-only trial evidence; never substitute an Aspen role."""
import hashlib,json,math,re
SOURCE="/Game/Megaplant_Library/Tree_English_Oak/Tree_English_Oak_Forest_01/SK_English_Oak_Forest_01_A"
OBJECT=SOURCE+"."+SOURCE.rsplit("/",1)[-1]
ROLE=23
class OakProof:
 def __init__(self,receipt=None):
  self.sha=None;self.cfg=None;self.admissions=0;self.pending={};self.summary=None;self.tiles={};self.ids={}
  if receipt is not None:
   raw=receipt.read_bytes();cfg=json.loads(raw)
   if cfg.get("status")!="EXACT_PRIVATE_OAK_COHORT_NATIVE_WOOD_APPROVED" or cfg.get("source_object")!=OBJECT or cfg.get("release_eligible") is not False:raise ValueError("Exact Oak cohort private approval")
   rad,half=cfg["proxy_radius_m"],cfg["proxy_half_height_m"]
   if not .04<=rad<=.48 or not rad<=half<=2:raise ValueError("Exact measured Oak trunk proxy")
   self.sha=hashlib.sha1(raw).hexdigest();self.cfg=cfg
 def line(self,line):
  if "STUDIO_OAK_COHORT_" not in line:return
  if not self.sha:raise ValueError("Unapproved native Oak cohort evidence")
  a=re.search(r"STUDIO_OAK_COHORT_SOURCE source=(\S+) bones=636 groups=3 width_m=([.\d]+) depth_m=([.\d]+) height_m=([.\d]+) root_cm=(-?[.\d]+) proxy_radius_m=([.\d]+) proxy_half_m=([.\d]+) receipt_sha1=([a-fA-F0-9]{40}) original_materials=1",line)
  b=re.search(r"STUDIO_OAK_COHORT_INSTANCE tile=(-?\d+),(-?\d+) id=([a-fA-F0-9]{16}) x_m=(-?[.\d]+) y_m=(-?[.\d]+) z_m=(-?[.\d]+) scale=1 proxy_radius_cm=([.\d]+) proxy_half_cm=([.\d]+) actual_registered=1 actual_pose=1 actual_trunk_query=1 mesh_query=0",line)
  t=re.search(r"STUDIO_OAK_COHORT_TILE tile=(-?\d+),(-?\d+) sampled=(\d+) habitat=(\d+) clearance_rejected=(\d+) accepted=(\d+)",line)
  if sum(map(bool,(a,b,t)))!=1:raise ValueError("Malformed actual Oak record")
  if a:
   if a[1]!=OBJECT or any(abs(float(a[i])-v)>.002 for i,v in zip(range(2,6),(4.567056,4.251981,17.686819,-.279663))) or abs(float(a[6])-self.cfg["proxy_radius_m"])>.00001 or abs(float(a[7])-self.cfg["proxy_half_height_m"])>.00001 or a[8].lower()!=self.sha:raise ValueError("Actual oak source/geometry/receipt differs")
   self.admissions+=1;return
  if not self.admissions:raise ValueError("Oak instance before actual native source")
  if b:
   tile=tuple(map(int,b.groups()[:2]));i=b[3];xyz=tuple(map(float,b.groups()[3:6]));rad,half=map(float,b.groups()[6:8])
   if tile!=(math.floor(xyz[0]/16),math.floor(xyz[1]/16)) or i in self.pending or abs(rad-100*self.cfg["proxy_radius_m"])>.002 or abs(half-100*self.cfg["proxy_half_height_m"])>.002:raise ValueError("Actual Oak stable ID/physical readback differs")
   self.pending[i]=(tile,xyz,rad,half)
  if t:
   if self.summary:raise ValueError("Duplicate Oak tile receipt")
   self.summary=tuple(map(int,t.groups()))
 def batch(self,r,v,path,n,c):
  if r!=ROLE:return
  if not self.admissions or v!=0 or path!=SOURCE or n!=1 or c!=2 or len(self.pending)!=1:raise ValueError("Exact Oak native batch absent or unexpected")
 def tile(self,x,y,canopy,slots):
  n=slots.get((ROLE,0,2),0)
  if not canopy:
   if n or self.pending or self.summary:raise ValueError("Oak far/near ownership overlap")
   return
  if not self.sha:return
  if not self.summary or self.summary[:2]!=(x,y) or self.summary[2]!=9 or self.summary[3]>9 or self.summary[4]>self.summary[3] or self.summary[5]!=n or n!=len(self.pending):raise ValueError("Oak habitat/physical tile counts differ")
  st=(self.summary[2:],tuple(sorted(self.pending.items())))
  if (x,y) in self.tiles and self.tiles[x,y]!=st:raise ValueError("Oak reentry changed stable tree")
  self.tiles[x,y]=st
  for i,row in self.pending.items():
   if i in self.ids and self.ids[i]!=row:raise ValueError("Oak ID changed physical identity")
   self.ids[i]=row
  self.pending={};self.summary=None
 def finish(self):
  if not self.sha:return {}
  if not self.admissions or self.pending or self.summary or not self.ids:raise ValueError("No actual Oak cohort tree registered")
  return {"actual_oak_cohort":{"unique_ids":len(self.ids),"tiles":len(self.tiles),"ids":self.ids,"private_receipt_sha1":self.sha,"visual_motion_in_world":"NOT_RUN","release_eligible":False}}
