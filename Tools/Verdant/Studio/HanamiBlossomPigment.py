"""Optional artistic Yoshino blossom pigment study, not botanical measurement.
Only source-proven disconnected petal islands may be recolored. All other
pixels (including alpha, stems, leaves, calyx, transparent padding) untouched.
Original source and packed normal/transmission remain unchanged. The private
atlas and component manifest are deliberately not repository files.

Botanical color *direction*, not numeric calibration:
Flora of North America, Prunus yedoensis: white or pink petals
https://www.efloras.org/florataxon.aspx?flora_id=1&taxon_id=242341757
Oregon State Landscape Plants, Yoshino: pink buds, flowers open white
https://landscapeplants.oregonstate.edu/plants/prunus-yedoensis
"""
from pathlib import Path
import argparse,hashlib,json
import numpy as np
from PIL import Image,ImageDraw
W=np.asarray([.2126,.7152,.0722],dtype=np.float64)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def linear(a):
    a=np.asarray(a,dtype=np.float64)/255
    return np.where(a<=.04045,a/12.92,((a+.055)/1.055)**2.4)
def encoded(a):
    a=np.clip(a,0,1)
    return np.rint(255*np.where(a<=.0031308,a*12.92,1.055*a**(1/2.4)-.055)).astype(np.uint8)
def exact_mask(rgba,components):
    assert rgba.ndim==3 and rgba.shape[-1]==4 and len(components)>0 and len(components)<64
    canvas=Image.fromarray((rgba[:,:,3]>0).astype(np.uint8)*255).copy()
    for k,c in enumerate(components,1):
        x,y=c["seed_px"];assert canvas.getpixel((x,y))==255,"Ambiguous or disconnected source island"
        ImageDraw.floodfill(canvas,(x,y),k)
    ids=np.asarray(canvas);mask=(ids>0)&(ids<=len(components))
    for k,c in enumerate(components,1):
        y,x=np.where(ids==k);assert len(y)==c["nonzero_pixels"] and int(np.count_nonzero(rgba[y,x,3]>=128))==c["opaque_pixels"]
        assert [int(x.min()),int(y.min()),int(x.max())+1,int(y.max())+1]==c["bounds_xyxy"]
    assert np.all(rgba[:,:,3][mask]>0)
    return mask
def transform(rgb,arm):
    assert arm in ("Blush","Pale")
    l=linear(rgb);y=l@W
    # Reduce only excess blue relative to red (preserve existing red-pink
    # petals), then move toward neutral without altering source luminance.
    # This is an authored color direction, NOT fitted flower reflectance.
    rose=l.copy();rose[:,0]=np.maximum(l[:,0],l[:,2]);rose[:,2]=np.minimum(l[:,0],l[:,2])
    delta=rose-(rose@W)[:,None];neutral=y[:,None]
    delta*=.62 if arm=="Blush" else .16
    # Constrain gamut using the largest legal radial fraction from neutral.
    # The zero-luma chromatic difference keeps original luminance unchanged.
    with np.errstate(divide="ignore",invalid="ignore"):
        cap=np.where(delta>0,(1-neutral)/delta,np.where(delta<0,-neutral/delta,np.inf))
    frac=np.clip(np.min(cap,axis=1),0,1)
    out=neutral+delta*frac[:,None]
    assert np.max(np.abs(out@W-y))<1e-9
    return encoded(out)
def derive(rgba,mask,arm):
    result=rgba.copy()
    # At most 128 rows of temporary RGB float data, not the full 4K atlas.
    for top in range(0,rgba.shape[0],128):
        src=rgba[top:top+128];dst=result[top:top+128];m=mask[top:top+128]
        if np.any(m):dst[m,:3]=transform(src[m,:3],arm)
    assert np.array_equal(result[:,:,3],rgba[:,:,3]) and np.array_equal(result[~mask],rgba[~mask])
    return result
def stats(original,result,mask):
    a=original[mask,:3];b=result[mask,:3]
    ya=np.empty(len(a),dtype=np.float32);yb=np.empty(len(b),dtype=np.float32)
    for top in range(0,len(a),131072):
        sl=slice(top,top+131072);ya[sl]=linear(a[sl])@W;yb[sl]=linear(b[sl])@W
    return dict(pixels=int(mask.sum()),median_original_rgb=np.median(a,axis=0).tolist(),median_trial_rgb=np.median(b,axis=0).tolist(),
                p99_abs_linear_luminance_error=float(np.percentile(np.abs(ya-yb),99)),max_abs_linear_luminance_error=float(np.max(np.abs(ya-yb))),
                median_linear_luminance_original=float(np.median(ya)),median_linear_luminance_trial=float(np.median(yb)),
                nonpetal_bytes_unchanged=True,alpha_bytes_unchanged=True)
def main():
    p=argparse.ArgumentParser();p.add_argument("--manifest",type=Path,required=True);p.add_argument("--inspect",action="store_true");p.add_argument("--owner-private-art-source-reviewed",action="store_true");p.add_argument("--output-dir",type=Path)
    a=p.parse_args();assert a.inspect!=a.owner_private_art_source_reviewed
    m=json.loads(a.manifest.read_bytes());assert m["status"]=="ACTUAL_LICENSED_ATLAS_MANUALLY_IDENTIFIED_ISOLATED_PETAL_COMPONENTS" and not m["publication_authority"]
    source=Path(m["atlas"]);normal=Path(m["normal"]);review=Path(m["appearance_review"])
    for k,f in (("atlas_sha256",source),("normal_sha256",normal),("appearance_review_sha256",review)):
        assert sha(f)==m[k]
    rgba=np.asarray(Image.open(source).convert("RGBA"));assert list(rgba.shape)==[4096,4096,4]
    mask=exact_mask(rgba,m["components"]);assert len(m["components"])==13
    if a.inspect:assert a.output_dir is None
    else:
        assert a.output_dir and a.output_dir.resolve().is_relative_to(Path(r"D:\UnwrittenLands\Evidence").resolve()) and not a.output_dir.exists()
        a.output_dir.mkdir()
    rows={}
    for arm in ("Blush","Pale"):
        trial=derive(rgba,mask,arm);row=stats(rgba,trial,mask)
        assert row["p99_abs_linear_luminance_error"]<.006 and row["max_abs_linear_luminance_error"]<.01
        if not a.inspect:
            dest=a.output_dir/("YoshinoArtist"+arm+".png");Image.fromarray(trial).save(dest)
            assert np.array_equal(np.asarray(Image.open(dest)),trial)
            row["private_output_sha256"]=sha(dest)
        rows[arm]=row
    assert sha(source)==m["atlas_sha256"] and sha(normal)==m["normal_sha256"]
    out=dict(status="ARTIST_PETAL_ONLY_COLOR_STUDY_NOT_NATIVE_OR_AUTHENTIC_CULTIVAR",source_manifest_sha256=sha(a.manifest),source_atlas_sha256=sha(source),normal_sha256=sha(normal),texture_changed_pixels=int(mask.sum()),native_render=False,release_eligible=False,publication_authority=False,arms=rows)
    if not a.inspect:
        with (a.output_dir/"color-source-receipt.json").open("x",encoding="utf8") as f:json.dump(out,f,indent=2)
    print(json.dumps(out))
if __name__=="__main__":main()
