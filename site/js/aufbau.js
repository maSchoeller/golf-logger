{
const { esp, can, obd, wire, cables, label, WIRE } = Parts;
const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)];
const store = { get(k) { try { return JSON.parse(localStorage.getItem(k)) } catch { return null } }, set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)) } catch {} } };
const E = { v3: ['J1', 0], io4: ['J1', 3], io5: ['J1', 4], gnd: ['J1', 21] }, used = Object.values(E);

const narrow = matchMedia('(max-width:640px)');

// Vier Kabel zwischen Logger und Modul, beide aufrecht untereinander. flip dreht das Bild um 180 Grad um (cx, cy).
function four(p, m, s = '', turn = q => q) {
  const e = k => p(k), n = k => can.pin(m, k), y = [292, 318, 344];
  const w = (id, k, t, lv, c) => { const a = turn(e(k)), b = turn(n(t)); return wire(s + id, e(k), [[a.x, lv], [b.x, lv]].map(([x, yy]) => { const q = turn({ x, y: yy }); return [q.x, q.y]; }), n(t), c); };
  return [w('b', 'gnd', 'GND', y[1], WIRE.GND), w('a', 'v3', '3V3', y[0], WIRE['3V3']), w('c', 'io4', 'TX', y[2], WIRE.TX), w('d', 'io5', 'RX', y[1], WIRE.RX)];
}
const benchList = [
  ['h', WIRE.H, 'Auto, Klemme H', 'Werkbank, Klemme H'], ['l', WIRE.L, 'Auto, Klemme L', 'Werkbank, Klemme L'],
  ['xa', WIRE['3V3'], 'beide ESP32: 3V3', 'Modul 3.3V'], ['xb', WIRE.GND, 'beide ESP32: GND', 'Modul GND'],
  ['xc', WIRE.TX, 'beide ESP32: Stift 4', 'Modul CAN TX'], ['xd', WIRE.RX, 'beide ESP32: Stift 5', 'Modul CAN RX'],
  ['e', '#a9abb2', 'Werkbank: Stift am Modul', 'Stift daneben (Abschluss)']];

