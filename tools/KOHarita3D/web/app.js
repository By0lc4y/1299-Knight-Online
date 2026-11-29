// Myko 3D harita editoru (tarayici tarafi). Oyun koordinati (X, Z) -> three.js (x = X, y = yukseklik, z = -Z)
import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';

const $ = (id) => document.getElementById(id);
const view = $('view');

const renderer = new THREE.WebGLRenderer({ antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
view.appendChild(renderer.domElement);
const scene = new THREE.Scene();
scene.background = new THREE.Color(0x6f8fb0);
scene.fog = new THREE.Fog(0x6f8fb0, 1500, 6000);
const camera = new THREE.PerspectiveCamera(55, 1, 1, 20000);
const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;
controls.maxPolarAngle = Math.PI * 0.49;
// Tekerlekle yaklasinca kamera hedef noktanin icine girip ters donmesin (aci aniden degisiyordu):
// en az 15 m mesafe. Kamera arazinin altina da inmesin (asagida animasyon dongusunde).
controls.minDistance = 15;
// Tekerlek yaklastirmasi yumusak: her tik mesafenin %8'i kadar, birkac karede yavasca (ani ziplama yok).
controls.enableZoom = false;
let zoomGoal = null;
renderer.domElement.addEventListener('wheel', (e) => {
  e.preventDefault();
  let d = e.deltaY;
  if (e.deltaMode === 1) d *= 33; else if (e.deltaMode === 2) d *= 400;
  const notch = Math.max(-3, Math.min(3, d / 100));
  const cur = zoomGoal ?? camera.position.distanceTo(controls.target);
  zoomGoal = Math.max(controls.minDistance, Math.min(controls.maxDistance, cur * Math.pow(1.08, notch)));
}, { passive: false });
function stepZoom() {
  if (zoomGoal === null) return;
  const off = camera.position.clone().sub(controls.target);
  const cur = off.length();
  const next = cur + (zoomGoal - cur) * 0.2;
  camera.position.copy(controls.target).addScaledVector(off.normalize(), next);
  if (Math.abs(zoomGoal - next) < 0.05) zoomGoal = null;
}
scene.add(new THREE.HemisphereLight(0xffffff, 0x445533, 0.9));
const sun = new THREE.DirectionalLight(0xffffff, 1.1);
sun.position.set(1, 2, 0.6);
scene.add(sun);

let size = 1024, n = 0, heights = null, terrain = null;
let rows = [], sel = null, nextNew = -1, addMode = false, dirty = false;
const names = { mobs: new Map(), npcs: new Map() };
const spawnGroup = new THREE.Group();
scene.add(spawnGroup);

function resize() {
  const w = view.clientWidth, h = view.clientHeight;
  renderer.setSize(w, h);
  camera.aspect = w / Math.max(1, h);
  camera.updateProjectionMatrix();
}
window.addEventListener('resize', resize);

function msg(t, ms = 2500) {
  const m = $('msg');
  m.textContent = t; m.style.display = 'block';
  clearTimeout(msg.t); msg.t = setTimeout(() => (m.style.display = 'none'), ms);
}

// Yukseklik: arazi orneklerinden ikili dogrusal
function heightAt(X, Z) {
  if (!heights || n < 2) return 0;
  const cell = size / (n - 1);
  let fx = Math.max(0, Math.min(n - 1.001, X / cell)), fz = Math.max(0, Math.min(n - 1.001, Z / cell));
  const ix = Math.floor(fx), iz = Math.floor(fz); fx -= ix; fz -= iz;
  const h = (x, z) => heights[x * n + z];
  return (h(ix, iz) * (1 - fx) + h(ix + 1, iz) * fx) * (1 - fz) + (h(ix, iz + 1) * (1 - fx) + h(ix + 1, iz + 1) * fx) * fz;
}

async function loadTerrain(zone) {
  if (terrain) { scene.remove(terrain); terrain.geometry.dispose(); terrain.material.dispose(); terrain = null; }
  const buf = await (await fetch('/api/terrain?zone=' + zone)).arrayBuffer();
  const dv = new DataView(buf);
  n = dv.getInt32(0, true);
  const sz = dv.getFloat32(4, true);
  heights = n > 0 ? new Float32Array(buf.slice(8, 8 + n * n * 4)) : null;
  size = sz > 0 ? sz : (rows.length ? Math.max(512, ...rows.map(r => Math.max(r.maxX, r.maxZ))) : 1024);
  const segs = n > 1 ? n - 1 : 1;
  const geo = new THREE.BufferGeometry();
  const vn = segs + 1, pos = new Float32Array(vn * vn * 3), uv = new Float32Array(vn * vn * 2), idx = [];
  for (let i = 0; i < vn; i++)
    for (let j = 0; j < vn; j++) {
      const X = (i / segs) * size, Z = (j / segs) * size, k = i * vn + j;
      pos[k * 3] = X; pos[k * 3 + 1] = heights ? heights[i * n + j] : 0; pos[k * 3 + 2] = -Z;
      uv[k * 2] = X / size; uv[k * 2 + 1] = Z / size;
    }
  for (let i = 0; i < segs; i++)
    for (let j = 0; j < segs; j++) {
      const a = i * vn + j, b = (i + 1) * vn + j, c = i * vn + j + 1, d = (i + 1) * vn + j + 1;
      idx.push(a, b, c, b, d, c);
    }
  geo.setIndex(idx);
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  geo.setAttribute('uv', new THREE.BufferAttribute(uv, 2));
  geo.computeVertexNormals();
  const mat = new THREE.MeshLambertMaterial({ color: 0x8a9a6a, side: THREE.DoubleSide });
  terrain = new THREE.Mesh(geo, mat);
  scene.add(terrain);
  const tex = await new Promise((res) => new THREE.TextureLoader().load('/api/minimap?zone=' + zone, res, undefined, () => res(null)));
  if (tex) { tex.colorSpace = THREE.SRGBColorSpace; tex.anisotropy = 4; mat.map = tex; mat.color.set(0xffffff); mat.needsUpdate = true; }
  const midH = heightAt(size / 2, size / 2);
  zoomGoal = null;
  controls.target.set(size / 2, midH, -size / 2);
  camera.position.set(size / 2, midH + size * 0.55, -size / 2 + size * 0.6);
  camera.far = size * 6; camera.updateProjectionMatrix();
  controls.maxDistance = size * 2.5;
  scene.fog.near = size * 0.9; scene.fog.far = size * 3;
  $('state').textContent = (n > 0 ? 'Arazi ' + Math.round(size) + ' m' : 'Arazi bulunamadi (duz zemin)') + (tex ? ', minimap var.' : ', minimap yok.');
}

function colorOf(r) {
  if (r.isNpc) return new THREE.Color(0x4aa8ff);
  const t = Math.max(0, Math.min(1, (r.lvl || 1) / 80));
  return new THREE.Color().setHSL(0.33 * (1 - t), 0.85, 0.5);
}

function labelSprite(text, color) {
  const c = document.createElement('canvas');
  const g = c.getContext('2d');
  g.font = 'bold 28px Segoe UI, sans-serif';
  const w = Math.ceil(g.measureText(text).width) + 20;
  c.width = w; c.height = 40;
  g.font = 'bold 28px Segoe UI, sans-serif';
  g.fillStyle = 'rgba(15,13,11,0.75)'; g.fillRect(0, 0, w, 40);
  g.fillStyle = color; g.fillText(text, 10, 30);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  const s = new THREE.Sprite(new THREE.SpriteMaterial({ map: tex, depthTest: false, transparent: true }));
  s.renderOrder = 10;
  s.userData.aspect = w / 40;
  return s;
}

function buildSpawn(r) {
  const g = new THREE.Group();
  g.userData.row = r;
  const w = Math.max(2, r.maxX - r.minX), d = Math.max(2, r.maxZ - r.minZ);
  const cx = (r.minX + r.maxX) / 2, cz = (r.minZ + r.maxZ) / 2;
  const y = heightAt(cx, cz);
  const col = colorOf(r);
  // alan: yari saydam kutu (secilince parlak)
  const box = new THREE.Mesh(new THREE.BoxGeometry(w, 6, d),
    new THREE.MeshBasicMaterial({ color: col, transparent: true, opacity: r === sel ? 0.45 : 0.22, depthWrite: false }));
  box.position.set(cx, y + 3, -cz);
  box.userData.row = r;
  g.add(box);
  const edges = new THREE.LineSegments(new THREE.EdgesGeometry(box.geometry), new THREE.LineBasicMaterial({ color: r === sel ? 0xffffff : col }));
  edges.position.copy(box.position);
  g.add(edges);
  // direk + etiket
  const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.6, 0.6, 18, 6), new THREE.MeshBasicMaterial({ color: col }));
  pole.position.set(cx, y + 9, -cz);
  pole.userData.row = r;
  g.add(pole);
  const lab = labelSprite((r.name || ('#' + r.npc)) + ' x' + r.num, r.isNpc ? '#8cc8ff' : '#ffe9a8');
  const ls = 6 + Math.min(size, 4096) / 220;
  lab.scale.set(ls * lab.userData.aspect, ls, 1);
  lab.position.set(cx, y + 18 + ls * 0.6, -cz);
  lab.userData.row = r;
  g.add(lab);
  return g;
}

