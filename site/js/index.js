{
const { esp, can, obd } = Parts, $ = s => document.querySelector(s);
const store = { get() { try { return JSON.parse(localStorage.getItem('gl-teile')) || {} } catch { return {} } }, set(v) { try { localStorage.setItem('gl-teile', JSON.stringify(v)) } catch {} } };

// [id, Menge, Name, wofür]
const groups = [
  ['Schon bestellt', 'Für Selbsttest und Schreibtisch.', [
    ['esp2', '1', 'ESP32-S3-DevKitC-1 N16R8', 'Das zweite Board. Es spielt am Schreibtisch den Golf.'],
    ['dupont', '1 Satz', 'Dupont-Kabel, Buchse auf Buchse, 20 cm', 'Verbindet ESP32 und CAN-Modul ohne Löten.']]],
  ['Für Schreibtisch und Auto', 'Kleinkram, den du vielleicht schon in der Schublade hast.', [
    ['usb', '2', 'USB-Kabel, das Daten überträgt', 'Am Schreibtisch hängen beide Boards gleichzeitig am Laptop. Reine Ladekabel gehen nicht.'],
    ['zange', '1', 'Abisolierzange und Seitenschneider', 'Zum Abschneiden und Abisolieren der Litzen.'],
    ['schraub', '1', 'Kleiner Schlitzschraubendreher, etwa 2,5 mm', 'Für die Schraubklemmen an den CAN-Modulen.'],
    ['band', '1', 'Isolierband und Klebeband zum Beschriften', 'Adern festkleben, Boards und Module kennzeichnen.'],
    ['litze', '1 Satz', 'Litze 0,35 bis 0,5 mm², mehrere Farben', 'Am Schreibtisch zwei kurze Stücke zwischen den CAN-Modulen, später die Leitungen im Gehäuse.'],
    ['wago', '2', 'Verbindungsklemme mit Hebel, 5-fach (z. B. Wago 221-415)', 'Führt die Masse-Leitungen zusammen.'],
    ['schrumpf', '1 Satz', 'Schrumpfschlauch, 1,5 bis 6 mm', 'Isoliert Pin 16 und alle unbenutzten Adern.'],
    ['r120', '1', 'Widerstand 120 Ω, 0,25 W', 'Nur nötig, wenn sich der Abschluss an einem der beiden Module nicht einschalten lässt.']]],
  ['Vor dem Löten', 'Eilt nicht. Erst bestellen, wenn aus dem Auto echte Werte kommen.', [
    ['zinn', '1', 'Lötzinn mit Flussmittel, etwa 0,8 mm', 'Ohne Flussmittel verläuft das Zinn auf dem Kupfer nicht.'],
    ['bohrer', '1 Satz', 'Bohrer 1,2 mm, 3 mm und 3,2 mm', 'Größere Löcher für die Schraubklemme, Streifen trennen, Schraubenlöcher.'],
    ['maschine', '1', 'Bohrmaschine oder Akkuschrauber', 'Für die Löcher in Platine und Gehäuse.'],
    ['saege', '1', 'Feine Säge oder Cutter mit Lineal', 'Platine zuschneiden und den Reihenabstand am ESP32 messen.'],
    ['r100k', '1', 'Widerstand 100 kΩ, 1 %, 0,25 W', 'Oberer Teil des Spannungsteilers für die Batteriemessung.'],
    ['r22k', '1', 'Widerstand 22 kΩ, 1 %, 0,25 W', 'Unterer Teil des Spannungsteilers.'],
    ['c100n', '1', 'Keramikkondensator 100 nF, 50 V, bedrahtet', 'Beruhigt die Batteriemessung.'],
    ['bat43', '1', 'Schottky-Diode BAT43', 'Schützt den Messeingang des ESP32.'],
    ['bl22', '2', 'Buchsenleiste 22-polig, Raster 2,54 mm', 'Der ESP32 bleibt steckbar.'],
    ['bl8', '1', 'Buchsenleiste 8-polig, Raster 2,54 mm', 'Für den Beschleunigungssensor GY-521.'],
    ['sl', '1', 'Stiftleiste, Raster 2,54 mm, zum Abbrechen', 'Anschlüsse für die Speicherkarte und die Steckbrücke.'],
    ['jmp', '2', 'Steckbrücken (Jumper), Raster 2,54 mm', 'Trennt die 5 V, sobald USB steckt.'],
    ['klemme', '1', 'Schraubklemme 2-polig, Raster 5,08 mm', 'Eingang für 12 V und Masse.'],
    ['draht', '1 Satz', 'Isolierter Schaltdraht 0,5 mm, starr', 'Für die zwölf Drahtbrücken auf der Platine.'],
    ['si', '5', 'Mini-Flachsicherung 1 A', 'Ersatz, falls auf der vorhandenen etwas anderes als 1 steht.'],
    ['netz', '1', '12-V-Steckernetzteil, ab 0,5 A', 'Zum Testen der Platine, falls du kein Labornetzteil hast.'],
    ['buchse', '1', 'Hohlbuchse mit Schraubklemmen, passend zum Netzteil', 'Damit kommst du ohne Schneiden an Plus und Minus.'],
    ['neunv', '1', '9-V-Block mit Anschlussclip', 'Für das allererste Einschalten, er liefert nur wenig Strom.'],
    ['befest', '1 Satz', 'Abstandshalter und Schrauben M3, Schaumstoff, Schaumklebeband, Kabelbinder', 'Damit im Auto nichts wackelt.']]]
];
const have = ['ESP32-S3-DevKitC-1 N16R8', 'Zwei CAN-Module SN65HVD230', 'Spannungswandler Traco TSR 1-2450', 'Beschleunigungssensor GY-521', 'microSD-Modul und SanDisk 32 GB', 'OBD2-Splitter mit Schalter', 'Sicherungen mit Halter (Aufdruck prüfen, dort muss 1 stehen)', 'Dioden 1N5819 und P6KE24A', 'Elko 100 µF / 50 V', 'Streifenrasterplatine 160 × 100 mm', 'Gehäuse 100 × 76 × 40 mm', 'Lötkolben, Multimeter, Entlötlitze'];

const on = store.get();
$('#list').innerHTML = groups.map(([t, d, it]) => `<div class="grp"><header><h3>${t}</h3><p>${d}</p></header><ul class="items">${it.map(([id, q, n, w]) =>
  `<li><input class="check" type="checkbox" id="t-${id}" ${on[id] ? 'checked' : ''}><label for="t-${id}"><b>${n} <span class="q">· ${q}</span></b><span>${w}</span></label></li>`).join('')}</ul></div>`).join('')
  + `<div class="grp"><header><h3>Schon da</h3><p>Von deiner ersten Bestellung.</p></header><ul class="have">${have.map(h => `<li>${h}</li>`).join('')}</ul></div>`
  + `<div class="grp"><header><h3>Vielleicht später</h3><p>Entscheidet sich nach den ersten Messungen.</p></header><ul class="have" style="columns:1"><li>microSD-Modul für 3,3 V, falls das vorhandene bei abgestelltem Auto zu viel Strom zieht. Es darf nicht an den 5-V-Stift der Platine.</li><li>Schalttransistoren zum Stromsparen</li></ul></div>`;
const all = groups.flatMap(g => g[2]);
function count() { const n = all.filter(i => !on[i[0]]).length; $('#count').textContent = n ? `${n} von ${all.length} Teilen offen` : 'Alles da.'; $('#copy').disabled = !n; }
$('#list').addEventListener('change', e => { on[e.target.id.slice(2)] = e.target.checked; store.set(on); count(); });
let tt; const toast = m => { const t = $('#toast'); t.textContent = m; t.classList.add('on'); clearTimeout(tt); tt = setTimeout(() => t.classList.remove('on'), 2200); };
$('#copy').onclick = async () => {
  const txt = groups.map(([t, , it]) => [t, it.filter(i => !on[i[0]])]).filter(g => g[1].length).map(([t, it]) => t + '\n' + it.map(i => `- ${i[1]} × ${i[2]}`.replace('Satz ×', 'Satz')).join('\n')).join('\n\n');
  try { await navigator.clipboard.writeText(txt); toast('Liste kopiert'); }
  catch { const a = document.createElement('textarea'); a.value = txt; document.body.append(a); a.select(); const ok = document.execCommand('copy'); a.remove(); toast(ok ? 'Liste kopiert' : 'Kopieren hat nicht geklappt'); }
};
count();

// Kopfbild: Stecker, Dongle, iPhone. Auf schmalen Bildschirmen untereinander.
const narrow = matchMedia('(max-width:640px)'), still = matchMedia('(prefers-reduced-motion:reduce)').matches;
function box(x, y) {
  return `<g transform="translate(${x} ${y})"><rect width="350" height="266" rx="20" fill="#26272b"/><rect x="9" y="9" width="332" height="248" rx="13" fill="#37383d"/>
    ${[[24, 24], [326, 24], [24, 242], [326, 242]].map(([a, b]) => `<circle cx="${a}" cy="${b}" r="8" fill="#26272b"/><circle cx="${a}" cy="${b}" r="4.500" fill="#8f9197"/>`).join('')}
    <rect x="46" y="22" width="258" height="222" rx="3" fill="#dcb988"/>${Array.from({ length: 10 }, (_, i) => `<path d="M50 ${36 + i * 21.500}h250" stroke="#cfa56e" stroke-width="13"/>`).join('')}
    <g transform="translate(284 34) rotate(90) scale(.385)">${esp.draw({ x: 40, y: 0 })}</g>
    <g transform="translate(62 40) scale(.62)">${can.draw({ x: 14, y: 236 + 0, rot: 0 }).replace('translate(14 236) rotate(0)', 'translate(124 236) rotate(180)')}</g>
    <rect x="70" y="198" width="40" height="34" rx="3" fill="#1d1d1f"/><circle cx="142" cy="214" r="17" fill="#23365e"/></g>`;
}
function scene() {
  const n = narrow.matches, pw = n ? 236 : 226, ph = pw * 812 / 393;
  const path = n ? 'M180 80C180 175 195 170 195 250' : 'M196 236H460';
  const cable = n ? 'M180 110C180 175 195 170 195 222' : 'M200 236H412', bx = n ? [20, 216] : [404, 104], px = n ? 77 : 850, py = n ? 590 : 6;
  const phone = `<g transform="translate(${px} ${py})"><rect x="-8" y="-8" width="${pw + 16}" height="${ph + 16}" rx="42" fill="#0b0b0c"/><rect x="-9" y="-9" width="${pw + 18}" height="${ph + 18}" rx="43" fill="none" stroke="#6a6a70" stroke-width="1.500"/><image href="img/app-live.webp" width="${pw}" height="${ph}" clip-path="inset(0 round 34px)"/></g>`;
  const ble = n ? `<g class="ble" transform="translate(195 520) rotate(90)">` : `<g class="ble" transform="translate(782 236)">`;
  $('#scene').innerHTML = `<svg viewBox="${n ? '0 0 390 1090' : '0 0 1080 490'}"><path d="${cable}" fill="none" stroke-width="17" stroke-linecap="round" style="stroke:light-dark(#3a3b40,#55565c)"/><g class="fr" id="fr"><rect x="-46" y="-13" width="92" height="26" rx="13"/><text id="frt" text-anchor="middle" dominant-baseline="central" y="1">41 0C</text></g><path id="way" d="${path}" fill="none"/>
    <g transform="${n ? 'translate(45 6) scale(.75)' : 'translate(2 192) scale(.7)'}">${obd.draw({ x: 0, y: 0 }, { 4: '#77777d', 5: '#77777d', 6: '#c04a12', 14: '#7445b5', 16: '#b3261e' })}</g>
    ${box(...bx)}${ble}<path d="M0-16a22 22 0 0 1 0 32"/><path d="M16-30a42 42 0 0 1 0 60"/><path d="M32-44a62 62 0 0 1 0 88"/></g>${phone}</svg>`;
}
scene(); narrow.addEventListener('change', scene);
// Abwechselnd Frage hin, Antwort zurück: Drehzahl, Kühlmittel, Tempo
const talk = ['01 0C', '41 0C 1A F8', '01 05', '41 05 81', '01 0D', '41 0D 32'];
const fw = t => t.length * 8.4 + 22;
function frame(t) {
  const cyc = 1500, k = Math.floor(t / cyc) % talk.length, p = t % cyc / cyc, g = $('#fr'), w = $('#way'), txt = talk[k], e = p < .5 ? 2 * p * p : 1 - 2 * (1 - p) ** 2;
  if ($('#frt').textContent !== txt) { $('#frt').textContent = txt; const r = g.querySelector('rect'); r.setAttribute('width', fw(txt)); r.setAttribute('x', -fw(txt) / 2); }
  const l = w.getTotalLength(), q = w.getPointAtLength((k % 2 ? e : 1 - e) * l);
  g.setAttribute('transform', `translate(${q.x} ${q.y})`); g.style.opacity = Math.min(1, p * 9, (1 - p) * 9);
}
if (still) { frame(2250); } else { let vis = true; new IntersectionObserver(x => vis = x[0].isIntersecting).observe($('#scene')); const run = t => { if (vis) frame(t); requestAnimationFrame(run); }; requestAnimationFrame(run); }
}
