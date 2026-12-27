"""Build a geometry-only lattice from an actual alpha-clipped source z-buffer.
Called by the existing reviewed private PBR bake, after all its exact source
checks. Does not read or write game assets. The per-pixel selected source's
authored material ordering is subtracted: no invented floating stack height.
"""
import hashlib,json
import numpy as np

def lattice(zbuffer,layer_offsets,original_alpha,source_result_sha,material_alpha_sha):
    if zbuffer.shape!=(1024,1024) or layer_offsets.shape!=zbuffer.shape or original_alpha.shape!=zbuffer.shape:
        raise ValueError("exact original native-source 1024 atlas")
    valid=np.isfinite(zbuffer)
    if not np.array_equal(valid,original_alpha.astype(bool)) or not np.all(np.isfinite(layer_offsets[valid])):
        raise ValueError("exact same alpha-clipped top-source identity")
    # The old CPU bake used .6mm ranking offsets to select overlapping
    # material layers. Keep the selected source surface but subtract this
    # artificial order, retaining genuine petal geometry only.
    physical=np.where(valid,zbuffer-layer_offsets,0.).astype('<f4')
    if float(physical.min())< -1.e-7 or float(physical.max())>.01:
        raise ValueError("nonphysical source thickness")
    physical=np.maximum(physical,0.).astype('<f4')
    index=np.floor(np.arange(28)*1024/28).astype(int)%1024
    samples=physical[np.ix_(index,index)]
    cell=(np.floor((np.arange(1024)+.5)*28/1024)).astype(int)
    area=np.zeros((28,28),np.float64);count=np.zeros_like(area)
    yy,xx=np.meshgrid(cell,cell,indexing='ij')
    np.add.at(area,(yy.ravel(),xx.ravel()),valid.ravel())
    np.add.at(count,(yy.ravel(),xx.ravel()),1)
    area/=count
    return {'schema':'hanami-aggregate-height-lattice/v1','source_result_sha256':source_result_sha,
        'material_color_alpha_sha256':material_alpha_sha,'height_raw_sha256':hashlib.sha256(physical.tobytes()).hexdigest(),
        'period_m':.28,'source_alpha_pixel_coverage':float(valid.mean()),
        'maximum_original_height_m':float(physical.max()),'maximum_lattice_height_m':float(samples.max()),
        'height_m':samples.ravel().tolist(),'alpha_area':area.ravel().tolist(),
        'artificial_layer_order_subtracted':True,'native_render':False,'asset_authored':False},physical
