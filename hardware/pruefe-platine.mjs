#!/usr/bin/env node
// Prüft hardware/platine.json. Aufruf: node hardware/pruefe-platine.mjs [datei.json] [--details]
// Exit code 0 = layout and self-tests passed, 1 = at least one error.
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

// ---------------------------------------------------------------------------
// Expected wiring. Written by hand from docs/hardware.md, on purpose NOT read
// from platine.json. Every pin on the board must appear exactly once here.
// ---------------------------------------------------------------------------
const EXPECTED_NETS = {
  GND: ['J_IN.GND', 'D2.A', 'C1.-', 'U1.2', 'R2.1', 'C2.2', 'J_CAN.GND', 'J_MPU.GND', 'J_MPU.AD0', 'J_SDP.GND', 'ESP32.GND_1', 'ESP32.GND_4'],
  '12V_IN': ['J_IN.+12V', 'D1.A'],
  '12V_PROT': ['D1.K', 'D2.K', 'C1.+', 'U1.1', 'R1.1'],
  '5V_TRACO': ['U1.3', 'JP1.1'],
  '5V_ESP': ['JP1.2', 'ESP32.5V', 'J_SDP.VCC 5V'],
  '3V3': ['ESP32.3V3_2', 'J_CAN.3.3V', 'J_MPU.VCC', 'D3.K'],
  ADC_BATT: ['ESP32.GPIO1', 'R1.2', 'R2.2', 'C2.1', 'D3.A'],
  CAN_TX: ['ESP32.GPIO4', 'J_CAN.CAN TX'],
  CAN_RX: ['ESP32.GPIO5', 'J_CAN.CAN RX'],
  I2C_SDA: ['ESP32.GPIO8', 'J_MPU.SDA'],
  I2C_SCL: ['ESP32.GPIO9', 'J_MPU.SCL'],
  MPU_INT: ['ESP32.GPIO6', 'J_MPU.INT'],
  SD_CS: ['ESP32.GPIO10', 'J_SD.CS'],
  SD_MOSI: ['ESP32.GPIO11', 'J_SD.MOSI'],
  SD_SCK: ['ESP32.GPIO12', 'J_SD.SCK'],
  SD_MISO: ['ESP32.GPIO13', 'J_SD.MISO'],
};
// These pins must not touch anything else.
const EXPECTED_UNCONNECTED = [
  'J_MPU.XDA', 'J_MPU.XCL',
  ...['3V3_1', 'RST', 'GPIO7', 'GPIO15', 'GPIO16', 'GPIO17', 'GPIO18', 'GPIO3', 'GPIO46', 'GPIO14',
    'GND_2', 'TX', 'RX', 'GPIO2', 'GPIO42', 'GPIO41', 'GPIO40', 'GPIO39', 'GPIO38', 'GPIO37', 'GPIO36', 'GPIO35',
    'GPIO0', 'GPIO45', 'GPIO48', 'GPIO47', 'GPIO21', 'GPIO20', 'GPIO19', 'GND_3'].map((n) => `ESP32.${n}`),
];
// Printed pin order, antenna end first.
const ESP_J1 = ['3V3_1', '3V3_2', 'RST', 'GPIO4', 'GPIO5', 'GPIO6', 'GPIO7', 'GPIO15', 'GPIO16', 'GPIO17', 'GPIO18',
  'GPIO8', 'GPIO3', 'GPIO46', 'GPIO9', 'GPIO10', 'GPIO11', 'GPIO12', 'GPIO13', 'GPIO14', '5V', 'GND_1'];
const ESP_J3 = ['GND_2', 'TX', 'RX', 'GPIO1', 'GPIO2', 'GPIO42', 'GPIO41', 'GPIO40', 'GPIO39', 'GPIO38', 'GPIO37',
  'GPIO36', 'GPIO35', 'GPIO0', 'GPIO45', 'GPIO48', 'GPIO47', 'GPIO21', 'GPIO20', 'GPIO19', 'GND_3', 'GND_4'];