function redraw() {
  for (const c of [...spawnGroup.children]) {
    spawnGroup.remove(c);
    c.traverse(o => { if (o.geometry) o.geometry.dispose(); if (o.material) { if (o.material.map) o.material.map.dispose(); o.material.dispose(); } });
  }
  for (const r of rows) spawnGroup.add(buildSpawn(r));
  fillList();
}

function listHeader(t) {
  const d = document.createElement('div');
  d.className = 'hdr'; d.textContent = t;
  $('list').appendChild(d);
}

// Tum haritalarda arama: bu haritada olmayanlar ve hicbir haritada olmayanlar listenin altina eklenir
let findTimer = 0, findSeq = 0;
function scheduleFind() {
  clearTimeout(findTimer);
  const q = $('filter').value.trim();
  if (q.length < 2) return;
  findTimer = setTimeout(async () => {
    const my = ++findSeq;
    let res;
    try { res = await (await fetch('/api/find?q=' + encodeURIComponent(q))).json(); } catch (e) { return; }
    if (my !== findSeq || res.hata) return;
    const others = res.hits.filter(h => h.zone !== loadZone.cur);
    if (others.length) {
      listHeader('Diger haritalarda (' + others.length + (res.more ? '+' : '') + ')');
      for (const h of others) {
        const d = document.createElement('div');
        d.className = 'far';
        d.textContent = h.zone + ' ' + h.zoneName + ' | ' + (h.isNpc ? '[NPC] ' : '') + h.name + ' x' + h.num;
        const sp = document.createElement('span'); sp.className = 'n'; sp.textContent = '  #' + h.npc + '  (' + h.x + ', ' + h.z + ')';
        d.appendChild(sp);
        d.onclick = () => goTo(h);
        $('list').appendChild(d);
      }
    }
    if (res.unplaced.length) {
      listHeader('Hicbir haritada yok (tikla = ekle)');
      for (const u of res.unplaced) {
        const d = document.createElement('div');
        d.textContent = (u.isNpc ? '[NPC] ' : '') + u.name;
        const sp = document.createElement('span'); sp.className = 'n'; sp.textContent = '  #' + u.id + (u.lvl ? '  sv ' + u.lvl : '');
        d.appendChild(sp);
        d.onclick = () => prepareAdd(u);
        $('list').appendChild(d);
      }
    }
    if (!others.length && !res.unplaced.length && !$('list').children.length) listHeader('Bulunamadi');
  }, 300);
}