const figs = {
  f1() {
    const b = { x: 62, y: 28 }, m = { x: 210, y: 418 }, p = k => esp.pin(b, ...E[k]);
    return {
      box: '0 0 640 690',
      list: [
        ['a', WIRE['3V3'], 'ESP32 3V3', 'Modul 3.3V'], ['b', WIRE.GND, 'ESP32 GND', 'Modul GND'],
        ['c', WIRE.TX, 'ESP32 Stift 4', 'Modul CAN TX'], ['d', WIRE.RX, 'ESP32 Stift 5', 'Modul CAN RX'], ['e', '#a9abb2', 'Stift am Modul', 'Stift daneben (Abschluss)']],
      svg: esp.draw(b, used, 'Logger') + can.draw(m) + cables(four(p, m))
        + `<g class="w" data-w="e"><path class="halo" d="M254 560V546a12 12 0 0 0-12-12H142a11 11 0 0 1 0-22H264a12 12 0 0 1 12 12V560"/><path class="line" d="M254 560V546a12 12 0 0 0-12-12H142a11 11 0 0 1 0-22H264a12 12 0 0 1 12 12V560" stroke="#a9abb2"/><path class="hit" d="M254 560V546a12 12 0 0 0-12-12H142a11 11 0 0 1 0-22H264a12 12 0 0 1 12 12V560"/><circle cx="254" cy="560" r="8" fill="#26272b" stroke="#a9abb2" stroke-width="2.5"/><circle cx="276" cy="560" r="8" fill="#26272b" stroke="#a9abb2" stroke-width="2.5"/></g>`
        + label(196, 602, 'Abschluss', { a: 'end', s: 21 }) + label(196, 628, '120 Ω', { a: 'end', s: 21 }) + label(342, 500, 'CAN-Modul „Auto“', { a: 'start', s: 22 }) + label(342, 530, 'Schrauben bleiben leer', { a: 'start', s: 20, b: 400 })
    };
  },
  f2() {
    if (narrow.matches) {
      const A = { x: 62, y: 28 }, B = { x: 578, y: 1382, rot: 180 }, mA = { x: 210, y: 418 }, mB = { x: 430, y: 992, rot: 180 }, turn = q => ({ x: 640 - q.x, y: 1410 - q.y });
      const s = (m, k) => can.pin(m, k), [h1, h2, l1, l2] = [s(mA, 'H'), s(mB, 'H'), s(mA, 'L'), s(mB, 'L')];
      return {
        box: '0 0 640 1410', list: benchList,
        svg: esp.draw(A, used, 'Logger') + esp.draw(B, used, 'Simulator') + can.draw(mA) + can.draw(mB, { bridge: true })
          + cables([...four(k => esp.pin(A, ...E[k]), mA, 'x'), ...four(k => esp.pin(B, ...E[k]), mB, 'x', turn),
            wire('l', l1, [[l1.x, 720], [l2.x, 720]], l2, WIRE.L, 'bb'), wire('h', h1, [[h1.x, 690], [h2.x, 690]], h2, WIRE.H, 'bb')])
          + label(342, 500, 'CAN-Modul „Auto“', { a: 'start', s: 22 }) + label(342, 530, 'ohne Brücke', { a: 'start', s: 20, b: 400 })
          + label(298, 888, 'CAN-Modul „Werkbank“', { a: 'end', s: 22 }) + label(298, 918, 'mit Brücke', { a: 'end', s: 20, b: 400 })
      };
    }
    // Das rechte Board ist das linke, um 180 Grad um die Bildmitte gedreht
    const A = { x: 20, y: 610, rot: -90 }, B = { x: 960, y: 90, rot: 90 }, mA = { x: 392, y: 624, rot: -90 }, mB = { x: 588, y: 76, rot: 90 };
    const id = q => q, turn = ([x, y]) => [980 - x, 700 - y];
    const set = (b, m, t) => { const e = k => esp.pin(b, ...E[k]), n = k => can.pin(m, k), w = (i, k, z, mids, c) => wire('x' + i, e(k), mids.map(t), n(z), c); return [
      w('b', 'gnd', 'GND', [[280, 119], [280, 450], [336, 450], [336, 558]], WIRE.GND), w('a', 'v3', '3V3', [[276, 581], [276, 536]], WIRE['3V3']),
      w('c', 'io4', 'TX', [[296, 515], [296, 602]], WIRE.TX), w('d', 'io5', 'RX', [[316, 493], [316, 580]], WIRE.RX)]; };
    const s = (m, k) => can.pin(m, k);
    return {
      box: '0 0 980 700', list: benchList,
      svg: esp.draw(A, used, 'Logger') + esp.draw(B, used, 'Simulator') + can.draw(mA) + can.draw(mB, { bridge: true })
        + cables([...set(A, mA, id), ...set(B, mB, turn),
          wire('l', s(mA, 'L'), [[646, 546], [646, 378], [334, 378], [334, 154]], s(mB, 'L'), WIRE.L, 'bb'), wire('h', s(mA, 'H'), [[668, 592], [668, 322], [312, 322], [312, 108]], s(mB, 'H'), WIRE.H, 'bb')])
        + label(490, 498, 'Modul „Auto“, ohne Brücke', { s: 20 }) + label(490, 216, 'Modul „Werkbank“, mit Brücke', { s: 20 })
        + label(130, 60, 'USB zum Laptop', { s: 20, b: 400 }) + label(850, 654, 'USB zum Laptop', { s: 20, b: 400 })
    };
  },
  f3() {
    const o = { x: 40, y: 48 }, m = { x: 540, y: 500, rot: 180 }, b = { x: 580, y: 913, rot: 180 };
    const p = k => esp.pin(b, ...E[k]), q = k => can.pin(m, k), pin = n => obd.pin(o, n), row = i => 318 + i * 26, at = i => ({ x: 140, y: row(i) });
    const four = [['a', 'v3', '3V3', 572, WIRE['3V3']], ['d', 'io5', 'RX', 624, WIRE.RX], ['c', 'io4', 'TX', 648, WIRE.TX]].map(([i, k, z, y, c]) => wire(i, q(z), [[q(z).x, y], [p(k).x, y]], p(k), c));
    return {
      box: '0 0 640 960',
      list: [
        ['g', WIRE.GND, 'OBD Pin 4 und 5', 'Wago-Klemme, 5-fach'], ['g2', WIRE.GND, 'Wago-Klemme', 'ESP32 GND und Modul GND'],
        ['h', WIRE.H, 'OBD Pin 6', 'Modul, Klemme H'], ['l', WIRE.L, 'OBD Pin 14', 'Modul, Klemme L'],
        ['a', WIRE['3V3'], 'ESP32 3V3', 'Modul 3.3V'], ['c', WIRE.TX, 'ESP32 Stift 4', 'Modul CAN TX'], ['d', WIRE.RX, 'ESP32 Stift 5', 'Modul CAN RX']],
      svg: label(40, 32, 'OBD-Buchse im Auto', { a: 'start', s: 21 }) + obd.draw(o) + esp.draw(b, used, 'Logger') + can.draw(m)
        + cables([
          // Obere Pin-Reihe läuft zwischen den Pins der unteren Reihe hindurch
          wire('g', pin(4), [[pin(4).x, 120], [182, 120], [182, row(0)]], at(0), WIRE.GND, 'bb'), wire('g', pin(5), [[pin(5).x, 120], [220, 120], [220, row(1)]], at(1), WIRE.GND, 'bb'),
          wire('g2', p('gnd'), [[p('gnd').x, 490], [170, 490], [170, row(4)]], at(4), WIRE.GND, 'db'), wire('g2', q('GND'), [[q('GND').x, 598], [220, 598], [220, row(3)]], at(3), WIRE.GND, 'db'),
          wire('l', pin(14), [[pin(14).x, 228], [q('L').x, 228]], q('L'), WIRE.L, 'bb'), wire('h', pin(6), [[pin(6).x, 120], [296, 120], [296, 200], [q('H').x, 200]], q('H'), WIRE.H, 'bb'), ...four])
        + `<g><rect x="52" y="300" width="92" height="140" rx="7" fill="#d9dadd"/>${[0, 1, 2, 3, 4].map(i => `<rect x="60" y="${row(i) - 9}" width="50" height="18" rx="3" fill="#f07d1a"/><rect x="126" y="${row(i) - 7}" width="18" height="14" rx="2" fill="#8d8f96"/>`).join('')}</g>`
        + label(98, 286, 'Wago', { s: 21 }) + label(416, 372, 'CAN-Modul', { a: 'end', s: 21 }) + label(416, 398, '„Auto“', { a: 'end', s: 21 })
        + obd.draw(o, { 4: WIRE.GND, 5: WIRE.GND, 6: '#c04a12', 14: '#7445b5', 16: '#b3261e' }, true)
        + `<path d="M366 148H410" stroke="#d6453c" stroke-width="3" stroke-dasharray="6 5"/>` + label(418, 146, 'Pin 16 bleibt isoliert', { a: 'start', s: 20 }) + label(418, 172, 'Er führt Dauerstrom', { a: 'start', s: 19, b: 400 })
        + label(46, 944, 'USB zum Laptop, nur im Akkubetrieb', { a: 'start', s: 20, b: 400 })
    };
  }
};

