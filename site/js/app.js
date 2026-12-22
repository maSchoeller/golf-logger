{
const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)];
const de = (n, d = 1) => n.toLocaleString('de-DE', { minimumFractionDigits: d, maximumFractionDigits: d });
const phone = $('#phone'), still = matchMedia('(prefers-reduced-motion:reduce)').matches;

// Erfundene Fahrten: [Tag, Uhrzeit, Name, km, Minuten, l/100 km, Kühlmittel beim Start]
const trips = [
  ['Heute', '07:42', 'Zur Arbeit', 23.4, 31, 6.1, 4], ['Gestern', '17:20', 'Nach Hause', 23.6, 34, 5.8, 9], ['Gestern', '07:40', 'Zur Arbeit', 23.4, 30, 6.3, 2],
  ['Sonntag', '14:05', 'Ausflug', 87.2, 74, 5.6, 7], ['Samstag', '10:31', 'Einkauf', 4.1, 11, 9.2, 5], ['Samstag', '09:48', 'Einkauf', 3.9, 10, 9.8, 3],
  ['Freitag', '16:55', 'Nach Hause', 23.6, 38, 6.0, 10], ['Freitag', '07:41', 'Zur Arbeit', 23.4, 32, 6.4, 1]
].map(([day, time, name, km, min, cons, t0], id) => ({ id, day, time, name, km, min, cons, t0, litre: km * cons / 100, avg: km / min * 60 }));

// Verlauf je Fahrt, 60 Punkte. Der Verbrauch wird so skaliert, dass sein Mittel zum Fahrtwert passt.
for (const t of trips) {
  const N = 60, r = i => Math.sin(i * 12.9898 + t.id * 78.233) * 43758.5453 % 1;
  t.speed = Array.from({ length: N }, (_, i) => { const e = Math.min(1, i / 4, (N - 1 - i) / 4); return Math.max(0, e * (t.avg * 1.12 + t.avg * .42 * Math.sin(i / 5.2 + t.id) + 9 * r(i))); });
  t.cool = Array.from({ length: N }, (_, i) => { const k = i / (N - 1) * t.km; return Math.min(90 + .8 * r(i), t.t0 + (92 - t.t0) * (1 - Math.exp(-k / 2.1))); });
  let c = t.speed.map((v, i) => Math.max(1.2, 6 + 3.4 * Math.exp(-i / N * t.km / 2.5) + 2.6 * Math.sin(i / 2.3 + t.id * 2) + 1.6 * r(i + 9)));
  const m = c.reduce((a, b) => a + b) / N; t.use = c.map(x => x * t.cons / m);
  t.warm = t.cool.findIndex(x => x >= 85) / (N - 1) * t.km;
}
const series = { use: ['Verbrauch', 'l/100 km', 1], speed: ['Tempo', 'km/h', 0], cool: ['Kühlmittel', '°C', 0] };

function chart(svg, data, mark) {
  const W = svg.clientWidth || 353, H = svg.clientHeight || 120, max = Math.max(...data) * 1.08, X = i => i / (data.length - 1) * W, Y = v => H - 4 - v / max * (H - 10);
  const d = data.map((v, i) => (i ? 'L' : 'M') + X(i).toFixed(1) + ' ' + Y(v).toFixed(1)).join('');
  svg.innerHTML = `<path d="${d}L${W} ${H}L0 ${H}Z" fill="#4da3ff" opacity=".16"/><path d="M0 ${H}H${W}" stroke="#48484d"/><path d="${d}" fill="none" stroke="#4da3ff" stroke-width="2" stroke-linejoin="round"/>`
    + (mark == null ? '' : `<path d="M${X(mark)} 0V${H}" stroke="#a1a1a8"/><circle cx="${X(mark)}" cy="${Y(data[mark])}" r="5.5" fill="#fff" stroke="#000" stroke-width="2"/>`);
}
const facts = t => `<div class="facts num"><div><b>${de(t.km)} km</b><span>Strecke</span></div><div><b>${t.min} min</b><span>Dauer</span></div><div><b>${de(t.litre)} l</b><span>Benzin</span></div><div><b>${de(t.avg, 0)} km/h</b><span>im Schnitt</span></div></div>`;

let view = 'fahrten', mode = 'fahrt', cur = 0, key = 'use', mark = null, ret;