async function goTo(h) {
  if (h.zone !== loadZone.cur) {
    $('zone').value = h.zone;
    await loadZone(h.zone);
    if (loadZone.cur !== h.zone) return; // kullanici vazgecti
  }
  let best = null, bd = 1e9;
  for (const r of rows) {
    if (r.npc !== h.npc) continue;
    const d = Math.abs((r.minX + r.maxX) / 2 - h.x) + Math.abs((r.minZ + r.maxZ) / 2 - h.z);
    if (d < bd) { bd = d; best = r; }
  }
  if (best) { select(best); focus(best); msg((best.name || '?') + ' secildi.'); }
}

function prepareAdd(u) {
  $('fKind').value = u.isNpc ? 'npc' : 'mob';
  fillDatalist();
  $('fNpc').value = u.id;
  showNpcName();
  sel = null;
  $('none').style.display = 'none'; $('edit').style.display = 'flex';
  $('selName').textContent = u.name + ' (yeni)';
  addMode = true; $('add').classList.add('on');
  msg(u.name + ': simdi haritada koymak istedigin yere tikla, sonra KAYDET.', 6000);
}

function fillList() {
  const f = $('filter').value.trim().toLowerCase();
  const list = $('list');
  list.innerHTML = '';
  rows.filter(r => !f || (r.name || '').toLowerCase().includes(f) || String(r.npc) === f)
    .sort((a, b) => (a.name || '').localeCompare(b.name || ''))
    .forEach(r => {
      const d = document.createElement('div');
      d.innerHTML = '';
      d.textContent = (r.isNpc ? '[NPC] ' : '') + (r.name || '?') + ' x' + r.num;
      const sp = document.createElement('span'); sp.className = 'n'; sp.textContent = '  #' + r.npc + '  (' + Math.round((r.minX + r.maxX) / 2) + ', ' + Math.round((r.minZ + r.maxZ) / 2) + ')';
      d.appendChild(sp);
      if (r === sel) d.className = 'sel';
      d.onclick = () => { select(r); focus(r); };
      list.appendChild(d);
    });
  scheduleFind();
}

