#!/usr/bin/env node
// Kopiert platine.json als Skriptdatei in die Projektseite, damit sie auch ohne Server läuft.
// Aufruf nach jeder Änderung am Plan: node hardware/schreibe-seite.mjs
import { readFileSync, writeFileSync } from 'node:fs';
const plan = JSON.parse(readFileSync(new URL('./platine.json', import.meta.url), 'utf8'));
writeFileSync(new URL('../site/js/platine-daten.js', import.meta.url), `window.PLATINE = ${JSON.stringify(plan)};\n`);