function fahrten() {
  const t = trips[0], el = $('#v-fahrten');
  if (mode === 'neu') { el.innerHTML = `<h2>Fahrten</h2>` + empty('Noch keine Fahrten', 'Koppel den Dongle, dann erscheint hier deine erste Fahrt.', 'Dongle koppeln'); return; }
  const rec = trips.slice().reverse(), hi = Math.max(...trips.map(x => x.cons)); let day = '';
  el.innerHTML = `<h2>Fahrten</h2>
    <button class="last" data-t="0" aria-label="Letzte Fahrt öffnen"><span class="t2">${t.day}, ${t.time} · ${t.name}</span><div class="big num"><b>${de(t.cons)}</b><span>l/100 km</span></div><svg class="ch" aria-hidden="true"></svg>${facts(t)}</button>
    <h3>Verbrauch je Fahrt</h3>
    <div class="bars num">${rec.map(x => `<button data-t="${x.id}" class="${x.id ? '' : 'on'}" aria-label="${x.day}, ${x.name}: ${de(x.cons)} Liter"><small>${de(x.cons)}</small><i style="height:${x.cons / hi * 78}%"></i></button>`).join('')}</div>
    ${trips.map(x => `${x.day !== day ? `${day ? '</div>' : ''}<h3>${day = x.day}</h3><div class="lst num">` : ''}<button data-t="${x.id}"><span>${x.name}<small>${x.time} · ${de(x.km)} km</small></span><span>${de(x.cons)}<small>l/100 km</small></span></button>`).join('')}</div>`;
  if (view === 'fahrten') chart($('.ch', el), t.use);
}
function detail() {
  const t = trips[cur], el = $('#v-detail');
  el.innerHTML = `<button class="back" aria-label="Zurück"><svg viewBox="0 0 20 20" fill="none" stroke="#fff" stroke-width="2.400" stroke-linecap="round" stroke-linejoin="round"><path d="M12.500 3.500 6 10l6.500 6.500"/></svg></button>
    <div class="dt"><h2>${t.name}</h2><p class="t2">${t.day}, ${t.time}</p><div class="big num"><b>${de(t.cons)}</b><span>l/100 km</span></div>${facts(t)}</div>
    <div class="pseg">${Object.entries(series).map(([k, s]) => `<button data-k="${k}">${s[0]}</button>`).join('')}</div>
    <div class="read num"><span class="t2"></span><b></b></div><svg class="ch scrub" role="slider" tabindex="0" aria-valuemin="0" aria-valuemax="59"></svg>
    <h3>Aufgefallen</h3><div class="lst"><div><span>Motor warm<small>Kühlmittel über 85 °C</small></span><span class="num">${t.warm > 0 ? 'nach ' + de(t.warm) + ' km' : 'nicht erreicht'}</span></div>
    <div><span>Kühlmittel beim Start</span><span class="num">${t.t0} °C</span></div><div><span>Fehlercodes</span><span>keine</span></div></div>`;
  mark = null; plot();
  const svg = $('.scrub', el), mv = e => { const b = svg.getBoundingClientRect(); mark = Math.round(Math.min(1, Math.max(0, (e.clientX - b.left) / b.width)) * 59); plot(); };
  svg.onpointerdown = e => { svg.setPointerCapture(e.pointerId); mv(e); }; svg.onpointermove = e => { if (e.pointerType === 'mouse' || e.buttons) mv(e); }; svg.onpointerleave = () => { mark = null; plot(); };
  svg.onkeydown = e => {
    const m = mark ?? -1, n = { ArrowRight: m + 1, ArrowUp: m + 1, ArrowLeft: m - 1, ArrowDown: m - 1, PageUp: m + 10, PageDown: m - 10, Home: 0, End: 59 }[e.key];
    if (n == null) return; e.preventDefault(); mark = Math.min(59, Math.max(0, n)); plot();
  };
  svg.onblur = () => { mark = null; plot(); };
}
function plot() {
  const t = trips[cur], [n, u, d] = series[key], el = $('#v-detail'), data = t[key];
  chart($('.scrub', el), data, mark); const s = $('.scrub', el);
  s.setAttribute('aria-label', n + ' über die Strecke'); s.setAttribute('aria-valuenow', mark ?? 0);
  s.setAttribute('aria-valuetext', mark == null ? `höchster Wert ${de(Math.max(...data), d)} ${u}` : `${de(data[mark], d)} ${u} bei ${de(mark / 59 * t.km)} km`);
  $$('.pseg button', el).forEach(b => b.setAttribute('aria-pressed', b.dataset.k === key));
  $('.read span', el).textContent = mark == null ? 'höchster Wert' : 'bei ' + de(mark / 59 * t.km) + ' km';
  $('.read b', el).textContent = de(mark == null ? Math.max(...data) : data[mark], d) + ' ' + u;
}
const empty = (h, p, b) => `<div class="empty"><svg viewBox="0 0 64 64" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="M8 20h48l-6 26H14Z"/><path d="M18 29v3M27 29v3M37 29v3M46 29v3M21 38v3M32 38v3M43 38v3"/></svg><h3>${h}</h3><p>${p}</p>${b ? `<button class="pbtn" data-pair>${b}</button>` : ''}</div>`;