function focus(r) {
  const cx = (r.minX + r.maxX) / 2, cz = (r.minZ + r.maxZ) / 2, y = heightAt(cx, cz);
  const off = camera.position.clone().sub(controls.target);
  const dist = Math.max(80, Math.min(400, off.length()));
  off.setLength(dist);
  controls.target.set(cx, y, -cz);
  camera.position.copy(controls.target).add(off);
}

function select(r) {
  sel = r;
  $('none').style.display = r ? 'none' : 'block';
  $('edit').style.display = r ? 'flex' : 'none';
  if (r) {
    $('selName').textContent = (r.name || '?') + (r.lvl ? '  (sv ' + r.lvl + ')' : '');
    $('fKind').value = r.isNpc ? 'npc' : 'mob';
    $('fNpc').value = r.npc; $('fNum').value = r.num; $('fReg').value = r.reg;
    $('fW').value = r.maxX - r.minX; $('fD').value = r.maxZ - r.minZ;
    $('fX').value = Math.round((r.minX + r.maxX) / 2); $('fZ').value = Math.round((r.minZ + r.maxZ) / 2);
    showNpcName();
    showLook();
  }
  redraw();
}

// NPC gorunumu: baska bir NPC'nin gorunumunu (sPid) sec
let looks = null;
async function showLook() {
  const box = $('lookBox');
  if (!sel || !sel.isNpc) { box.style.display = 'none'; return; }
  if (!looks) { try { looks = await (await fetch('/api/looks')).json(); } catch (e) { looks = []; } }
  const me = looks.find((x) => x.sid === sel.npc);
  if (!me) { box.style.display = 'none'; return; }
  const s = $('fLook');
  s.innerHTML = '';
  const seen = new Set();
  for (const x of looks) {
    if (seen.has(x.pid)) continue;
    seen.add(x.pid);
    const o = document.createElement('option');
    o.value = x.pid; o.textContent = x.name + ' (' + x.pid + ')';
    s.appendChild(o);
  }
  s.value = me.pid;
  box.style.display = 'flex';
}
$('lookSet').onclick = async () => {
  if (!sel || !sel.isNpc) return;
  const pid = +$('fLook').value;
  const res = await (await fetch('/api/look', { method: 'POST', body: JSON.stringify({ sid: sel.npc, pid }) })).json();
  if (res && res.ok) {
    for (const x of looks) if (x.sid === sel.npc) x.pid = pid;
    msg('Gorunum degisti. Sunucuyu yeniden baslatinca oyunda gorunur.');
  } else msg('Degistirilemedi: ' + (res && res.hata ? res.hata : '?'));
};

function showNpcName() {
  const id = +$('fNpc').value, npc = $('fKind').value === 'npc';
  const x = (npc ? names.npcs : names.mobs).get(id);
  $('fNpcName').textContent = x ? x.name + (x.lvl ? ' (sv ' + x.lvl + ')' : '') : 'Bu numarada ' + (npc ? 'NPC' : 'mob') + ' yok';
  return x;
}

function fillDatalist() {
  const dl = $('names');
  dl.innerHTML = '';
  const npc = $('fKind').value === 'npc';
  for (const [id, x] of (npc ? names.npcs : names.mobs)) {
    const o = document.createElement('option');
    o.value = id; o.label = x.name + (x.lvl ? ' (sv ' + x.lvl + ')' : '');
    dl.appendChild(o);
  }
}

function markDirty() { dirty = true; $('save').textContent = 'KAYDET *'; }