function mount(id) {
  const { svg, list, box } = figs[id](), el = $('#' + id), ul = $(`[data-for=${id}]`), cap = $('figcaption', el.parentNode), text = cap.textContent;
  el.setAttribute('viewBox', box); el.innerHTML = svg;
  if (ul.children.length) return;
  ul.innerHTML = list.map(([k, c, a, b]) => `<li><button aria-pressed="false" data-k="${k}"><i style="background:${c}"></i><span>${a}</span><span aria-hidden="true">→</span><span>${b}</span></button></li>`).join('');
  let sel = null;
  const show = k => { el.classList.toggle('focus', !!k); $$('.w', el).forEach(w => w.classList.toggle('on', w.dataset.w === k)); };
  const pick = (k, jump) => {
    sel = sel === k ? null : k; show(sel); $$('button', ul).forEach(x => x.setAttribute('aria-pressed', x.dataset.k === sel));
    const l = list.find(x => x[0] === sel); cap.textContent = l ? `${l[2]} → ${l[3]}` : text; cap.classList.toggle('sel', !!l);
    // Am Handy liegt die Zeichnung über der Liste: zum Kabel springen
    if (jump && l && innerWidth <= 860) el.scrollIntoView({ block: 'center' });
  };
  ul.addEventListener('click', e => { const x = e.target.closest('button'); if (x) pick(x.dataset.k, true); });
  el.addEventListener('click', e => { const x = e.target.closest('.w'); if (x) pick(x.dataset.w); });
}
Object.keys(figs).forEach(mount);
narrow.addEventListener('change', () => { const k = $('[data-for=f2] [aria-pressed=true]'); if (k) k.click(); mount('f2'); });

const done = store.get('gl-steps') || {};
$$('.steps').forEach(ol => [...ol.children].forEach((li, i) => {
  const k = ol.dataset.list + '-' + i, box = document.createElement('input'), body = document.createElement('div');
  body.append(...li.childNodes); box.type = 'checkbox'; box.className = 'check'; box.checked = !!done[k]; box.id = k;
  const head = $('p', body), lab = document.createElement('label'); lab.htmlFor = k; lab.innerHTML = head.innerHTML; head.replaceWith(lab);
  box.onchange = () => { done[k] = box.checked; store.set('gl-steps', done); };
  li.append(box, body);
}));

const tabs = $$('[role=tab]'), ids = tabs.map(t => t.getAttribute('aria-controls'));
function open(id, focus) {
  if (!ids.includes(id)) id = ids[0];
  tabs.forEach((t, i) => { const on = ids[i] === id; t.setAttribute('aria-selected', on); t.tabIndex = on ? 0 : -1; $('#' + ids[i]).hidden = !on; if (on) { if (focus) t.focus(); t.scrollIntoView({ block: 'nearest', inline: 'nearest' }); } });
}
function go(id, focus) { history.replaceState(null, '', '#' + id); open(id, focus); const y = $('.top').offsetHeight; if (scrollY > y) scrollTo({ top: y, behavior: 'instant' }); }
tabs.forEach((t, i) => { t.onclick = () => go(ids[i]); t.onkeydown = e => { const d = { ArrowRight: 1, ArrowLeft: -1 }[e.key]; if (d) go(ids[(i + d + ids.length) % ids.length], true); }; });
addEventListener('hashchange', () => open(location.hash.slice(1)));
open(location.hash.slice(1));
}
