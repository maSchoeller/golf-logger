// Zeichnungen der echten Bauteile. Jede Einheit entspricht 2,54 mm / 22.
// place = {x, y, rot}; pin() liefert den Punkt und die Richtung, in die das Kabel weggeht.
window.Parts = (() => {
const J1 = ['3V3','3V3','RST','4','5','6','7','15','16','17','18','8','3','46','9','10','11','12','13','14','5V','GND'];
const J3 = ['GND','TX','RX','1','2','42','41','40','39','38','37','36','35','0','45','48','47','21','20','19','GND','GND'];
const FONT = '-apple-system,BlinkMacSystemFont,Segoe UI,system-ui,sans-serif';
const P = 22, X0 = 29;

const WIRE = { '3V3':'#e5352b', '5V':'#e5352b', GND:'#77777d', TX:'#f0a500', RX:'#27a34a', H:'#ef6c2f', L:'#8d5fd3' };

const rad = d => d * Math.PI / 180;
function at({ x, y, rot = 0 }, px, py) {
  const c = Math.cos(rad(rot)), s = Math.sin(rad(rot));
  return [x + px * c - py * s, y + px * s + py * c];
}
const text = (x, y, t, rot, o = '', turn = 0) => `<text transform="translate(${x} ${y}) rotate(${turn - rot})" text-anchor="middle" dominant-baseline="central" ${o}>${t}</text>`;

const esp = {
  pin(pl, row, i) {
    const y = row === 'J1' ? 209 : 11, d = row === 'J1' ? 1 : -1;
    const [x1, y1] = at(pl, X0 + i * P, y), [x2, y2] = at(pl, X0 + i * P, y + d);
    return { x: x1, y: y1, dx: x2 - x1, dy: y2 - y1 };
  },
  draw(pl, used = [], name = '') {
    const { x, y, rot = 0 } = pl; let s = '';
    s += `<rect x="-50" y="28" width="90" height="164" rx="3" fill="#101113"/>`;
    s += `<path d="M-40 46h16v128h-16M-24 60h20v22h-20v22h20v22h-20v22h20" fill="none" stroke="#3b3d42" stroke-width="5"/>`;
    s += `<rect width="520" height="220" rx="5" fill="#17181b"/>`;
    s += `<rect x="22" y="34" width="168" height="128" rx="4" fill="#c9c6bf"/><rect x="29" y="41" width="154" height="114" rx="3" fill="#d8d5ce"/>`;
    s += text(106, 98, 'ESP32-S3', rot, `font-size="17" font-weight="600" fill="#6d6a63"`);
    for (const [bx, l] of [[226, 'RST'], [274, 'BOOT']])
      s += `<rect x="${bx - 15}" y="56" width="30" height="30" rx="4" fill="#aeb0b5"/><circle cx="${bx}" cy="71" r="8.5" fill="#2b2c30"/>` + text(bx, 45, l, rot, `font-size="9" fill="#b9bbc0"`);
    s += `<rect x="212" y="124" width="62" height="34" rx="2" fill="#0c0d0e" stroke="#3a3b3f"/><rect x="336" y="130" width="34" height="34" rx="3" fill="#efeeea"/><circle cx="353" cy="147" r="10" fill="#fff" stroke="#d6d4cd"/>`;
    s += `<rect x="352" y="52" width="38" height="38" rx="2" fill="#0c0d0e" stroke="#3a3b3f"/>`;
    for (const yy of [40, 126]) s += `<rect x="452" y="${yy}" width="82" height="54" rx="9" fill="#c4c6ca"/><rect x="458" y="${yy + 6}" width="70" height="42" rx="6" fill="#dcdde0"/>`;
    for (const [row, list, yy, ty] of [['J1', J1, 209, 183], ['J3', J3, 11, 28]])
      list.forEach((n, i) => {
        const on = used.some(u => u[0] === row && u[1] === i), px = X0 + i * P;
        s += `<circle cx="${px}" cy="${yy}" r="6.2" fill="${on ? '#ffd27a' : '#8f7a45'}"/><circle cx="${px}" cy="${yy}" r="2.6" fill="#3a3222"/>`;
        if (on) s += text(px, rot % 180 ? ty + (row === 'J1' ? -8 : 8) : ty, n, rot, 'font-size="20" font-weight="700" fill="#fff" stroke="#17181b" stroke-width="6" stroke-linejoin="round" paint-order="stroke"');
      });
    if (name) s += text(318, 110, name, rot, `font-size="24" font-weight="600" fill="#fff"`);
    return `<g transform="translate(${x} ${y}) rotate(${rot})" font-family="${FONT}">${s}</g>`;
  }
};

const can = {
  order: ['TX', 'RX', 'GND', '3V3'],
  pin(pl, n) {
    let px, py, d;
    if (n === 'H' || n === 'L') { px = n === 'H' ? 32 : 78; py = 232; d = 1; } else { px = 22 + this.order.indexOf(n) * P; py = -14; d = -1; }
    const [x1, y1] = at(pl, px, py), [x2, y2] = at(pl, px, py + d);
    return { x: x1, y: y1, dx: x2 - x1, dy: y2 - y1 };
  },
  draw(pl, { bridge = false } = {}) {
    const { x, y, rot = 0 } = pl; let s = '';
    for (let i = 0; i < 4; i++) s += `<rect x="${20 + i * P}" y="-30" width="4" height="40" fill="#c9b27a"/>`;
    s += `<rect width="110" height="236" rx="4" fill="#1f4f97"/><rect x="8" y="2" width="94" height="20" rx="2" fill="#17181b"/>`;
    this.order.forEach((n, i) => { const px = 22 + i * P; s += `<circle cx="${px}" cy="33" r="5.5" fill="#d9dadd"/>` + text(px, 67, n === '3V3' ? '3.3V' : n, rot, 'font-size="20" font-weight="700" fill="#fff"', rot % 180 ? 0 : -90); });
    s += `<rect x="37" y="97" width="36" height="28" rx="2" fill="#17181b"/>`;
    for (let i = 0; i < 4; i++) s += `<rect x="28" y="${99 + i * 6.5}" width="9" height="4" fill="#d9dadd"/><rect x="73" y="${99 + i * 6.5}" width="9" height="4" fill="#d9dadd"/>`;
    s += `<rect x="33" y="132" width="44" height="20" rx="2" fill="#17181b"/><circle cx="44" cy="142" r="4" fill="#e0c989"/><circle cx="66" cy="142" r="4" fill="#e0c989"/>`;
    if (bridge) s += `<path d="M44 142h22" stroke="#f2f2f4" stroke-width="9" stroke-linecap="round"/>`;
    s += text(17, 142, 'H', rot, 'font-size="21" font-weight="700" fill="#fff"') + text(94, 142, 'L', rot, 'font-size="21" font-weight="700" fill="#fff"');
    s += `<rect x="4" y="164" width="102" height="72" rx="3" fill="#2f7fd1"/>`;
    for (const px of [32, 78]) s += `<circle cx="${px}" cy="196" r="17" fill="#1c5da3"/><circle cx="${px}" cy="196" r="13" fill="#c9ccd1"/><path d="M${px - 9} 201l18-10" stroke="#5d6067" stroke-width="4"/><rect x="${px - 11}" y="224" width="22" height="12" fill="#123e70"/>`;
    return `<g transform="translate(${x} ${y}) rotate(${rot})" font-family="${FONT}">${s}</g>`;
  }
};

// OBD-Stecker, Blick auf die Vorderseite der Buchse im Auto, breite Seite oben
const obd = {
  pin(pl, n) { const c = (n - 1) % 8, r = n > 8 ? 1 : 0; const [x, y] = at(pl, 47 + c * 38, 44 + r * 56); return { x, y, dx: 0, dy: r ? 1 : -1 }; },
  draw(pl, used = {}, only) {
    let s = only ? '' : `<path d="M22 0h316q18 0 20 18l-16 108q-3 18-21 18H39q-18 0-21-18L2 18Q4 0 22 0Z" fill="#1b1c1f"/><path d="M34 12h292q12 0 13 12l-12 92q-2 12-14 12H47q-12 0-14-12L21 24q1-12 13-12Z" fill="#2b2c30"/>`;
    for (let n = 1; n <= 16; n++) {
      const c = (n - 1) % 8, px = 47 + c * 38, py = n > 8 ? 100 : 44, k = used[n];
      if (only && !k) continue;
      s += `<rect x="${px - 12}" y="${py - 14}" width="24" height="28" rx="3" fill="${k || '#0e0f10'}" stroke="${k ? '#fff' : '#4b4d52'}"/>` + text(px, py, n, 0, `font-size="${k ? 18 : 14}" font-weight="${k ? 700 : 400}" fill="${k ? '#fff' : '#9b9da3'}"`);
    }
    return `<g transform="translate(${pl.x} ${pl.y})" font-family="${FONT}">${s}</g>`;
  }
};

// Kabel als rechtwinkliger Zug mit runden Ecken. mids sind die Eckpunkte zwischen den beiden Enden.
// ends: d = Dupont-Stecker, b = blankes Ende. Erst alle Leitungen, dann alle Stecker zeichnen: cables([...])
function wire(id, a, mids, b, colour, ends = 'dd') {
  const pts = [[a.x, a.y], ...mids, [b.x, b.y]]; let d = `M${pts[0]}`;
  for (let i = 1; i < pts.length - 1; i++) {
    const [p, q, r] = [pts[i - 1], pts[i], pts[i + 1]], l1 = Math.hypot(q[0] - p[0], q[1] - p[1]), l2 = Math.hypot(r[0] - q[0], r[1] - q[1]), k = Math.min(12, l1 / 2, l2 / 2);
    d += `L${q[0] - (q[0] - p[0]) / l1 * k} ${q[1] - (q[1] - p[1]) / l1 * k}Q${q} ${q[0] + (r[0] - q[0]) / l2 * k} ${q[1] + (r[1] - q[1]) / l2 * k}`;
  }
  d += `L${pts.at(-1)}`;
  const plug = p => `<g transform="translate(${p.x} ${p.y}) rotate(${Math.atan2(p.dy, p.dx) * 180 / Math.PI})"><rect x="-6" y="-8" width="34" height="16" rx="2" fill="#26272b" stroke="${colour}" stroke-width="2.5"/></g>`;
  return { line: `<g class="w" data-w="${id}"><path class="halo" d="${d}"/><path class="hit" d="${d}"/><path class="line" d="${d}" stroke="${colour}"/></g>`,
    plug: `<g class="w" data-w="${id}">${ends[0] === 'd' ? plug(a) : ''}${ends[1] === 'd' ? plug(b) : ''}</g>` };
}
const cables = ws => ws.map(w => w.line).join('') + ws.map(w => w.plug).join('');
const label = (x, y, t, o = {}) => `<text class="lb" x="${x}" y="${y}" text-anchor="${o.a || 'middle'}" font-size="${o.s || 17}" font-weight="${o.b || 600}">${t}</text>`;
return { esp, can, obd, wire, cables, label, WIRE, J1, J3 };
})();