const MPU_ORDER = ['VCC', 'GND', 'SCL', 'SDA', 'XDA', 'XCL', 'AD0', 'INT'];
const TRACO_ORDER = ['1', '2', '3'];
const CAN_ORDER = ['3.3V', 'GND', 'CAN RX', 'CAN TX'];
// Lead distance in mm that the part can be bent to: [min, max].
const LEAD_SPAN_MM = { D1: [9, 20], D2: [12, 25], D3: [7, 20], R1: [9, 20], R2: [9, 20], C1: [2.5, 6], C2: [2.5, 7.7] };
const BAND_PINS = { D1: 'K', D2: 'K', D3: 'K', C1: '-', U1: '1' };
// Real part size in mm [across the strips, along the strips]. A body drawn smaller would hide a collision.
const MIN_BODY_MM = {
  ESP32: [62.7, 25.4], J_IN: [10.1, 8], D1: [5.2, 2.4], D2: [9, 3.5], C1: [10, 10], U1: [11.7, 7.5], JP1: [5, 2.5],
  R1: [6.3, 2.4], R2: [6.3, 2.4], D3: [4, 1.9], C2: [5, 2], J_CAN: [10, 2.5], M_CAN: [27.5, 11], J_MPU: [21, 16], J_SD: [10, 2.5], J_SDP: [5, 2.5],
};
// Parts that may stick out, in grid steps beyond the board edge at strip 1 / strip 36.
const OVERHANG = { J_IN: { start: 0.5 }, ESP32: { end: 1.5 } };
const CASE_INSIDE_MM = { length: 97, width: 73 }; // calculated from the outside size, not measured
const MOUNT_RADIUS_MM = 3; // spacer or screw head
const MAX_STRIPS = 36;
const MAX_HOLES = 26;
const PLUGGED_CLEARANCE_MM = 8; // free height below a module on female headers
const HIGH_VOLTAGE_NETS = ['12V_IN', '12V_PROT'];

const key = (p) => `${p.strip}/${p.hole}`;
const at = (p) => `Streifen ${p.strip}, Loch ${p.hole}`;

class UnionFind {
  parent = new Map();
  find(x) {
    if (!this.parent.has(x)) this.parent.set(x, x);
    const up = this.parent.get(x);
    if (up === x) return x;
    const root = this.find(up);
    this.parent.set(x, root);
    return root;
  }
  join(a, b) { this.parent.set(this.find(a), this.find(b)); }
}

/** Splits every strip at its cuts. The cut hole itself has no copper. */
function buildSegments(board, cuts) {
  const segmentAt = new Map(); // "strip/hole" -> segment id
  const segments = new Map(); // segment id -> {strip, from, to}
  const cutSet = new Set(cuts.map(key));
  for (let strip = 1; strip <= board.strips; strip++) {
    let current = null;
    for (let hole = 1; hole <= board.holes; hole++) {
      if (cutSet.has(`${strip}/${hole}`)) { current = null; continue; }
      if (!current) {
        current = { id: `${strip}:${hole}`, strip, from: hole, to: hole };
        segments.set(current.id, current);
      }
      current.to = hole;
      segmentAt.set(`${strip}/${hole}`, current.id);
    }
  }
  return { segmentAt, segments };
}

const overlaps = (a, b) => a.stripFrom < b.stripTo && b.stripFrom < a.stripTo && a.holeFrom < b.holeTo && b.holeFrom < a.holeTo;

function segmentsCross(a, b, c, d) {
  const side = (p, q, r) => Math.sign((q.strip - p.strip) * (r.hole - p.hole) - (q.hole - p.hole) * (r.strip - p.strip));
  const onLine = (p, q, r) => side(p, q, r) === 0
    && Math.min(p.strip, q.strip) <= r.strip && r.strip <= Math.max(p.strip, q.strip)
    && Math.min(p.hole, q.hole) <= r.hole && r.hole <= Math.max(p.hole, q.hole);
  if (onLine(a, b, c) || onLine(a, b, d) || onLine(c, d, a) || onLine(c, d, b)) return true;
  return side(a, b, c) !== side(a, b, d) && side(c, d, a) !== side(c, d, b);
}

