// Zeichnet hardware/platine.json Schritt für Schritt. Daten kommen aus platine-daten.js.
if (window.PLATINE) {
const B = window.PLATINE, $ = s => document.querySelector(s), P = 22, M = 40;
const store = { get() { try { return JSON.parse(localStorage.getItem('gl-board')) || {} } catch { return {} } }, set(v) { try { localStorage.setItem('gl-board', JSON.stringify(v)) } catch {} } };
const done = store.get(), dark = { schwarz: '#2b2b2e', rot: '#e5352b', orange: '#f28c00', gelb: '#e8c400', 'weiß': '#fff', blau: '#1c7ed6' };
const W = B.board.holes, H = B.board.strips, net = Object.fromEntries(B.nets.map(n => [n.id, n]));
let step = 0, cu = false, gap = 0;
const X = h => M + (cu ? W + 1 - h : h) * P, Y = s => M + s * P;
const tx = (x, y, t, o = '') => `<text x="${x}" y="${y}" text-anchor="middle" dominant-baseline="central" ${o}>${t}</text>`;
const short = { ESP32: 'ESP32-S3', J_IN: 'Eingang', D1: '1N5819', D2: 'P6KE24A', C1: 'Elko', U1: 'Traco', JP1: 'Brücke 5 V', R1: '100 k', R2: '22 k', D3: 'BAT43', C2: '100 nF', J_CAN: '', M_CAN: 'CAN-Modul', J_MPU: 'GY-521', J_SD: 'microSD', J_SDP: '' };

// Baufortschritt: Buchsen (Schritt 8) sind etwas anderes als das eingesteckte Modul (Schritt 12 und 14)
const socket = { ESP32: 8, J_MPU: 8 }, body = { ESP32: 12, J_MPU: 14 };
const first = id => B.buildSteps.find(s => s.step > 1 && s.parts.includes(id))?.step ?? 99;
const shiftedPins = c => c.pins.map(p => p.row === 'J3' ? { ...p, hole: B.rowSpacingVariants[gap].j3Hole } : p);

const small = ['diode', 'resistor', 'capacitor'];
function part(c, n) {
  const pins = shiftedPins(c), b = { ...c.body }; if (c.id === 'ESP32') b.holeTo += gap;
  const x1 = Math.min(X(b.holeFrom), X(b.holeTo)), w = Math.abs(X(b.holeTo) - X(b.holeFrom)), y1 = Y(b.stripFrom), h = Y(b.stripTo) - y1, cx = x1 + w / 2, cy = y1 + h / 2;
  const lay = n === 1, sock = socket[c.id], full = body[c.id] ? (lay || n >= body[c.id]) : true;
  let s = '', t = '';
  const box = (f, o = '') => `<rect x="${x1}" y="${y1}" width="${w}" height="${h}" fill="${f}" ${o}/>`;
  if (small.includes(c.kind)) s += `<path d="M${X(pins[0].hole)} ${Y(pins[0].strip)}L${cx} ${cy}L${X(pins[1].hole)} ${Y(pins[1].strip)}" stroke="#a9abb0" stroke-width="3" fill="none"/>`;
  if (c.kind === 'diode') { const k = pins.find(p => p.name === 'K'), up = Y(k.strip) < cy; s += box('#1d1d1f', 'rx="3"') + `<rect x="${x1}" y="${up ? y1 + 5 : y1 + h - 12}" width="${w}" height="7" fill="#e4e5e8"/>`; }
  else if (c.kind === 'resistor') s += box('#3f86b8', 'rx="7"');
  else if (c.kind === 'capacitor') s += box('#c4812b', 'rx="7"');
  else if (c.kind === 'electrolytic') { s += `<circle cx="${cx}" cy="${cy}" r="${w / 2}" fill="#23365e"/><path d="M${cx + (cu ? -1 : 1) * w * .14} ${cy + w * .46}A${w / 2} ${w / 2} 0 0 ${cu ? 1 : 0} ${cx + (cu ? -1 : 1) * w * .48} ${cy + w * .1}Z" fill="#cfd4de"/>` + tx(cx, cy - 25, 'Elko', 'font-size="16" font-weight="600" fill="#fff"'); }
  else if (c.kind === 'converter') s += box('#1d1d1f', 'rx="3"') + tx(cx, y1 + 12, 'Traco', 'font-size="16" font-weight="600" fill="#fff"') + `<circle cx="${cu ? x1 + w - 9 : x1 + 9}" cy="${Y(7)}" r="4" fill="#fff"/>`;
  else if (c.kind === 'terminal') s += box('#2f7fd1', 'rx="3"') + tx(X(5), Y(1), '−', 'font-size="18" font-weight="700" fill="#fff"') + tx(X(5), Y(3), '+', 'font-size="18" font-weight="700" fill="#fff"');
  else if (c.kind === 'jumper') { s += box(n >= 11 && n !== 12 ? '#d7263d' : '#1d1d1f', 'rx="3"'); t += halo(X(b.holeFrom) - (cu ? -8 : 8), cy, '5 V', cu ? 'start' : 'end'); }
  else if (c.kind === 'parked-module') s += box('#1f4f97', 'rx="4"') + `<rect x="${x1}" y="${y1}" width="${w}" height="62" rx="3" fill="#2f7fd1"/>` + tx(cx, y1 + 24, 'CANH', 'font-size="15" font-weight="600" fill="#fff"') + tx(cx, y1 + 42, 'CANL', 'font-size="15" font-weight="600" fill="#fff"') + tx(cx, cy + 26, 'CAN-Modul', 'font-size="15" font-weight="600" fill="#fff"') + tx(cx, cy + 46, '„Auto“', 'font-size="15" font-weight="600" fill="#fff"');
  else if (c.kind === 'wires') s += box('none', 'rx="4" stroke="#1d1d1f" stroke-dasharray="3 3"');
  else if (c.kind === 'header') { s += box('#1d1d1f', 'rx="3"'); if (c.id === 'J_SD') t += halo(X(1.6), y1 - 14, 'microSD', cu ? 'end' : 'start'); }
  else if (c.kind === 'module') {
    for (const hole of new Set(pins.map(p => p.hole))) { const q = pins.filter(p => p.hole === hole); s += `<rect x="${X(hole) - 9}" y="${Y(q[0].strip) - 10}" width="18" height="${(q.length - 1) * P + 20}" rx="2" fill="#1d1d1f"/>`; }
    if (full) { s += box(c.id === 'ESP32' ? '#17181b' : '#1d5fa8', `rx="4" fill-opacity="${lay ? .8 : .72}"`) + (c.id === 'ESP32' ? tx(cx, Y(17), short[c.id], 'font-size="20" font-weight="600" fill="#fff"') : `<text transform="translate(${X(6.6)} ${cy}) rotate(-90)" text-anchor="middle" dominant-baseline="central" font-size="18" font-weight="600" fill="#fff">GY-521</text>`);
      if (c.id === 'ESP32') s += tx(cx, Y(13.2), 'Antenne', 'font-size="15" fill="#d6d6db"') + `<rect x="${cx - 62}" y="${Y(35.2)}" width="52" height="56" rx="6" fill="#dcdde0"/><rect x="${cx + 10}" y="${Y(35.2)}" width="52" height="56" rx="6" fill="#dcdde0"/>` + tx(cx, Y(34.3), 'USB', 'font-size="15" fill="#d6d6db"'); }
  }
  // Lötpunkte mit Beschriftung
  const side = (p, a) => { const l = p.row === 'J3' || (c.id === 'J_SD' || c.id === 'J_SDP' ? false : c.id === 'J_CAN' || c.id === 'J_MPU'); return (cu ? !l : l) ? -1 : 1; };
  for (const p of pins) {
    const col = p.net ? net[p.net].color : '#8f7a45';
    s += `<circle cx="${X(p.hole)}" cy="${Y(p.strip)}" r="${p.net ? 6.5 : 4}" fill="${col}" stroke="#fff" stroke-width="${p.net ? 1.6 : 0}"/>`;
    if (p.net && ['ESP32', 'J_MPU', 'J_CAN', 'J_SD', 'J_SDP'].includes(c.id) && !(c.id === 'J_MPU' && !full && n < 8)) {
      const d = side(p), onDark = full && c.kind === 'module';
      t += `<text x="${X(p.hole) + d * 13}" y="${Y(p.strip)}" text-anchor="${d < 0 ? 'end' : 'start'}" dominant-baseline="central" font-size="14" font-weight="600" fill="${onDark ? '#fff' : '#1d1d1f'}" ${onDark ? '' : 'stroke="#e8c79a" stroke-width="5" stroke-linejoin="round" paint-order="stroke"'}>${p.name.replace('GPIO', '').replace('CAN ', '').replace(/_\d$/, '')}</text>`;
    }
  }
  return [s, t];
}
const halo = (x, y, s, a = 'start', f = 16) => `<text x="${x}" y="${y}" text-anchor="${a}" dominant-baseline="central" font-size="${f}" font-weight="600" fill="#1d1d1f" stroke="#e8c79a" stroke-width="6" stroke-linejoin="round" paint-order="stroke">${s}</text>`;
// Namen der gerade neuen Kleinteile rechts daneben, mit Linie zum Teil. Dort ist bis zu den Buchsenleisten frei.
function callouts(cs) {
  let last = -99, s = '';
  for (const c of cs.map(c => ({ n: short[c.id], x: X((c.body.holeFrom + c.body.holeTo) / 2), y: Y((c.body.stripFrom + c.body.stripTo) / 2) })).sort((a, b) => a.y - b.y)) {
    const x = X(17), y = last = Math.max(c.y, last + 30);
    s += `<path d="M${c.x} ${c.y}L${X(16)} ${y}H${x}" fill="none" stroke="#fff" stroke-width="5"/><path d="M${c.x} ${c.y}L${X(16)} ${y}H${x}" fill="none" stroke="#0058b0" stroke-width="2"/><circle cx="${c.x}" cy="${c.y}" r="4" fill="#0058b0"/>` + halo(x + (cu ? -6 : 6), y, c.n, cu ? 'end' : 'start', 22);
  }
  return `<g class="new">${s}</g>`;
}

function draw() {
  const st = B.buildSteps[step], n = st.step, W2 = M * 2 + (W + 1) * P, H2 = M + (H + 3.4) * P, el = $('#f4');
  let s = `<rect x="${X(cu ? W + .6 : .4)}" y="${Y(.4)}" width="${(W + .2) * P}" height="${(H + .2) * P}" rx="4" fill="${cu ? '#c99b62' : '#dcb988'}"/>`;
  for (let r = 1; r <= H; r++) {
    s += `<rect x="${X(cu ? W + .4 : .6)}" y="${Y(r) - 8}" width="${(W - .2) * P}" height="16" fill="${cu ? '#c8703a' : '#cfa56e'}" fill-opacity="${cu ? 1 : .45}"/>`;
    for (let h = 1; h <= W; h++) s += `<circle cx="${X(h)}" cy="${Y(r)}" r="2.6" fill="#5b4122" fill-opacity=".75"/>`;
    if (r === 1 || r % 5 === 0) s += `<text class="lb s" x="${M - 2}" y="${Y(r)}" text-anchor="end" dominant-baseline="central" font-size="18">${r}</text>`;
  }
  for (let h = 1; h <= W; h++) if (h === 1 || h % 5 === 0) s += `<text class="lb s" x="${X(h)}" y="${M - 6}" text-anchor="middle" font-size="18">${h}</text>`;
  if (n >= 2) s += B.mountingHoles.map(m => `<circle cx="${X(m.hole)}" cy="${Y(m.strip)}" r="13.9" style="fill:var(--fig)" stroke="#5b4122"/>`).join('');
  if (n >= 3) s += `<g class="p ${n === 3 ? 'new' : cu ? '' : 'old'}">` + B.cuts.map(c => cu ? `<circle cx="${X(c.hole)}" cy="${Y(c.strip)}" r="10" fill="#c99b62"/><circle cx="${X(c.hole)}" cy="${Y(c.strip)}" r="3" fill="#5b4122"/>` : `<path d="M${X(c.hole) - 6} ${Y(c.strip) - 6}l12 12m0-12l-12 12" stroke="#b3261e" stroke-width="2.5"/>`).join('') + `</g>`;
  const cls = now => n === 1 ? '' : now ? 'new' : 'old';
  if (n >= 4) s += B.bridges.map(b => { const a = [X(b.from.hole), Y(b.from.strip)], z = [X(b.to.hole), Y(b.to.strip)]; return `<g class="p ${cls(n === 4)}"><path d="M${a}L${z}" stroke="#fff" stroke-width="8" stroke-linecap="round"/><path d="M${a}L${z}" stroke="${dark[b.color]}" stroke-width="5" stroke-linecap="round"/>${b.color === 'weiß' ? `<path d="M${a}L${z}" stroke="#77777d" stroke-width="1"/>` : ''}${n === 4 ? [a, z].map(q => `<circle cx="${q[0]}" cy="${q[1]}" r="5" fill="#d9dadd" stroke="#1d1d1f"/>`).join('') + `<circle cx="${(a[0] + z[0]) / 2}" cy="${(a[1] + z[1]) / 2}" r="12" fill="#fff" stroke="#1d1d1f"/>` + tx((a[0] + z[0]) / 2, (a[1] + z[1]) / 2, b.id.slice(1), 'font-size="15" font-weight="700" fill="#1d1d1f"') : ''}</g>`; }).join('');
  const comps = B.components.filter(c => n === 1 ? st.parts.includes(c.id) : (socket[c.id] ?? first(c.id)) <= n);
  comps.sort((a, b) => (a.kind === 'module') - (b.kind === 'module'));
  let names = '';
  for (const c of comps) { const [g, t] = part(c, n), now = st.parts.includes(c.id); s += `<g class="p ${cls(now)}">${now && n > 1 ? glow(c) : ''}${g}</g>`; names += t; }
  s += names + callouts(comps.filter(c => st.parts.includes(c.id) && small.includes(c.kind) && n > 1 && n < 8));
  el.setAttribute('viewBox', `0 0 ${W2} ${H2}`); el.innerHTML = s;
  $('#f4cap').textContent = cu ? 'Blick auf das Kupfer, über die lange Kante gewendet. Die Lochnummern laufen deshalb von rechts nach links.' : 'Blick auf die Bauteilseite. Streifen zählen nach unten, Löcher nach rechts, die Kupferstreifen laufen waagerecht unter der Platine. Rote Kreuze: Dort ist der Streifen unten getrennt.';
  document.querySelectorAll('#side button').forEach(b => b.setAttribute('aria-pressed', (b.dataset.s === 'cu') === cu));
}
function glow(c) { const b = { ...c.body }; if (c.id === 'ESP32') b.holeTo += gap; const x = Math.min(X(b.holeFrom), X(b.holeTo)); return `<rect class="glow" x="${x - 5}" y="${Y(b.stripFrom) - 5}" width="${Math.abs(X(b.holeTo) - X(b.holeFrom)) + 10}" height="${Y(b.stripTo) - Y(b.stripFrom) + 10}" rx="8" fill="none" stroke="#0071e3" stroke-width="4"/>`; }

const box = $('#stepper'), head = $('#stephead'), pan = $('#pan');
const wires = () => `<div class="scroll"><table class="bridges"><thead><tr><th><span class="vh">Erledigt</span></th><th>Nr.</th><th>Von<br>Streifen / Loch</th><th>Nach<br>Streifen / Loch</th></tr></thead><tbody>${B.bridges.map(b => `<tr><td><input type="checkbox" class="check" data-b="${b.id}" ${done[b.id] ? 'checked' : ''} aria-label="Brücke ${b.id.slice(1)} verlötet"></td><td><i style="background:${dark[b.color]}"></i>${b.id.slice(1)}</td><td>${b.from.strip} / ${b.from.hole}</td><td>${b.to.strip} / ${b.to.hole}</td></tr>`).join('')}</tbody></table></div>`;
function show(i, user) {
  step = i; const st = B.buildSteps[i], n = st.step; cu = n === 3; draw();
  head.innerHTML = `<p class="small">Schritt ${n} von ${B.buildSteps.length}</p><h3>${st.title}</h3>
    <div class="btns"><button class="btn quiet" data-d="-1" ${i ? '' : 'disabled'}>Zurück</button><button class="btn" data-d="1">${i < B.buildSteps.length - 1 ? 'Erledigt, weiter' : 'Erledigt'}</button></div>`;
  const parts = st.parts.map(id => B.components.find(c => c.id === id)).filter(Boolean);
  box.innerHTML = `<p>${st.text.replace('(siehe rowSpacingVariants)', '(Auswahl unter der Zeichnung)')}</p>${n === 4 ? wires() : ''}
    ${parts.length ? `<ul class="partlist">${parts.map(c => `<li><b>${c.label}</b>${c.note ? `<span>${c.note}</span>` : ''}</li>`).join('')}</ul>` : ''}
    <dl><div><dt>Messen</dt><dd>${st.check.measure}</dd></div><div><dt>Richtig ist</dt><dd>${st.check.expected}</dd></div></dl>`;
  document.querySelectorAll('#toc li').forEach((li, k) => { li.querySelector('button').setAttribute('aria-current', k === i ? 'step' : 'false'); li.querySelector('input').checked = !!done['s' + (k + 1)]; });
  if (user) { head.querySelector(`[data-d="${user}"]:not([disabled])`)?.focus({ preventScroll: true }); if (head.getBoundingClientRect().top < 120) head.scrollIntoView({ block: 'start' }); }
  center();
}
const save = (k, v) => { done[k] = v; store.set(done); };
// Vergrößert: die neuen Teile in die Mitte rücken
function center() { const r = [...document.querySelectorAll('#f4 .new')].map(g => g.getBoundingClientRect()).filter(q => q.width); if (!pan.classList.contains('big') || !r.length) return; const b = pan.getBoundingClientRect(), mid = (lo, hi) => (Math.min(...r.map(q => q[lo])) + Math.max(...r.map(q => q[hi]))) / 2; pan.scrollBy({ left: mid('left', 'right') - b.left - b.width / 2, top: mid('top', 'bottom') - b.top - b.height / 2, behavior: 'instant' }); }
$('#big').onclick = e => { const on = pan.classList.toggle('big'); e.target.setAttribute('aria-pressed', on); e.target.textContent = on ? 'Ganz zeigen' : 'Vergrößern'; center(); };
$('#toc').innerHTML = B.buildSteps.map((s, i) => `<li><input type="checkbox" class="check" data-i="${i + 1}" aria-label="Erledigt: ${s.title}"><button data-i="${i}">${s.title}</button></li>`).join('');
$('#toc').addEventListener('click', e => { const b = e.target.closest('button'); if (b) show(+b.dataset.i, '1'); });
$('#toc').addEventListener('change', e => save('s' + e.target.dataset.i, e.target.checked));
box.addEventListener('change', e => { if (e.target.dataset.b) save(e.target.dataset.b, e.target.checked); });
head.addEventListener('click', e => { const b = e.target.closest('[data-d]'); if (!b) return; if (b.dataset.d === '1') save('s' + (step + 1), true); show(Math.min(step + +b.dataset.d, B.buildSteps.length - 1), b.dataset.d); });
$('#side').addEventListener('click', e => { const b = e.target.closest('button'); if (b) { cu = b.dataset.s === 'cu'; draw(); center(); } });
$('#gap').innerHTML = B.rowSpacingVariants.map((v, i) => `<option value="${i}">${v.mm.toLocaleString('de-DE', { maximumFractionDigits: 1 })} mm, Loch ${v.j3Hole}</option>`).join('');
$('#gap').onchange = e => { gap = +e.target.value; draw(); };
show(0);
}
