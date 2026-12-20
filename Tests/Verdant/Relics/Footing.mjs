// node Tests/Verdant/Relics/Footing.mjs path/to/two-visits.log
// Running without a path exercises synthetic evidence controls only.
import {readFileSync} from 'node:fs';
function verify(source){
    const ok=x=>{if(!x)throw Error('unverified Wildwood body sequence')};
    let visits=0,foot=0n,active=0n,previous=0n;
    for(const row of source.split(/\r?\n/)){
        const kind=row.match(/\bWOODLAND_(FOOTING|BODY|RETIRE)\b/)?.[1];
        if(!kind)continue;
        const field=Object.create(null);
        for(const [,k,v] of row.matchAll(/\b(\w+)=([^\s]+)/g)){
            ok(!(k in field));field[k]=v;
        }
        const equal=t=>Object.entries(t).every(([k,v])=>field[k]===String(v));
        const id=k=>{ok(/^[1-9]\d*$/.test(field[k]));return BigInt(field[k])};
        const ticket=id('generation');
        if(kind==='FOOTING'){
            ok(!active && !foot && ticket>previous && equal({ok:1,event:0,tier:-1,part:-1,logs:6,
                arches:3,sheets:24,rails:378,datums:66,pads:144,air:18,stops:66,walls:110}));
            ok(+field.min>=1.2 && +field.max<=4.8 && +field.min<=+field.max);
            foot=ticket;
        }else if(kind==='BODY'){
            const start=id('source');
            ok(foot===ticket && start>previous && start<ticket &&
                equal({installed:1,version:3303,stamp:'935b84b7db428fe9'}));
            active=ticket;foot=0n;++visits;
        }else{
            ok(active===ticket && equal({requested:1,empty:1}));
            previous=ticket;active=0n;
        }
    }
    ok(!foot && visits===2);
}
function controls(report){
    const one=(s,t)=>'WOODLAND_FOOTING ok=1 generation='+t+
        ' event=0 tier=-1 part=-1 logs=6 arches=3 sheets=24 rails=378 datums=66 pads=144 air=18 stops=66 walls=110 min=1.20 max=4.80\n'+
        'WOODLAND_BODY installed=1 version=3303 source='+s+' generation='+t+' stamp=935b84b7db428fe9\n';
    const first=one(1,2),retire='WOODLAND_RETIRE generation=2 requested=1 empty=1\n';
    const both=first+retire+one('9007199254740992','9007199254740993');
    verify(both);
    const bad=[first,both.replace(retire,''),both.replace('requested=1','requested=0'),
        both.replace('source=1','source=2'),both.replace('ok=1','ok=1 ok=1'),
        both.replace('generation=2','generation=3'),both.replace('installed=1','installed=0'),
        both.replace('rails=378','rails=377'),both.replace('pads=144','pads=143'),
        both.replace('min=1.20','min=1.19'),both.replace('version=3303','version=3302'),
        both.replace('fe9','fe8'),first+retire+first];
    for(const s of bad){
        let rejected=false;try{verify(s)}catch{rejected=true}
        if(!rejected)throw Error('bad control accepted');
    }
    report({synthetic:true,rejected:bad.length});
}
if(process.argv[2]){
    verify(readFileSync(process.argv[2],'utf8'));
    console.log('Two signed footing and registration records, intervening retire request. Check movement and Wilds separately.');
}else controls(console.log);
