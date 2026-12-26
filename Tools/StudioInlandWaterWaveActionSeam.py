"""Source-only opt-in spatial transition of the exact actual wave-action master.
A distinct derivative; no simulation/asset/geometry writes or calibration claim.
"""
from hashlib import sha256
from math import floor
ACTION_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction"
def once(source,old,new):
    if source.count(old)!=1:raise ValueError("Exact one HLSL replacement required")
    return source.replace(old,new,1)
ACTION_ASSET_SHA="281f250c6a42bfb749e84f5fb2010c16c2dbe9f57e7afcc80834eee674e0b668"
ACTION_CODE_SHA="f0212fcc08365c1440a468532bd3f3739dd1f7d7b0b69925f52d55773641a1bb"
DERIVATIVE_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveActionSeam"
OUTER_CELLS=2.  # 4m at the actual 2m atlas cell; not a measured chemistry/force.
SHORE_CELLS=.5 # 1m, wholly inside selected cell, no dry connectivity bleed.
def smooth(x):
    x=max(0.,min(1.,x));return x*x*(3.-2.*x)
def blend_weight(u,wet,connected):
    """CPU reference to exact spatial gate; connected=(west,east,south,north)."""
    x,y=u
    if not wet or not (0<=x<11 and 0<=y<11):return 0.
    dx,dy=x-floor(x),y-floor(y)
    outer=smooth(min(x,y,11-x,11-y)/OUTER_CELLS)
    blocked=[v for v,c in zip((dx,1-dx,dy,1-dy),connected) if not c]
    shore=smooth(min(blocked)/SHORE_CELLS) if blocked else 1.
    return outer*shore
OLD_RESET="studioActionSlope=0.;studioActionResidual=0.;"
NEW_RESET="""// Retain exact original V6 until a wet, connected action pixel is proven.
        float2 studioAtlasSlope=0.;
        float studioAtlasResidual=0.;"""
OLD_ACCUM="studioActionSlope+=dir*(sqrt(max(0.,variance[lane]))*transfer*cos(phase));\n                    studioActionResidual+=.5*variance[lane]*(1.-transfer*transfer);"
NEW_ACCUM="studioAtlasSlope+=dir*(sqrt(max(0.,variance[lane]))*transfer*cos(phase));\n                    studioAtlasResidual+=.5*variance[lane]*(1.-transfer*transfer);"
OLD_TAIL="""            }
        }
    }
}
slope+=studioActionSlope;"""
NEW_TAIL=r"""            }
            // The finite research atlas is not a material boundary. Blend
            // continuously back to the established V6 signal over 4m at its
            // perimeter; a disconnected wet face tapers over 1m on its own
            // side only. Neither source receives a second wind gain.
            float2 edgeDistance=min(waveU,11.-waveU);
            float outerConfidence=smoothstep(0.,2.,min(edgeDistance.x,edgeDistance.y));
            float2 localFace=frac(waveU);
            float3 westMeta=float3(0,0,0),eastMeta=float3(0,0,0),southMeta=float3(0,0,0),northMeta=float3(0,0,0);
            if(waveC.x>0)westMeta=StudioWaveActionBefore.Load(int3((waveC.x-1)*11,waveC.y,0)).rgb;
            if(waveC.x<10)eastMeta=StudioWaveActionBefore.Load(int3((waveC.x+1)*11,waveC.y,0)).rgb;
            if(waveC.y>0)southMeta=StudioWaveActionBefore.Load(int3(waveC.x*11,waveC.y-1,0)).rgb;
            if(waveC.y<10)northMeta=StudioWaveActionBefore.Load(int3(waveC.x*11,waveC.y+1,0)).rgb;
            bool westConnected=westMeta.r>.5&&westMeta.g>.5;
            bool eastConnected=eastMeta.r>.5&&waveMeta[0].g>.5;
            bool southConnected=southMeta.r>.5&&southMeta.b>.5;
            bool northConnected=northMeta.r>.5&&waveMeta[0].b>.5;
            float faceDistance=1.;
            if(!westConnected)faceDistance=min(faceDistance,localFace.x);
            if(!eastConnected)faceDistance=min(faceDistance,1.-localFace.x);
            if(!southConnected)faceDistance=min(faceDistance,localFace.y);
            if(!northConnected)faceDistance=min(faceDistance,1.-localFace.y);
            float spatialConfidence=outerConfidence*smoothstep(0.,.5,faceDistance);
            studioActionSlope=lerp(studioActionSlope,studioAtlasSlope,spatialConfidence);
            studioActionResidual=lerp(studioActionResidual,studioAtlasResidual,spatialConfidence);
        }
    }
}
slope+=studioActionSlope;"""
def patch(action_code):
    if sha256(action_code.encode()).hexdigest()!=ACTION_CODE_SHA:raise ValueError("Exact actual action HLSL required")
    return patch_fragment(action_code)
def patch_fragment(code):
    return once(once(once(code,OLD_RESET,NEW_RESET),OLD_ACCUM,NEW_ACCUM),OLD_TAIL,NEW_TAIL)
