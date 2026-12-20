"use strict";
// Isolate paper onset from geometry and illumination. Synthetic position
// pairs use unit scale, full soil support and equal base pigment.
function tint(revision,root,nz){
    if(revision!==0 && revision!==6501)throw Error("unknown treatment");
    return revision===6501 && root ? 0 : nz;
}
function check(){
    const ease=(a,b,x)=>{const t=Math.max(0,Math.min(1,(x-a)/(b-a)));return t*t*(3-2*t);};
    const clip=x=>Math.min(.16,Math.max(-.16,x));
    const code=x=>Math.round(255*Math.fround(x));
    const bark=[.132,.086,.060],delta=[.326,.310,.258];
    const panels={};
    for(const [profile,h] of Object.entries({
        flat:()=>0, matching:(x,y)=>.24*x+.32*y,
        downhill:(x,y)=>-.24*x-.32*y, fold:(x,y)=>.40*Math.abs(x)-.28*y})){
        let pairs=0,changes=0,highest=0,leak=0,rawSignal=0,above=0,aboveChanged=0;
        for(const z of [.01,.08,.15,.19,.235,.31,.38,.43,.56])for(let j=0;j<32;j++){
            const a=2*Math.PI*j/32;
            const x=.04+.24*Math.cos(a),y=-.02+.24*Math.sin(a);
            const old=ease(.10,1.53,z),lift=clip(-h(x,y));
            const step=(ease(.10,1.53,z+lift)-old)*(1-ease(.19,.55,z));
            for(const nz of [-1,-.75,-.33,.33,.75,1]){
                let altered=false;
                for(let c=0;c<3;c++){
                    const paint=(baseN,shiftN)=>Math.fround((bark[c]+delta[c]*old)*(.94+.09*baseN))
                        +delta[c]*step*(.94+.09*shiftN);
                    // Independently evaluate the lift from A65's neutral basal colour.
                    const pivot=Math.fround(.94*(bark[c]+delta[c]*old))+.94*delta[c]*step;
                    const unpaired=paint(0,nz),joined=paint(0,tint(6501,true,nz));
                    const raw=paint(nz,nz);
                    if(paint(nz,tint(0,true,nz))!==raw || paint(nz,tint(6501,false,nz))!==raw)
                        throw Error("A63 or shaft changed");
                    rawSignal=Math.max(rawSignal,Math.abs(code(raw)-code(pivot)));
                    highest=Math.max(highest,255*Math.abs(unpaired-pivot));
                    altered=altered||code(unpaired)!==code(pivot);
                    if(code(joined)!==code(pivot))leak++;
                }
                if(altered)changes++;
                if(z>h(x,y)){
                    above++;
                    if(altered)aboveChanged++;
                }
                pairs++;
            }
        }
        if(leak || !rawSignal || (profile==="flat")!==(!changes))throw Error(profile);
        panels[profile]={pairs,changes,above,aboveChanged,highest,leak,rawSignal};
    }
    return panels;
}
if(typeof require!=="undefined" && require.main===module)console.log(JSON.stringify(check()));
