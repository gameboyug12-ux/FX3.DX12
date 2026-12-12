const vscode = acquireVsCodeApi();
let scene = null;
let selectedId = null;
const byId = id => document.getElementById(id);
const newId = () => (typeof crypto !== 'undefined' && crypto.randomUUID) ? crypto.randomUUID() :
  'fx3-' + Date.now().toString(16) + '-' + Math.random().toString(16).slice(2);

function selected() { return scene && scene.objects.find(o => o.id === selectedId); }
function render() {
  const list = byId('objects'); list.replaceChildren();
  if (!scene || !Array.isArray(scene.objects)) { byId('status').textContent = 'Invalid FX3 scene'; return; }
  if (!selected() && scene.objects.length) selectedId = scene.objects[0].id;
  scene.objects.forEach(obj => {
    const button = document.createElement('button');
    button.className = 'item' + (obj.id === selectedId ? ' active' : '');
    button.textContent = (obj.name || 'Object') + '  ·  ' + (obj.kind || 'Unknown');
    button.onclick = () => { selectedId = obj.id; render(); };
    list.appendChild(button);
  });
  const obj = selected();
  ['name','kind','position','rotation','scale'].forEach(key => byId(key).disabled = !obj);
  byId('duplicate').disabled = !obj; byId('delete').disabled = !obj;
  if (!obj) { byId('status').textContent = 'No objects in scene'; return; }
  byId('name').value = obj.name || '';
  byId('kind').value = obj.kind || 'Empty';
  ['position','rotation','scale'].forEach(key => {
    const host = byId(key); host.replaceChildren();
    ['X','Y','Z'].forEach((axis,i) => {
      const input = document.createElement('input');
      input.type = 'number'; input.step = '0.01'; input.setAttribute('aria-label',key+' '+axis);
      input.value = Number((obj[key] || [0,0,0])[i] ?? 0);
      input.addEventListener('change', () => {
        const vec = (obj[key] || [0,0,0]).slice(); vec[i] = Number(input.value);
        obj[key] = vec; commit();
      });
      host.appendChild(input);
    });
  });
  byId('status').textContent = scene.objects.length + ' object(s) · auto-save';
}
function commit() {
  if (!scene) return;
  byId('status').textContent = 'Saving…';
  vscode.postMessage({type:'replaceScene',scene});
}
byId('name').addEventListener('change', () => { const o=selected(); if(o){o.name=byId('name').value.trim()||'Object';render();commit();} });
byId('kind').addEventListener('change', () => {
  const o=selected(); if(!o)return;
  o.kind=byId('kind').value;
  if(o.kind==='StaticMesh' && !(o.components||[]).some(c=>c.kind==='StaticMeshRenderer'))
    o.components=[...(o.components||[]),{kind:'StaticMeshRenderer',enabled:true,properties:{mesh:o.mesh||''}}];
  render();commit();
});
byId('add').onclick = () => {
  const kind=byId('newType').value, name=kind==='StaticMesh'?'Cube':kind;
  const obj={id:newId(),name,kind,parent_id:null,visible:true,locked:false,position:[0,0,0],rotation:[0,0,0],scale:[1,1,1],mesh:'',material:{base_color:'#8aa4c8',metallic:0,roughness:0.55,texture:''},components:[{kind:'Transform',enabled:true,properties:{}}]};
  if(kind==='StaticMesh')obj.components.push({kind:'StaticMeshRenderer',enabled:true,properties:{mesh:''}});
  if(['Camera','DirectionalLight','PointLight','SpotLight'].includes(kind))obj.components.push({kind,enabled:true,properties:{}});
  scene.objects.push(obj);selectedId=obj.id;render();commit();
};
byId('duplicate').onclick=()=>{const o=selected();if(!o)return;const copy=JSON.parse(JSON.stringify(o));copy.id=newId();copy.name=(o.name||'Object')+' Copy';scene.objects.push(copy);selectedId=copy.id;render();commit();};
byId('delete').onclick=()=>{
  const o=selected();if(!o)return;
  const doomed=new Set([o.id]);let changed=true;
  while(changed){changed=false;scene.objects.forEach(x=>{if(x.parent_id&&doomed.has(x.parent_id)&&!doomed.has(x.id)){doomed.add(x.id);changed=true;}});}
  scene.objects=scene.objects.filter(x=>!doomed.has(x.id));selectedId=scene.objects.length?scene.objects[0].id:null;render();commit();
};
window.addEventListener('message',event=>{
  const m=event.data;
  if(m.type==='scene'){scene=m.scene;render();}
  if(m.type==='saved')byId('status').textContent='Saved · '+scene.objects.length+' object(s)';
  if(m.type==='invalid'||m.type==='error')byId('status').textContent=m.message||'Scene error';
});
vscode.postMessage({type:'ready'});