function applyFields() {
  if (!sel) return;
  const npc = $('fKind').value === 'npc';
  const x = (npc ? names.npcs : names.mobs).get(+$('fNpc').value);
  if (x) { sel.npc = +$('fNpc').value; sel.isNpc = npc; sel.name = x.name; sel.lvl = x.lvl; }
  sel.num = Math.max(1, Math.min(255, +$('fNum').value || 1));
  sel.reg = Math.max(15, +$('fReg').value || 30);
  const w = Math.max(0, +$('fW').value || 0), d = Math.max(0, +$('fD').value || 0);
  const cx = +$('fX').value, cz = +$('fZ').value;
  sel.minX = Math.round(cx - w / 2); sel.maxX = sel.minX + Math.round(w);
  sel.minZ = Math.round(cz - d / 2); sel.maxZ = sel.minZ + Math.round(d);
  $('selName').textContent = (sel.name || '?') + (sel.lvl ? '  (sv ' + sel.lvl + ')' : '');
  markDirty();
  redraw();
}
for (const id of ['fNum', 'fReg', 'fW', 'fD', 'fX', 'fZ']) $(id).addEventListener('change', applyFields);
$('fNpc').addEventListener('input', showNpcName);
$('fNpc').addEventListener('change', applyFields);
$('fKind').addEventListener('change', () => { fillDatalist(); showNpcName(); applyFields(); });
$('filter').addEventListener('input', fillList);

$('del').onclick = () => {
  if (!sel) return;
  rows = rows.filter(r => r !== sel);
  select(null); markDirty();
};
$('dup').onclick = () => {
  if (!sel) return;
  const c = { ...sel, id: nextNew--, minX: sel.minX + 30, maxX: sel.maxX + 30 };
  rows.push(c); select(c); markDirty();
};
$('add').onclick = () => {
  addMode = !addMode;
  $('add').classList.toggle('on', addMode);
  if (addMode) msg('Haritada yeni dogma yerinin ortasina tikla.', 3500);
};

// ---- fare: secme, surukleme, ekleme ----
const ray = new THREE.Raycaster();
const mouse = new THREE.Vector2();
let drag = null;

function setMouse(e) {
  const r = renderer.domElement.getBoundingClientRect();
  mouse.x = ((e.clientX - r.left) / r.width) * 2 - 1;
  mouse.y = -((e.clientY - r.top) / r.height) * 2 + 1;
  ray.setFromCamera(mouse, camera);
}

function groundPoint() {
  if (terrain) {
    const hit = ray.intersectObject(terrain, false)[0];
    if (hit) return { X: hit.point.x, Z: -hit.point.z };
  }
  const p = new THREE.Vector3();
  if (ray.ray.intersectPlane(new THREE.Plane(new THREE.Vector3(0, 1, 0), 0), p)) return { X: p.x, Z: -p.z };
  return null;
}

renderer.domElement.addEventListener('pointerdown', (e) => {
  if (e.button !== 0) return;
  setMouse(e);
  if (addMode) {
    const g = groundPoint();
    if (!g) return;
    const npc = $('fKind').value === 'npc';
    const id = +$('fNpc').value;
    const x = (npc ? names.npcs : names.mobs).get(id);
    if (!x) { msg('Once sagda gecerli bir mob / NPC numarasi yaz.'); return; }
    const half = npc ? 0 : 10;
    const r = { id: nextNew--, npc: id, isNpc: npc, act: npc ? 100 : 1, name: x.name, lvl: x.lvl, num: npc ? 1 : 3, reg: 30,
      minX: Math.round(g.X - half), maxX: Math.round(g.X + half), minZ: Math.round(g.Z - half), maxZ: Math.round(g.Z + half) };
    rows.push(r);
    addMode = false; $('add').classList.remove('on');
    select(r); markDirty();
    return;
  }
  const hits = ray.intersectObjects(spawnGroup.children, true).filter(h => h.object.userData.row);
  if (hits.length) {
    const r = hits[0].object.userData.row;
    if (r !== sel) select(r);
    const g = groundPoint();
    if (g) { drag = { r, ox: g.X, oz: g.Z, minX: r.minX, maxX: r.maxX, minZ: r.minZ, maxZ: r.maxZ, moved: false }; controls.enabled = false; }
  }
});
renderer.domElement.addEventListener('pointermove', (e) => {
  if (!drag) return;
  setMouse(e);
  const g = groundPoint();
  if (!g) return;
  const dx = Math.round(g.X - drag.ox), dz = Math.round(g.Z - drag.oz);
  if (!drag.moved && Math.abs(dx) + Math.abs(dz) < 2) return;
  drag.moved = true;
  const r = drag.r;
  r.minX = drag.minX + dx; r.maxX = drag.maxX + dx; r.minZ = drag.minZ + dz; r.maxZ = drag.maxZ + dz;
  $('fX').value = Math.round((r.minX + r.maxX) / 2); $('fZ').value = Math.round((r.minZ + r.maxZ) / 2);
  redraw();
});
window.addEventListener('pointerup', () => {
  if (drag) { if (drag.moved) markDirty(); drag = null; controls.enabled = true; }
});

