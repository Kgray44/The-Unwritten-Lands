"""Pure exact V6 water material source patch. No author, file copy or renderer execution."""
from hashlib import sha256
from StudioInlandWaterPixelFootprint import DERIVATIVE_PACKAGE as V6_PACKAGE
from StudioInlandWaterV2 import once
V6_ASSET_SHA="ccb8152742865e187bc1801f8af060c436175a8cf8892251ff07d236af7e955d"
V6_CODE_SHA="422b311eba5d1b1f25b80e6e4d47572717167ccb3db00192d6e44505550db052"
DERIVATIVE_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction"
REQUIRED_INPUTS=("StudioWaveActionBefore","StudioWaveActionAfter","StudioWaveActionGrid","StudioWaveActionPhase","StudioWaveActionValid")
OLD="""slope+=studioNormalize*studioSpectrumSlope;
studioUnresolvedVariance*=studioNormalize*studioNormalize;"""
NEW=r"""// Original V6 remains exact on disabled or outside-domain pixels. Action
// replaces (never adds to) the V6 optical ripple slope and residual variance.
float2 studioActionSlope=studioNormalize*studioSpectrumSlope;
float studioActionResidual=studioUnresolvedVariance*studioNormalize*studioNormalize;
if(StudioWaveActionValid>.5 && StudioWaveActionGrid.z==2. && StudioWaveActionGrid.w==11.)
{
    float2 waveU=(p-StudioWaveActionGrid.xy)/StudioWaveActionGrid.z;
    if(all(waveU>=0.)&&all(waveU<11.))
    {
        // The CPU wet-cell geometry is authoritative; no action spectrum on
        // dry cells, no cross-shore bilinear sampler bleed.
        studioActionSlope=0.;studioActionResidual=0.;
        int2 waveC=int2(floor(waveU));
        float2 waveD=waveU-float2(waveC)-.5;
        int2 waveDir=int2(waveD.x>=0.?1:-1,waveD.y>=0.?1:-1);
        float2 waveF=abs(waveD);
        int2 waveCells[4]={waveC,waveC+int2(waveDir.x,0),waveC+int2(0,waveDir.y),waveC+waveDir};
        float3 waveMeta[4];
        [unroll] for(int waveCell=0;waveCell<4;++waveCell)
        {
            int2 cc=waveCells[waveCell];
            bool inside=all(cc>=0)&&all(cc<11);
            cc=clamp(cc,int2(0,0),int2(10,10));
            waveMeta[waveCell]=inside?StudioWaveActionBefore.Load(int3(cc.x*11,cc.y,0)).rgb:float3(0,0,0);
        }
        bool ex=waveMeta[0].r>.5&&waveMeta[1].r>.5&&(waveDir.x>0?waveMeta[0].g:waveMeta[1].g)>.5;
        bool ey=waveMeta[0].r>.5&&waveMeta[2].r>.5&&(waveDir.y>0?waveMeta[0].b:waveMeta[2].b)>.5;
        bool diag=ex&&ey&&waveMeta[3].r>.5&&(waveDir.y>0?waveMeta[1].b:waveMeta[3].b)>.5&&(waveDir.x>0?waveMeta[2].g:waveMeta[3].g)>.5;
        float4 weight=float4((1.-waveF.x)*(1.-waveF.y),ex?waveF.x*(1.-waveF.y):0.,ey?(1.-waveF.x)*waveF.y:0.,diag?waveF.x*waveF.y:0.);
        if(waveMeta[0].r>.5)
        {
            weight/=dot(weight,float4(1,1,1,1));
            float blend=StudioWaveActionPhase.x;
            float phaseSeconds=StudioWaveActionPhase.y;
            float wavelengths[5]={.078,.155,.29,.46,.68};
            // Ten RGBA texels per cell. Blend squared peak slopes (variance),
            // not amplitudes. No second wind gain/fetch normalization.
            [loop] for(int group=0;group<10;++group)
            {
                float4 variance=0.;
                [unroll] for(int c=0;c<4;++c)
                {
                    if(weight[c]>0.)
                    {
                        int2 cc=waveCells[c];
                        int3 texel=int3(cc.x*11+1+group,cc.y,0);
                        float4 aa=StudioWaveActionBefore.Load(texel);
                        float4 bb=StudioWaveActionAfter.Load(texel);
                        variance+=weight[c]*lerp(aa*aa,bb*bb,blend);
                    }
                }
                [unroll] for(int lane=0;lane<4;++lane)
                {
                    int bin=group*4+lane;
                    float angle=6.283185307179586*(float(bin%8)+.5)/8.;
                    float2 dir=float2(cos(angle),sin(angle));
                    float lambda=wavelengths[bin/8];
                    float k=6.283185307179586/lambda;
                    float omega=sqrt(9.80665*k+(.072/998.)*k*k*k);
                    float2 cycles=abs(float2(dot(studioPixelDx,dir),dot(studioPixelDy,dir)))/lambda;
                    float2 arg=3.141592653589793*min(1.,cycles);
                    float2 carrier=float2(arg.x<1.e-8?1.:saturate(sin(arg.x)/arg.x),arg.y<1.e-8?1.:saturate(sin(arg.y)/arg.y))*(1.-smoothstep(.5,1.,cycles));
                    float transfer=carrier.x*carrier.y;
                    float phase=k*dot(p,dir)-omega*phaseSeconds+6.283185307179586*frac(float(bin+1)*.6180339887498949);
                    studioActionSlope+=dir*(sqrt(max(0.,variance[lane]))*transfer*cos(phase));
                    studioActionResidual+=.5*variance[lane]*(1.-transfer*transfer);
                }
            }
        }
    }
}
slope+=studioActionSlope;
studioUnresolvedVariance=studioActionResidual;"""
def patch(v6_code):
    if sha256(v6_code.encode()).hexdigest()!=V6_CODE_SHA:raise ValueError("Exact actual V6 code required")
    return once(v6_code,OLD,NEW)