// Kleine Fahrsimulation für die Live-Ansicht
const S = { v: 48, rpm: 1700, use: 5.2, trip: 6.1, cool: 88, volt: 14.1, tank: 62, t: 0 };
const A0 = 150, SW = 240, pol = (r, a) => [160 + r * Math.cos(a * Math.PI / 180), 150 + r * Math.sin(a * Math.PI / 180)];
const arc = (r, a, b) => { const [x, y] = pol(r, a), [u, v] = pol(r, b); return `M${x} ${y}A${r} ${r} 0 ${b - a > 180 ? 1 : 0} 1 ${u} ${v}`; };
function live() {
  const el = $('#v-live');
  if (mode === 'neu') { el.innerHTML = `<h2>Live</h2>` + empty('Kein Dongle', 'Koppel den Dongle, um Werte aus dem Golf zu sehen.', 'Dongle koppeln'); return; }
  if (mode === 'geparkt') { el.innerHTML = `<h2>Live</h2>` + empty('Motor ist aus', 'Sobald du losfährst, erscheinen hier die Werte. Bei ausgeschaltetem Motor fragt der Dongle nichts ab.'); return; }
  let ticks = ''; for (let i = 0; i <= 6; i++) { const a = A0 + i / 6.5 * SW, [x, y] = pol(116, a), [u, v] = pol(126, a), [p, q] = pol(100, a); ticks += `<path d="M${x} ${y}L${u} ${v}" stroke="#8e8e93" stroke-width="2"/><text x="${p}" y="${q}" fill="#a1a1a8" font-size="14" text-anchor="middle" dominant-baseline="central">${i}</text>`; }
  const row = (n, k, u, z) => `<div class="row"><div><span>${n}</span><b class="num"><span data-n="${k}"></span> <small>${u}</small></b></div>${z ? `<div class="track"><i style="left:${z[0]}%;width:${z[1]}%"></i><u data-u="${k}"></u></div>` : ''}</div>`;
  el.innerHTML = `<h2>Live</h2><div style="text-align:left"><span class="pill">Verbunden, Motor läuft</span></div>
    <div class="dial"><svg viewBox="0 0 320 236" aria-hidden="true"><path d="${arc(140, A0, A0 + SW)}" fill="none" stroke="#2c2c2e" stroke-width="14" stroke-linecap="round"/><path id="rpm" fill="none" stroke="#4da3ff" stroke-width="14" stroke-linecap="round"/>${ticks}</svg><div class="v num"><b data-n="v"></b><span class="t2">km/h</span><span class="t2" style="margin-top:.7rem"><span data-n="rpm"></span> U/min</span></div></div>
    <div class="rows">${row('Diese Fahrt', 'trip', 'l/100 km')}${row('Gerade', 'use', 'l/100 km')}${row('Kühlmittel', 'cool', '°C', [62, 23])}${row('Batterie', 'volt', 'V', [45, 50])}${row('Tank', 'tank', '%')}</div>`;
  tick(0);
}
function tick(dt) {
  S.t += dt; const g = 52 + 34 * Math.sin(S.t / 7) + 9 * Math.sin(S.t / 2.9), dv = (g - S.v) * Math.min(1, dt * .8); S.v += dv;
  const gear = S.v < 18 ? 1 : S.v < 32 ? 2 : S.v < 48 ? 3 : S.v < 64 ? 4 : S.v < 80 ? 5 : 6, r = 900 + S.v * [95, 58, 40, 31, 25, 21][gear - 1] * .75;
  S.rpm += (r - S.rpm) * Math.min(1, dt * 5); S.use += (Math.max(.2, 4.6 + dv * 40 / Math.max(dt, .016) * .02 + 1.1 * Math.sin(S.t / 3)) - S.use) * Math.min(1, dt * 2);
  S.cool = 89 + 1.4 * Math.sin(S.t / 11); S.volt = 14 + .3 * Math.sin(S.t / 9); S.trip = 6.1 + .12 * Math.sin(S.t / 21);
  const el = $('#v-live'), a = $('#rpm'); if (!a || view !== 'live') return;
  a.setAttribute('d', arc(140, A0, A0 + Math.max(.02, S.rpm / 6500) * SW));
  const f = { v: de(S.v, 0), rpm: de(Math.round(S.rpm / 10) * 10, 0), use: de(S.use), trip: de(S.trip), cool: de(S.cool, 0), volt: de(S.volt), tank: S.tank };
  $$('[data-n]', el).forEach(n => { if (n.textContent !== String(f[n.dataset.n])) n.textContent = f[n.dataset.n]; });
  $('[data-u=cool]', el).style.left = S.cool / 130 * 100 + '%'; $('[data-u=volt]', el).style.left = (S.volt - 11) / 5 * 100 + '%';
}
function auto() {
  const el = $('#v-auto'), on = mode === 'fahrt';
  if (mode === 'neu') { el.innerHTML = `<h2>Auto</h2>` + empty('Kein Dongle', 'Steck ihn in die OBD-Buchse, schalte die Zündung ein und koppel ihn einmal. Danach verbindet er sich von selbst.', 'Dongle koppeln'); return; }
  const r = (a, s, b, c = '') => `<div><span>${a}${s ? `<small>${s}</small>` : ''}</span><span class="num">${b}${c ? `<small>${c}</small>` : ''}</span></div>`;
  el.innerHTML = `<h2>Auto</h2><span class="pill" style="--c:${on ? 'var(--good)' : '#8e8e93'}">${on ? 'Verbunden' : 'Zuletzt verbunden heute, 08:13'}</span>
    <h3>Zustand</h3><div class="lst">${r('Batterie', on ? 'Motor lädt' : 'zuletzt nach der Fahrt', on ? '14,1 V' : '12,6 V', 'in Ordnung')}${r('Tank', '', '62 %')}${r('Fehlerspeicher', 'gelesen heute, 07:43', 'leer')}</div>
    <h3>Dongle</h3><div class="lst">${r('Fahrten auf der Karte', '', on ? '1 läuft gerade' : 'alle übertragen')}${r('Speicher', '32 GB', '1 % belegt')}${r('Temperatur', '', '34 °C')}${r('Firmware', '', '0.1')}</div>
    <h3>Verbindung</h3><div class="lst"><button data-forget><span style="color:#ff6961">Dongle vergessen</span></button></div>`;
}
let k = 0;
function tile() {
  const el = $('#tile'), t = trips[0];
  if (mode === 'neu') { el.innerHTML = `<b>Golf-Logger</b><div class="small" style="color:#c9c9cf">Noch nicht gekoppelt</div>`; return; }
  if (mode === 'geparkt') { el.innerHTML = `<div class="small" style="color:#c9c9cf">Fahrt beendet</div><div class="big num"><b>${de(t.cons)}</b><span>l/100 km</span></div><div class="r num"><span>${de(t.km)} km</span><span>${de(t.litre)} l</span></div>`; return; }
  const a = [6.2, 6.1, 6.1, 6.0, 6.1][k % 5], c = [88, 89, 90, 90, 89][k % 5], v = [14.1, 14.2, 13.4, 14.0, 14.3][k % 5];
  el.innerHTML = `<div class="small" style="color:#c9c9cf">Diese Fahrt</div><div class="big num"><b>${de(a)}</b><span>l/100 km</span></div><div class="r num"><span>${c} °C</span><span>${de(v)} V</span></div>`;
}
function sheet(step) {
  const el = $('.sheet'), pic = `<svg viewBox="-60 -10 610 240" aria-hidden="true">${Parts.esp.draw({ x: 0, y: 0 })}</svg>`;
  if (step === 0) { ret = document.activeElement; el.innerHTML = pic + `<h3 id="sh">Golf-Logger gefunden</h3><p>Einmal koppeln, danach verbindet er sich beim Einsteigen von selbst.</p><button class="pbtn" data-go>Koppeln</button><button data-x>Nicht jetzt</button>`; phone.classList.add('sheeton'); lock(); $('[data-go]', el).focus({ preventScroll: true }); }
  if (step === 1) { $('p', el).textContent = 'Verbinde …'; $('[data-go]', el).setAttribute('aria-disabled', true); setTimeout(() => { if (phone.classList.contains('sheeton')) sheet(2); }, 900); }
  if (step === 2) { el.innerHTML = pic + `<h3 id="sh">Gekoppelt</h3><p>Fertig. Die erste Fahrt kann losgehen.</p><button class="pbtn" data-done>Zur App</button>`; $('[data-done]', el).focus({ preventScroll: true }); }
  if (step === -1) { phone.classList.remove('sheeton'); lock(); ret?.focus?.({ preventScroll: true }); }
}
// Nur die oberste Ebene ist bedienbar
function lock() {
  const s = phone.classList.contains('sheeton'), d = phone.classList.contains('deep');
  $$('.push', phone).forEach(x => x.inert = s || d); $('#v-detail').inert = s || !d; $('.tabs').inert = s; $('.sheet').inert = !s;
}
const closeDetail = () => { phone.classList.remove('deep'); lock(); ret?.focus?.({ preventScroll: true }); };
const focusTab = () => $('.tabs [aria-selected=true]').focus({ preventScroll: true });
function setMode(m) { mode = m; k = 0; $$('#mode button').forEach(b => b.setAttribute('aria-pressed', b.dataset.m === m)); phone.classList.remove('deep', 'sheeton'); lock(); render(); }
function go(v) { view = v; phone.classList.remove('deep'); lock(); for (const n of ['fahrten', 'live', 'auto']) $('#v-' + n).hidden = n !== v; $$('.tabs button').forEach(b => { const on = b.dataset.v === v; b.setAttribute('aria-selected', on); b.tabIndex = on ? 0 : -1; }); render(); }
function render() { fahrten(); live(); auto(); tile(); }

