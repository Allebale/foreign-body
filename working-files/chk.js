const R='/home/claude/allebale/sms-launcher-extended-world-editor/';const w=require(R+'src/world'),st=require(R+'src/world-stage'),fs=require('fs');const sb=require(R+'src/scene-bin');const {node:n,u32}=require(R+'test/world-fixture');
const tree=sb.parse(n('GroupObj','root',Buffer.alloc(0),[n('IdxGroup','マップグループ',u32(1),[])]));
for(const f of process.argv.slice(2)){const d=JSON.parse(fs.readFileSync(f));const sc=new Set([d.base]);JSON.stringify(d,(k,v)=>{if(v&&v.scene)sc.add(v.scene);if(v&&v.base)sc.add(v.base);return v});
 const lib={sceneTree:()=>tree,scenes:()=>[...sc],files:()=>new Map()};
 const c=w.cleanProject(d,[...sc]);console.log(f,'models',(c.models||[]).length,'/',d.models.length,'pieces',c.pieces.length,'/',d.pieces.length,'added',c.added.length,'/',d.added.length,(c.requires||[]).map(r=>r.id+r.version).join(' '),'picture',!!c.picture,'fly',JSON.stringify(c.flyIn),'names',c.added.filter(a=>a.name).map(a=>a.name).join('|').slice(0,100));
 console.log('separate',st.separateModels(lib,c).map(s=>s.model.label));
 for(const [k,g] of [['separate files',()=>st.buildSeparate(lib,c,w.SURFACES).map(s=>s.model.label+' ground '+s.groundCorners+' '+JSON.stringify(s.stats))],['ground',()=>{const b=st.buildGround(lib,c,w.SURFACES,null);return b&&b.readUInt32BE(0)}],['map',()=>{const s={};const b=st.buildMap(lib,c,{stats:s});return [b&&b.length,s]}]])try{console.log(k,g())}catch(e){console.log(k,'ERR',e.stack.split('\n').slice(0,4).join(' '))}
}