/** Distance in grid steps from a point to the nearest edge of a body, 0 when inside. */
const distanceToBody = (p, b) => Math.hypot(
  Math.max(b.stripFrom - p.strip, 0, p.strip - b.stripTo), Math.max(b.holeFrom - p.hole, 0, p.hole - b.holeTo));

function lineHitsBody(a, b, body) {
  const corners = [
    { strip: body.stripFrom, hole: body.holeFrom }, { strip: body.stripFrom, hole: body.holeTo },
    { strip: body.stripTo, hole: body.holeTo }, { strip: body.stripTo, hole: body.holeFrom }];
  const inside = (p) => p.strip > body.stripFrom && p.strip < body.stripTo && p.hole > body.holeFrom && p.hole < body.holeTo;
  return inside(a) || inside(b) || corners.some((c, i) => segmentsCross(a, b, c, corners[(i + 1) % 4]));
}

/** Returns a list of German error messages; empty means the layout is correct. */
export function checkLayout(plan) {
  const errors = [];
  const { board, components, bridges, cuts } = plan;
  const mountingHoles = plan.mountingHoles ?? [];
  const pins = components.flatMap((c) => c.pins.map((p) => ({ ...p, id: `${c.id}.${p.name}`, component: c.id })));
  const pinById = new Map(pins.map((p) => [p.id, p]));

  // --- board and grid ---
  if (board.strips > MAX_STRIPS || board.holes > MAX_HOLES) errors.push(`Platine größer als ${MAX_STRIPS} x ${MAX_HOLES}.`);
  const onBoard = (p) => Number.isInteger(p.strip) && Number.isInteger(p.hole)
    && p.strip >= 1 && p.strip <= board.strips && p.hole >= 1 && p.hole <= board.holes;
  const leads = [
    ...pins.map((p) => ({ ...p, what: `Pin ${p.id}` })),
    ...bridges.flatMap((b) => [{ ...b.from, what: `Brücke ${b.id} Anfang` }, { ...b.to, what: `Brücke ${b.id} Ende` }])];
  for (const p of [...leads, ...cuts.map((c) => ({ ...c, what: 'Trennstelle' })), ...mountingHoles.map((m) => ({ ...m, what: 'Schraubenloch' }))]) {
    if (!onBoard(p)) errors.push(`${p.what} liegt nicht auf dem Raster der Platine (${at(p)}).`);
  }
  const used = new Map();
  for (const p of leads) {
    if (used.has(key(p))) errors.push(`Loch doppelt belegt (${at(p)}): ${used.get(key(p))} und ${p.what}.`);
    else used.set(key(p), p.what);
  }
  const seenCuts = new Set();
  for (const c of cuts) {
    if (used.has(key(c))) errors.push(`Trennstelle auf belegtem Loch (${at(c)}): ${used.get(key(c))}.`);
    if (seenCuts.has(key(c))) errors.push(`Trennstelle doppelt eingetragen (${at(c)}).`);
    seenCuts.add(key(c));
  }

  // --- connectivity from copper, cuts and bridges only ---
  const { segmentAt, segments } = buildSegments(board, [...cuts, ...mountingHoles]); // a drilled hole removes copper too
  const uf = new UnionFind();
  for (const id of segments.keys()) uf.find(id);
  for (const b of bridges) {
    const from = segmentAt.get(key(b.from));
    const to = segmentAt.get(key(b.to));
    if (!from || !to) { errors.push(`Brücke ${b.id} endet ohne Kupfer.`); continue; }
    if (uf.find(from) === uf.find(to)) errors.push(`Brücke ${b.id} ist überflüssig, beide Enden sind schon verbunden.`);
    uf.join(from, to);
  }
  const groupOf = (p) => { const s = segmentAt.get(key(p)); return s ? uf.find(s) : `none:${key(p)}`; };

  // --- compare with the independent expected netlist ---
  const expectedNetOf = new Map();
  for (const [net, ids] of Object.entries(EXPECTED_NETS)) {
    for (const id of ids) {
      if (expectedNetOf.has(id)) errors.push(`Sollliste nennt ${id} doppelt.`);
      expectedNetOf.set(id, net);
    }
  }
  for (const id of EXPECTED_UNCONNECTED) {
    if (expectedNetOf.has(id)) errors.push(`Sollliste nennt ${id} doppelt.`);
    expectedNetOf.set(id, `frei (${id})`);
  }
  for (const id of expectedNetOf.keys()) if (!pinById.has(id)) errors.push(`Pin ${id} fehlt im Plan.`);
  for (const p of pins) if (!expectedNetOf.has(p.id)) errors.push(`Pin ${p.id} steht nicht in der Sollliste.`);

  for (const [net, ids] of Object.entries(EXPECTED_NETS)) {
    const islands = new Map();
    for (const id of ids) {
      if (!pinById.has(id)) continue;
      const g = groupOf(pinById.get(id));
      islands.set(g, [...(islands.get(g) ?? []), id]);
    }
    if (islands.size > 1) errors.push(`Verbindung fehlt in ${net}: ${[...islands.values()].map((x) => `[${x.join(', ')}]`).join(' hängt nicht an ')}.`);
  }
  const groups = new Map();
  for (const p of pins) { const g = groupOf(p); groups.set(g, [...(groups.get(g) ?? []), p]); }
  for (const members of groups.values()) {
    const nets = new Set(members.map((p) => expectedNetOf.get(p.id)));
    if (nets.size > 1) errors.push(`Kurzschluss zwischen ${[...nets].join(' und ')}: ${members.map((p) => p.id).join(', ')}.`);
  }
  // Same check per single piece of copper, so the message names the exact place.
  const pinsOnSegment = new Map();
  for (const p of pins) { const s = segmentAt.get(key(p)); if (s) pinsOnSegment.set(s, [...(pinsOnSegment.get(s) ?? []), p]); }
  for (const [id, members] of pinsOnSegment) {
    if (new Set(members.map((p) => expectedNetOf.get(p.id))).size > 1) {
      const s = segments.get(id);
      errors.push(`Fremde Pins auf demselben Kupferstück (Streifen ${s.strip}, Loch ${s.from} bis ${s.to}): ${members.map((p) => p.id).join(', ')}.`);
    }
  }

  // --- labels in the JSON must tell the same story ---
  // Only meaningful with correct copper, otherwise every label would be reported too.
  if (errors.length) return errors;
  const netOfGroup = new Map();
  for (const [g, members] of groups) netOfGroup.set(g, expectedNetOf.get(members[0].id));
  for (const p of pins) {
    const expected = expectedNetOf.get(p.id);
    if (expected && (p.net ?? `frei (${p.id})`) !== expected) errors.push(`Pin ${p.id} ist mit Netz ${p.net} beschriftet, erwartet ist ${expected}.`);
  }
  for (const b of bridges) {
    if (segmentAt.has(key(b.from)) && netOfGroup.get(groupOf(b.from)) !== b.net) errors.push(`Brücke ${b.id} ist mit Netz ${b.net} beschriftet, liegt aber auf ${netOfGroup.get(groupOf(b.from)) ?? 'keinem Netz'}.`);
  }
  const listed = plan.nets.map((n) => n.id).sort().join();
  if (listed !== Object.keys(EXPECTED_NETS).sort().join()) errors.push('Die Liste nets im Plan passt nicht zur Sollliste.');

  // --- 12 V never directly beside anything but ground or free copper ---
  const netOfSegment = (id) => netOfGroup.get(uf.find(id));
  for (const a of segments.values()) {
    if (!HIGH_VOLTAGE_NETS.includes(netOfSegment(a.id))) continue;
    for (const b of segments.values()) {
      if (Math.abs(a.strip - b.strip) !== 1 || a.from > b.to || b.from > a.to) continue;
      const other = netOfSegment(b.id);
      if (other && other !== 'GND' && !HIGH_VOLTAGE_NETS.includes(other)) errors.push(`12 V (Streifen ${a.strip}) liegt direkt neben ${other} (Streifen ${b.strip}).`);
    }
  }

  // --- footprints and polarity ---
  const requireRow = (component, names, label, step) => {
    const row = names.map((n) => pinById.get(`${component}.${n}`));
    if (row.some((p) => !p)) return;
    row.forEach((p, i) => {
      if (p.hole !== row[0].hole || p.strip !== row[0].strip + i * step) errors.push(`${label}: Pin ${p.name} passt nicht zur echten Reihenfolge der Anschlüsse.`);
    });
  };
  requireRow('ESP32', ESP_J1, 'ESP32 linke Reihe', 1);
  requireRow('ESP32', ESP_J3, 'ESP32 rechte Reihe', 1);
  requireRow('J_MPU', MPU_ORDER, 'GY-521', -1);
  requireRow('U1', TRACO_ORDER, 'Traco', 1);
  requireRow('J_CAN', CAN_ORDER, 'CAN-Anschluss', -1);
  const j1 = pinById.get('ESP32.3V3_1');
  const j3 = pinById.get('ESP32.GND_2');
  if (j1 && j3) {
    if (![9, 10, 11].includes(j3.hole - j1.hole) || j3.strip !== j1.strip) errors.push(`ESP32: Abstand der Stiftreihen ist ${j3.hole - j1.hole} Raster, möglich sind 9, 10 oder 11.`);
  }
  for (const [id, [min, max]] of Object.entries(LEAD_SPAN_MM)) {
    const c = components.find((x) => x.id === id);
    if (!c || c.pins.length !== 2) { errors.push(`Bauteil ${id} fehlt oder hat nicht zwei Beine.`); continue; }
    const mm = Math.hypot(c.pins[0].strip - c.pins[1].strip, c.pins[0].hole - c.pins[1].hole) * board.pitchMm;
    if (mm < min || mm > max) errors.push(`${id}: Beinabstand ${mm.toFixed(1)} mm passt nicht zum Bauteil (${min} bis ${max} mm).`);
  }
  for (const [id, pinName] of Object.entries(BAND_PINS)) {
    const pin = pinById.get(`${id}.${pinName}`);
    const mark = components.find((x) => x.id === id)?.marks.find((m) => m.pin);
    if (!pin || !mark || mark.pin !== pinName || key(mark) !== key(pin)) errors.push(`${id}: Markierung für Ring, Minus oder Punkt sitzt nicht an Pin ${pinName}.`);
  }

  // --- space ---
  for (const c of components) {
    const b = c.body;
    const { start = 0, end = 0 } = OVERHANG[c.id] ?? {};
    const outside = b.stripFrom < 0.5 - start || b.stripTo > board.strips + 0.5 + end
      || b.holeFrom < 0.5 || b.holeTo > board.holes + 0.5 + (c.id === 'ESP32' ? 0.5 : 0);
    if (outside) errors.push(`Bauteil ${c.id} ragt über die Platine.`);
    const real = MIN_BODY_MM[c.id];
    const drawn = [(b.stripTo - b.stripFrom) * board.pitchMm, (b.holeTo - b.holeFrom) * board.pitchMm];
    if (!real) errors.push(`Für Bauteil ${c.id} fehlt die echte Größe.`);
    else if (drawn[0] < real[0] - 0.05 || drawn[1] < real[1] - 0.05) errors.push(`Bauteil ${c.id} ist zu klein gezeichnet: ${drawn.map((x) => x.toFixed(1)).join(' x ')} mm, echt ${real.join(' x ')} mm.`);
  }
  const extent = (from, to, size) => (Math.max(size + 0.5, ...components.map((c) => c.body[to])) - Math.min(0.5, ...components.map((c) => c.body[from]))) * board.pitchMm;
  const length = extent('stripFrom', 'stripTo', board.strips);
  const width = extent('holeFrom', 'holeTo', board.holes);
  if (length > CASE_INSIDE_MM.length || width > CASE_INSIDE_MM.width) errors.push(`Aufbau ${length.toFixed(1)} x ${width.toFixed(1)} mm passt nicht ins Gehäuse.`);
  // Screws: no part, wire or live strip (other than ground) under the screw head or spacer.
  for (const m of mountingHoles) {
    const radius = MOUNT_RADIUS_MM / board.pitchMm;
    const near = (p) => Math.hypot(p.strip - m.strip, p.hole - m.hole) < radius + 0.4;
    const area = { stripFrom: m.strip - radius, stripTo: m.strip + radius, holeFrom: m.hole - radius, holeTo: m.hole + radius };
    for (const p of leads) if (near(p)) errors.push(`Schraubenloch (${at(m)}) liegt zu nah an ${p.what}.`);
    for (const c of components) if (distanceToBody(m, c.body) < radius) errors.push(`Schraubenloch (${at(m)}) liegt unter Bauteil ${c.id}.`);
    for (const b of bridges) if (lineHitsBody(b.from, b.to, area)) errors.push(`Brücke ${b.id} läuft über das Schraubenloch (${at(m)}).`);
    for (let strip = 1; strip <= board.strips; strip++) {
      if (Math.abs(strip - m.strip) * board.pitchMm - 1.15 >= MOUNT_RADIUS_MM) continue; // 1.15 mm = half a copper strip
      for (const hole of [m.hole - 1, m.hole, m.hole + 1]) {
        const s = segmentAt.get(`${strip}/${hole}`);
        const net = s && netOfSegment(s);
        if (net && net !== 'GND' && !net.startsWith('frei')) { errors.push(`Schraube (${at(m)}) könnte Streifen ${strip} (${net}) berühren.`); break; }
      }
    }
  }
  for (let i = 0; i < components.length; i++) {
    for (let k = i + 1; k < components.length; k++) {
      const [a, b] = [components[i], components[k]];
      if (!overlaps(a.body, b.body)) continue;
      if (a.mount !== b.mount) {
        const flat = a.mount === 'flat' ? a : b;
        if (flat.heightMm <= PLUGGED_CLEARANCE_MM) continue;
      }
      errors.push(`Bauteile ${a.id} und ${b.id} überdecken sich.`);
    }
  }
  bridges.forEach((b, i) => {
    for (const other of bridges.slice(i + 1)) if (segmentsCross(b.from, b.to, other.from, other.to)) errors.push(`Brücken ${b.id} und ${other.id} kreuzen sich.`);
    for (const p of pins) if (segmentsCross(b.from, b.to, p, p)) errors.push(`Brücke ${b.id} läuft über Pin ${p.id}.`);
    for (const c of components) if (c.mount === 'flat' && lineHitsBody(b.from, b.to, c.body)) errors.push(`Brücke ${b.id} läuft unter Bauteil ${c.id} durch.`);
  });

  // --- build order mentions every part ---
  const mentioned = new Set(plan.buildSteps.flatMap((s) => s.parts));
  for (const id of [...components.map((c) => c.id), ...bridges.map((b) => b.id)]) if (!mentioned.has(id)) errors.push(`${id} kommt in keinem Bauschritt vor.`);
  for (const id of mentioned) if (!components.some((c) => c.id === id) && !bridges.some((b) => b.id === id)) errors.push(`Bauschritt nennt unbekanntes Teil ${id}.`);
  plan.buildSteps.forEach((s, i) => { if (s.step !== i + 1 || !s.check?.measure || !s.check?.expected) errors.push(`Bauschritt ${i + 1} ist unvollständig.`); });

  for (const r of plan.reserved ?? []) {
    const p = pinById.get(`${r.component}.${r.pin}`);
    if (!p || p.net !== null || p.strip !== r.strip) errors.push(`Reservierung ${r.pin} passt nicht zum Plan.`);
  }
  return errors;
}