phone.addEventListener('click', e => {
  const q = s => e.target.closest(s); let b;
  if (b = q('.tabs button')) go(b.dataset.v);
  else if (b = q('[data-t]')) { cur = +b.dataset.t; key = 'use'; ret = b; phone.classList.add('deep'); lock(); detail(); $('#v-detail').scrollTop = 0; $('.back').focus({ preventScroll: true }); }
  else if (q('.back')) closeDetail();
  else if (b = q('[data-k]')) { key = b.dataset.k; mark = null; plot(); }
  else if (q('[data-pair]')) sheet(0); else if (b = q('[data-go]')) { if (b.getAttribute('aria-disabled') !== 'true') sheet(1); } else if (q('[data-x]') || q('.dim')) sheet(-1);
  else if (q('[data-done]')) { sheet(-1); setMode('fahrt'); focusTab(); } else if (q('[data-forget]')) { setMode('neu'); focusTab(); }
});
phone.addEventListener('keydown', e => {
  if (e.key === 'Escape') { if (phone.classList.contains('sheeton')) sheet(-1); else if (phone.classList.contains('deep')) closeDetail(); }
  const vs = ['fahrten', 'live', 'auto'], d = { ArrowRight: 1, ArrowLeft: 2 }[e.key];
  if (d && e.target.closest('.tabs')) { go(vs[(vs.indexOf(view) + d) % 3]); focusTab(); }
  if (e.key === 'Tab' && phone.classList.contains('sheeton')) {
    const f = $$('.sheet button'), i = f.indexOf(document.activeElement);
    e.preventDefault(); f[(i + (e.shiftKey ? f.length - 1 : 1)) % f.length].focus();
  }
});
$('#mode').addEventListener('click', e => { const b = e.target.closest('button'); if (b) setMode(b.dataset.m); });

const start = location.hash.slice(1);
mode = 'fahrt'; $$('#mode button').forEach(b => b.setAttribute('aria-pressed', b.dataset.m === mode));
go(['live', 'auto'].includes(start) ? start : 'fahrten');
let last = 0;
function loop(t) { const dt = Math.min(.1, (t - last) / 1000); last = t; if (view === 'live' && mode === 'fahrt' && !document.hidden) tick(dt); requestAnimationFrame(loop); }
if (still) setInterval(() => { if (view === 'live' && mode === 'fahrt') tick(.5); }, 1000); else requestAnimationFrame(loop);
setInterval(() => { k++; if (mode === 'fahrt') tile(); }, 8000);
}