// ---- veri ----
async function loadZone(zone) {
  if (dirty && !confirm('Kaydedilmemis degisiklikler kaybolacak. Devam?')) { $('zone').value = loadZone.cur; return; }
  loadZone.cur = zone;
  dirty = false; $('save').textContent = 'KAYDET';
  sel = null; select(null);
  $('state').textContent = 'Yukleniyor...';
  const sp = await (await fetch('/api/spawns?zone=' + zone)).json();
  if (sp.hata) { $('state').textContent = 'Hata: ' + sp.hata; return; }
  rows = sp.rows;
  await loadTerrain(zone);
  redraw();
  $('state').textContent += ' ' + rows.length + ' dogma yeri.';
}

$('zone').addEventListener('change', () => loadZone(+$('zone').value));
$('save').onclick = async () => {
  const body = JSON.stringify(rows.map(r => ({ id: r.id, npc: r.npc, isNpc: r.isNpc, num: r.num, reg: r.reg, minX: r.minX, minZ: r.minZ, maxX: r.maxX, maxZ: r.maxZ })));
  const res = await (await fetch('/api/save?zone=' + loadZone.cur, { method: 'POST', body })).json();
  if (res.hata) { alert('Kaydedilmedi: ' + res.hata); return; }
  dirty = false;
  msg('Kaydedildi (' + res.count + ' dogma yeri)' + (res.backup ? ', orijinal yedeklendi' : '') + '. AI sunucusunu yeniden baslat.', 5000);
  await loadZone(loadZone.cur);
};
$('restore').onclick = async () => {
  if (!confirm('Bu haritanin dogma yerleri editorle ilk kayittan onceki haline donsun mu?')) return;
  const res = await (await fetch('/api/restore?zone=' + loadZone.cur, { method: 'POST' })).json();
  if (res.hata) { alert(res.hata); return; }
  dirty = false;
  await loadZone(loadZone.cur);
  msg('Orijinale dondu.');
};
window.addEventListener('beforeunload', (e) => { if (dirty) { e.preventDefault(); e.returnValue = ''; } });

async function init() {
  resize();
  const nm = await (await fetch('/api/names')).json();
  for (const x of nm.mobs) names.mobs.set(x.id, x);
  for (const x of nm.npcs) names.npcs.set(x.id, x);
  fillDatalist();
  const zones = await (await fetch('/api/zones')).json();
  const zs = $('zone');
  for (const z of zones) { const o = document.createElement('option'); o.value = z.zone; o.textContent = z.zone + '  ' + z.name; zs.appendChild(o); }
  const want = new URLSearchParams(location.search).get('zone');
  if (want) zs.value = want;
  if (zones.length) await loadZone(+zs.value);
}

// Uzaktaki yazilar gizlenir (kalabalik olmasin); secili olan hep gorunur
const tmpV = new THREE.Vector3();
renderer.setAnimationLoop(() => {
  stepZoom();
  controls.update();
  // Kamera araziye gomulmesin: zeminin en az 5 m ustunde kalsin
  const gy = heightAt(camera.position.x, -camera.position.z) + 5;
  if (camera.position.y < gy) camera.position.y = gy;
  const far = Math.max(160, camera.position.distanceTo(controls.target) * 1.1);
  for (const g of spawnGroup.children)
    for (const o of g.children)
      if (o.isSprite) o.visible = o.userData.row === sel || o.getWorldPosition(tmpV).distanceTo(camera.position) < far;
  renderer.render(scene, camera);
});
init().catch(e => { $('state').textContent = 'Hata: ' + e.message; });