/** Moves only the right ESP32 header, as the owner would do on a wider board. */
function withRowSpacing(plan, variant) {
  const copy = structuredClone(plan);
  const esp = copy.components.find((c) => c.id === 'ESP32');
  const shift = variant.j3Hole - esp.pins.find((p) => p.row === 'J3').hole;
  for (const p of esp.pins) if (p.row === 'J3') p.hole += shift;
  esp.body.holeTo += shift;
  return copy;
}

// ---------------------------------------------------------------------------
// Self-tests: break the plan on purpose. The checker must complain each time.
// ---------------------------------------------------------------------------
function selfTests(plan) {
  const results = [];
  const probe = (name, change, expected) => {
    const copy = structuredClone(plan);
    change(copy);
    const errors = checkLayout(copy);
    results.push({ name, ok: errors.some((e) => expected.test(e)), first: errors.find((e) => expected.test(e)) ?? errors[0] ?? 'nichts bemerkt' });
  };
  const pin = (p, c, n) => p.components.find((x) => x.id === c).pins.find((x) => x.name === n);
  const swap = (p, c, a, b) => {
    const [x, y] = [pin(p, c, a), pin(p, c, b)];
    [x.strip, x.hole, y.strip, y.hole] = [y.strip, y.hole, x.strip, x.hole];
  };

  plan.cuts.forEach((c, i) => probe(`Trennstelle ${at(c)} vergessen`, (p) => p.cuts.splice(i, 1), /Kurzschluss/));
  plan.bridges.forEach((b, i) => probe(`Brücke ${b.id} vergessen`, (p) => p.bridges.splice(i, 1), /Verbindung fehlt/));
  plan.components.forEach((c, ci) => c.pins.forEach((q, qi) => {
    if (q.net === null) return;
    probe(`Pin ${c.id}.${q.name} einen Streifen daneben`, (p) => {
      const moved = p.components[ci].pins[qi];
      moved.strip += moved.strip === p.board.strips ? -1 : 1;
    }, /Verbindung fehlt|Kurzschluss/);
  }));
  probe('Brücke B8 einen Streifen daneben', (p) => { p.bridges.find((b) => b.id === 'B8').to.strip = 20; }, /Kurzschluss/);
  probe('1N5819 verkehrt herum', (p) => swap(p, 'D1', 'A', 'K'), /Kurzschluss|Verbindung fehlt/);
  probe('P6KE24A verkehrt herum', (p) => swap(p, 'D2', 'A', 'K'), /Kurzschluss|Verbindung fehlt/);
  probe('Elko verkehrt herum', (p) => swap(p, 'C1', '+', '-'), /Kurzschluss|Verbindung fehlt/);
  probe('Traco um 180 Grad gedreht', (p) => swap(p, 'U1', '1', '3'), /Kurzschluss|Verbindung fehlt/);
  probe('CAN TX und CAN RX vertauscht', (p) => swap(p, 'J_CAN', 'CAN TX', 'CAN RX'), /Kurzschluss/);
  probe('Ring der P6KE24A falsch gezeichnet', (p) => { p.components.find((c) => c.id === 'D2').marks[0].strip = 1; }, /Markierung/);
  probe('Zwei Drähte in einem Loch', (p) => { p.bridges[1].from = { ...p.bridges[0].to }; }, /doppelt belegt/);
  probe('Trennstelle auf einem Pin', (p) => p.cuts.push({ strip: 7, hole: 9 }), /belegtem Loch/);
  probe('Pin außerhalb der Platine', (p) => { pin(p, 'J_IN', 'GND').strip = 0; }, /nicht auf dem Raster/);
  probe('Bauteile übereinander', (p) => { const c = p.components.find((x) => x.id === 'C1'); c.body.holeFrom += 2; c.body.holeTo += 2; }, /überdecken sich/);
  probe('Schraubklemme zu klein gezeichnet', (p) => { p.components.find((c) => c.id === 'J_IN').body.stripTo = 3; }, /zu klein gezeichnet/);
  probe('ESP32 ragt zu weit heraus', (p) => { p.components.find((c) => c.id === 'ESP32').body.stripTo = 39; }, /ragt über|passt nicht ins Gehäuse/);
  probe('Schraube neben einer Signalleitung', (p) => { p.mountingHoles[2].strip = 27; }, /könnte Streifen/);
  probe('Schraube unter einem Bauteil', (p) => { p.mountingHoles[0].hole = 9; }, /unter Bauteil/);
  probe('Schraubenloch trennt eine Leitung', (p) => { p.mountingHoles[2] = { strip: 32, hole: 9 }; }, /Verbindung fehlt/);
  probe('Platine zu groß', (p) => { p.board.strips = 37; }, /größer als/);
  probe('Falsches Netz im Plan', (p) => { pin(p, 'J_MPU', 'VCC').net = '5V_ESP'; }, /beschriftet/);
  probe('Reihenabstand 8 Raster', (p) => { p.components.find((c) => c.id === 'ESP32').pins.forEach((q) => { if (q.row === 'J3') q.hole -= 1; }); }, /Abstand der Stiftreihen/);
  return results;
}

function main() {
  const file = process.argv.slice(2).find((a) => !a.startsWith('--')) ?? fileURLToPath(new URL('./platine.json', import.meta.url));
  const plan = JSON.parse(readFileSync(file, 'utf8'));
  let failed = false;

  const pinCount = plan.components.reduce((n, c) => n + c.pins.length, 0);
  console.log(`Platine: ${plan.board.strips} Streifen x ${plan.board.holes} Löcher, ${pinCount} Pins, ${plan.bridges.length} Brücken, ${plan.cuts.length} Trennstellen\n`);

  const errors = checkLayout(plan);
  if (errors.length) { failed = true; console.log(`FEHLER im Plan (${errors.length}):`); errors.forEach((e) => console.log(`  - ${e}`)); }
  else console.log(`OK      Plan: ${Object.keys(EXPECTED_NETS).length} Verbindungen vollständig, kein Kurzschluss, kein Loch doppelt belegt`);

  for (const v of errors.length ? [] : plan.rowSpacingVariants) {
    const variantErrors = checkLayout(withRowSpacing(plan, v));
    if (variantErrors.length) failed = true;
    console.log(`${variantErrors.length ? 'FEHLER ' : 'OK     '} Reihenabstand ${String(v.mm).replace('.', ',')} mm, rechte Buchsenleiste in Loch ${v.j3Hole}`);
    variantErrors.forEach((e) => console.log(`  - ${e}`));
  }

  if (errors.length) console.log('\nWeitere Prüfungen und Selbsttests übersprungen, erst den Plan korrigieren.');
  else {
    const tests = selfTests(plan);
    const missed = tests.filter((t) => !t.ok);
    if (missed.length) failed = true;
    console.log(`${missed.length ? 'FEHLER ' : 'OK     '} Selbsttests: ${tests.length - missed.length} von ${tests.length} absichtlich eingebauten Fehlern erkannt`);
    missed.forEach((t) => console.log(`  - nicht erkannt: ${t.name} (${t.first})`));
    const show = process.argv.includes('--details') ? tests : tests.filter((t) => /^(Trennstelle Streifen 20|Brücke B3 v|Pin J_CAN\.CAN TX|Traco um)/.test(t.name));
    show.forEach((t) => console.log(`          ${t.name}: ${t.first}`));
  }
  console.log(failed ? '\nErgebnis: NICHT bauen.' : '\nErgebnis: Der Plan ist in sich stimmig.');
  console.log('Nicht geprüft: ob die echten Teile diese Maße und Beschriftungen haben. Vor dem Löten nachmessen.');
  process.exitCode = failed ? 1 : 0;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) main();
