#!/usr/bin/env node
// Generates src/hcukosWebUi.h (gzipped PROGMEM HTML) for hcukOS CYD v0.1.0-beta.3.
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { execFileSync } from "node:child_process";
import os from "node:os";

const DONATE_QR_PATH = "M4 4h1v1h-1zM5 4h1v1h-1zM6 4h1v1h-1zM7 4h1v1h-1zM8 4h1v1h-1zM9 4h1v1h-1zM10 4h1v1h-1zM12 4h1v1h-1zM13 4h1v1h-1zM14 4h1v1h-1zM15 4h1v1h-1zM16 4h1v1h-1zM17 4h1v1h-1zM18 4h1v1h-1zM19 4h1v1h-1zM21 4h1v1h-1zM22 4h1v1h-1zM26 4h1v1h-1zM27 4h1v1h-1zM28 4h1v1h-1zM29 4h1v1h-1zM30 4h1v1h-1zM31 4h1v1h-1zM32 4h1v1h-1zM4 5h1v1h-1zM10 5h1v1h-1zM14 5h1v1h-1zM16 5h1v1h-1zM19 5h1v1h-1zM21 5h1v1h-1zM24 5h1v1h-1zM26 5h1v1h-1zM32 5h1v1h-1zM4 6h1v1h-1zM6 6h1v1h-1zM7 6h1v1h-1zM8 6h1v1h-1zM10 6h1v1h-1zM12 6h1v1h-1zM14 6h1v1h-1zM16 6h1v1h-1zM17 6h1v1h-1zM21 6h1v1h-1zM22 6h1v1h-1zM23 6h1v1h-1zM24 6h1v1h-1zM26 6h1v1h-1zM28 6h1v1h-1zM29 6h1v1h-1zM30 6h1v1h-1zM32 6h1v1h-1zM4 7h1v1h-1zM6 7h1v1h-1zM7 7h1v1h-1zM8 7h1v1h-1zM10 7h1v1h-1zM13 7h1v1h-1zM14 7h1v1h-1zM16 7h1v1h-1zM19 7h1v1h-1zM20 7h1v1h-1zM21 7h1v1h-1zM22 7h1v1h-1zM26 7h1v1h-1zM28 7h1v1h-1zM29 7h1v1h-1zM30 7h1v1h-1zM32 7h1v1h-1zM4 8h1v1h-1zM6 8h1v1h-1zM7 8h1v1h-1zM8 8h1v1h-1zM10 8h1v1h-1zM15 8h1v1h-1zM19 8h1v1h-1zM20 8h1v1h-1zM22 8h1v1h-1zM26 8h1v1h-1zM28 8h1v1h-1zM29 8h1v1h-1zM30 8h1v1h-1zM32 8h1v1h-1zM4 9h1v1h-1zM10 9h1v1h-1zM12 9h1v1h-1zM13 9h1v1h-1zM15 9h1v1h-1zM16 9h1v1h-1zM17 9h1v1h-1zM18 9h1v1h-1zM20 9h1v1h-1zM26 9h1v1h-1zM32 9h1v1h-1zM4 10h1v1h-1zM5 10h1v1h-1zM6 10h1v1h-1zM7 10h1v1h-1zM8 10h1v1h-1zM9 10h1v1h-1zM10 10h1v1h-1zM12 10h1v1h-1zM14 10h1v1h-1zM16 10h1v1h-1zM18 10h1v1h-1zM20 10h1v1h-1zM22 10h1v1h-1zM24 10h1v1h-1zM26 10h1v1h-1zM27 10h1v1h-1zM28 10h1v1h-1zM29 10h1v1h-1zM30 10h1v1h-1zM31 10h1v1h-1zM32 10h1v1h-1zM15 11h1v1h-1zM17 11h1v1h-1zM22 11h1v1h-1zM23 11h1v1h-1zM24 11h1v1h-1zM4 12h1v1h-1zM6 12h1v1h-1zM10 12h1v1h-1zM11 12h1v1h-1zM13 12h1v1h-1zM14 12h1v1h-1zM16 12h1v1h-1zM17 12h1v1h-1zM19 12h1v1h-1zM20 12h1v1h-1zM24 12h1v1h-1zM27 12h1v1h-1zM30 12h1v1h-1zM32 12h1v1h-1zM6 13h1v1h-1zM7 13h1v1h-1zM9 13h1v1h-1zM12 13h1v1h-1zM16 13h1v1h-1zM20 13h1v1h-1zM22 13h1v1h-1zM23 13h1v1h-1zM24 13h1v1h-1zM26 13h1v1h-1zM27 13h1v1h-1zM31 13h1v1h-1zM32 13h1v1h-1zM5 14h1v1h-1zM10 14h1v1h-1zM14 14h1v1h-1zM16 14h1v1h-1zM17 14h1v1h-1zM18 14h1v1h-1zM20 14h1v1h-1zM21 14h1v1h-1zM23 14h1v1h-1zM24 14h1v1h-1zM27 14h1v1h-1zM28 14h1v1h-1zM32 14h1v1h-1zM4 15h1v1h-1zM5 15h1v1h-1zM7 15h1v1h-1zM8 15h1v1h-1zM12 15h1v1h-1zM14 15h1v1h-1zM15 15h1v1h-1zM16 15h1v1h-1zM18 15h1v1h-1zM19 15h1v1h-1zM20 15h1v1h-1zM23 15h1v1h-1zM24 15h1v1h-1zM25 15h1v1h-1zM26 15h1v1h-1zM27 15h1v1h-1zM28 15h1v1h-1zM29 15h1v1h-1zM31 15h1v1h-1zM5 16h1v1h-1zM6 16h1v1h-1zM7 16h1v1h-1zM10 16h1v1h-1zM11 16h1v1h-1zM12 16h1v1h-1zM17 16h1v1h-1zM18 16h1v1h-1zM20 16h1v1h-1zM24 16h1v1h-1zM26 16h1v1h-1zM27 16h1v1h-1zM29 16h1v1h-1zM31 16h1v1h-1zM32 16h1v1h-1zM4 17h1v1h-1zM6 17h1v1h-1zM7 17h1v1h-1zM8 17h1v1h-1zM13 17h1v1h-1zM15 17h1v1h-1zM17 17h1v1h-1zM18 17h1v1h-1zM23 17h1v1h-1zM24 17h1v1h-1zM26 17h1v1h-1zM27 17h1v1h-1zM30 17h1v1h-1zM32 17h1v1h-1zM7 18h1v1h-1zM10 18h1v1h-1zM12 18h1v1h-1zM13 18h1v1h-1zM14 18h1v1h-1zM19 18h1v1h-1zM22 18h1v1h-1zM23 18h1v1h-1zM25 18h1v1h-1zM26 18h1v1h-1zM27 18h1v1h-1zM30 18h1v1h-1zM32 18h1v1h-1zM5 19h1v1h-1zM8 19h1v1h-1zM9 19h1v1h-1zM13 19h1v1h-1zM14 19h1v1h-1zM15 19h1v1h-1zM16 19h1v1h-1zM17 19h1v1h-1zM20 19h1v1h-1zM22 19h1v1h-1zM25 19h1v1h-1zM26 19h1v1h-1zM29 19h1v1h-1zM4 20h1v1h-1zM6 20h1v1h-1zM7 20h1v1h-1zM10 20h1v1h-1zM11 20h1v1h-1zM12 20h1v1h-1zM13 20h1v1h-1zM15 20h1v1h-1zM16 20h1v1h-1zM17 20h1v1h-1zM20 20h1v1h-1zM23 20h1v1h-1zM24 20h1v1h-1zM26 20h1v1h-1zM27 20h1v1h-1zM29 20h1v1h-1zM31 20h1v1h-1zM6 21h1v1h-1zM8 21h1v1h-1zM13 21h1v1h-1zM14 21h1v1h-1zM15 21h1v1h-1zM19 21h1v1h-1zM20 21h1v1h-1zM21 21h1v1h-1zM23 21h1v1h-1zM24 21h1v1h-1zM26 21h1v1h-1zM27 21h1v1h-1zM29 21h1v1h-1zM30 21h1v1h-1zM32 21h1v1h-1zM4 22h1v1h-1zM5 22h1v1h-1zM7 22h1v1h-1zM8 22h1v1h-1zM9 22h1v1h-1zM10 22h1v1h-1zM16 22h1v1h-1zM17 22h1v1h-1zM18 22h1v1h-1zM19 22h1v1h-1zM23 22h1v1h-1zM25 22h1v1h-1zM28 22h1v1h-1zM29 22h1v1h-1zM32 22h1v1h-1zM7 23h1v1h-1zM9 23h1v1h-1zM11 23h1v1h-1zM15 23h1v1h-1zM16 23h1v1h-1zM18 23h1v1h-1zM19 23h1v1h-1zM20 23h1v1h-1zM22 23h1v1h-1zM24 23h1v1h-1zM25 23h1v1h-1zM26 23h1v1h-1zM27 23h1v1h-1zM29 23h1v1h-1zM31 23h1v1h-1zM32 23h1v1h-1zM4 24h1v1h-1zM5 24h1v1h-1zM6 24h1v1h-1zM7 24h1v1h-1zM10 24h1v1h-1zM14 24h1v1h-1zM15 24h1v1h-1zM16 24h1v1h-1zM17 24h1v1h-1zM18 24h1v1h-1zM20 24h1v1h-1zM24 24h1v1h-1zM25 24h1v1h-1zM26 24h1v1h-1zM27 24h1v1h-1zM28 24h1v1h-1zM29 24h1v1h-1zM31 24h1v1h-1zM32 24h1v1h-1zM12 25h1v1h-1zM13 25h1v1h-1zM14 25h1v1h-1zM17 25h1v1h-1zM18 25h1v1h-1zM19 25h1v1h-1zM20 25h1v1h-1zM21 25h1v1h-1zM24 25h1v1h-1zM28 25h1v1h-1zM29 25h1v1h-1zM32 25h1v1h-1zM4 26h1v1h-1zM5 26h1v1h-1zM6 26h1v1h-1zM7 26h1v1h-1zM8 26h1v1h-1zM9 26h1v1h-1zM10 26h1v1h-1zM12 26h1v1h-1zM13 26h1v1h-1zM14 26h1v1h-1zM15 26h1v1h-1zM16 26h1v1h-1zM19 26h1v1h-1zM21 26h1v1h-1zM22 26h1v1h-1zM24 26h1v1h-1zM26 26h1v1h-1zM28 26h1v1h-1zM32 26h1v1h-1zM4 27h1v1h-1zM10 27h1v1h-1zM14 27h1v1h-1zM15 27h1v1h-1zM17 27h1v1h-1zM19 27h1v1h-1zM22 27h1v1h-1zM23 27h1v1h-1zM24 27h1v1h-1zM28 27h1v1h-1zM29 27h1v1h-1zM31 27h1v1h-1zM4 28h1v1h-1zM6 28h1v1h-1zM7 28h1v1h-1zM8 28h1v1h-1zM10 28h1v1h-1zM14 28h1v1h-1zM16 28h1v1h-1zM17 28h1v1h-1zM19 28h1v1h-1zM20 28h1v1h-1zM23 28h1v1h-1zM24 28h1v1h-1zM25 28h1v1h-1zM26 28h1v1h-1zM27 28h1v1h-1zM28 28h1v1h-1zM31 28h1v1h-1zM32 28h1v1h-1zM4 29h1v1h-1zM6 29h1v1h-1zM7 29h1v1h-1zM8 29h1v1h-1zM10 29h1v1h-1zM13 29h1v1h-1zM19 29h1v1h-1zM20 29h1v1h-1zM21 29h1v1h-1zM25 29h1v1h-1zM28 29h1v1h-1zM29 29h1v1h-1zM32 29h1v1h-1zM4 30h1v1h-1zM6 30h1v1h-1zM7 30h1v1h-1zM8 30h1v1h-1zM10 30h1v1h-1zM12 30h1v1h-1zM14 30h1v1h-1zM16 30h1v1h-1zM17 30h1v1h-1zM18 30h1v1h-1zM19 30h1v1h-1zM20 30h1v1h-1zM23 30h1v1h-1zM24 30h1v1h-1zM28 30h1v1h-1zM29 30h1v1h-1zM30 30h1v1h-1zM31 30h1v1h-1zM32 30h1v1h-1zM4 31h1v1h-1zM10 31h1v1h-1zM13 31h1v1h-1zM19 31h1v1h-1zM20 31h1v1h-1zM29 31h1v1h-1zM4 32h1v1h-1zM5 32h1v1h-1zM6 32h1v1h-1zM7 32h1v1h-1zM8 32h1v1h-1zM9 32h1v1h-1zM10 32h1v1h-1zM12 32h1v1h-1zM15 32h1v1h-1zM18 32h1v1h-1zM20 32h1v1h-1zM22 32h1v1h-1zM24 32h1v1h-1zM27 32h1v1h-1zM29 32h1v1h-1zM32 32h1v1h-1z";

const CSS = `
:root{
  --bg:#0b1020;--bg2:#111933;--card:#141e3a;--card2:#192547;--bd:rgba(255,255,255,.09);
  --tx:#edf2ff;--mut:#8fa0c8;--cy:#00d4ff;--tl:#2dd4bf;--pu:#9d6bff;--or:#f7931a;--gn:#22c55e;--rd:#ef4444;
  --sh:0 8px 28px rgba(0,0,0,.35);--r:14px;
}
body.t1{--bg:#06070d;--bg2:#0d1021;--card:#11152c;--card2:#171d3d;--cy:#00f5d4;--pu:#c77dff;--or:#ff9e00;--bd:rgba(0,245,212,.16)}
body.t2{--bg:#eef2f8;--bg2:#e3e9f4;--card:#ffffff;--card2:#f6f8fc;--bd:rgba(15,23,42,.1);--tx:#0f172a;--mut:#556583;--cy:#0284c7;--tl:#0d9488;--pu:#7c3aed;--or:#d97706;--gn:#16a34a;--rd:#dc2626;--sh:0 6px 20px rgba(15,23,42,.08)}
*{box-sizing:border-box}
html,body{margin:0;padding:0;background:radial-gradient(1200px 600px at 10% -10%,rgba(45,212,191,.10),transparent 60%),radial-gradient(900px 500px at 100% 0%,rgba(157,107,255,.10),transparent 55%),var(--bg);color:var(--tx);font:14px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;min-height:100vh}
a{color:var(--tl);text-decoration:none}
.wrap{max-width:1120px;margin:0 auto;padding:14px 14px 44px}
header.top{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:12px;padding:12px 16px;background:var(--card);border:1px solid var(--bd);border-top:2px solid var(--or);border-radius:var(--r);box-shadow:var(--sh);margin-bottom:12px}
@media(max-width:680px){header.top{grid-template-columns:1fr;text-align:center}header.top .hdr-l,header.top .hdr-r{justify-content:center;text-align:center}}
.hdr-l{display:flex;align-items:center;gap:8px;flex-wrap:wrap}.hdr-c{display:flex;align-items:center;justify-content:center;gap:10px}.hdr-r{display:flex;flex-direction:column;align-items:flex-end;text-align:right;gap:2px}
.hdr-r.hc-name-pill{flex-direction:row;align-items:center;justify-content:flex-end;gap:7px;justify-self:end;padding:5px 13px;border-radius:999px;border:1px solid #D4AF37;background:rgba(212,175,55,.10);box-shadow:0 0 0 1px rgba(212,175,55,.18) inset}.hdr-r.hc-name-pill .hdr-ip{color:#D4AF37}.hdr-r.hc-name-pill .hdr-name{color:#D4AF37}.hdr-sep{color:#D4AF37;font-weight:800}.hdr-logo{max-height:36px;max-width:120px;object-fit:contain;border-radius:8px}.preset-tbl{width:100%;border-collapse:collapse;font-size:12.5px}.preset-tbl th{text-align:left;color:var(--mut);font-size:11px;padding:4px 6px;border-bottom:1px solid var(--bd)}.preset-tbl td{padding:4px 6px;border-bottom:1px solid var(--bd);vertical-align:middle}.preset-tbl input,.preset-tbl select{width:100%;min-width:70px;padding:4px 6px;font-size:12px}.preset-tbl td:last-child{white-space:normal;min-width:150px}.preset-tbl td:last-child .btn{margin:1px 2px 1px 0;padding:4px 8px}.preset-tbl select{width:auto;min-width:0}.hdr-name{font-size:15px;font-weight:800;color:var(--tx);letter-spacing:-.2px}.hdr-ip{font-size:12px;font-weight:700;color:var(--tl);font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
.seg{display:inline-flex;border:1px solid var(--bd);border-radius:9px;overflow:hidden;background:var(--bg2)}.seg button{border:0;background:transparent;color:var(--mut);padding:6px 11px;font:700 12px inherit;cursor:pointer}.seg button.on{background:rgba(247,147,26,.22);color:var(--tx)}
.brand{display:flex;align-items:center;gap:11px}
.logo{width:36px;height:36px;border-radius:10px;background:linear-gradient(135deg,var(--or),#ef3b4d);display:grid;place-items:center;font-weight:900;color:#fff;font-size:18px;box-shadow:0 4px 14px rgba(247,147,26,.35)}
.btitle{font-size:19px;font-weight:900;letter-spacing:-.2px;display:flex;align-items:center;gap:7px;flex-wrap:wrap}
.wm{font-weight:900;letter-spacing:-.3px}
.wm-hc{color:#ffffff}
body.t2 .wm-hc{color:#0f172a}
.wm-uk{color:#ef3b4d}
.wm-os{color:#2dd4bf}
.wm-tag{font-size:12px;font-weight:800;color:var(--or);background:rgba(247,147,26,.14);border:1px solid rgba(247,147,26,.35);padding:2px 8px;border-radius:999px}
.bsub{font-size:11.5px;color:var(--mut)}
.pills{display:flex;gap:7px;flex-wrap:wrap;align-items:center}
.pill{display:inline-flex;align-items:center;gap:6px;padding:4px 10px;border-radius:999px;font-size:11.5px;font-weight:700;background:var(--card2);border:1px solid var(--bd);color:var(--tx)}
.pill.gn{color:var(--gn);border-color:rgba(34,197,94,.35);background:rgba(34,197,94,.1)}
.pill.or{color:var(--or);border-color:rgba(247,147,26,.4);background:rgba(247,147,26,.12)}
.pill.cy{color:var(--cy);border-color:rgba(0,212,255,.35);background:rgba(0,212,255,.1)}
.pill.tl{color:var(--tl);border-color:rgba(45,212,191,.4);background:rgba(45,212,191,.12)}
.pill.pu{color:var(--pu);border-color:rgba(157,107,255,.35);background:rgba(157,107,255,.1)}
.pill.rd{color:var(--rd);border-color:rgba(239,68,68,.4);background:rgba(239,68,68,.12)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--mut)}
.dot.ok{background:var(--gn);box-shadow:0 0 8px var(--gn)}
.dot.warn{background:var(--or);box-shadow:0 0 8px var(--or)}
.dot.bad{background:var(--rd)}
nav.tabs{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:13px;background:var(--card);padding:6px;border-radius:var(--r);border:1px solid var(--bd)}
.tab{flex:1 1 auto;min-width:92px;padding:9px 12px;border:0;border-radius:10px;background:transparent;color:var(--mut);font-weight:700;font-size:13px;cursor:pointer;transition:.16s;text-align:center}
.tab:hover{color:var(--tx);background:rgba(255,255,255,.04)}
.tab.on{background:linear-gradient(135deg,rgba(45,212,191,.2),rgba(157,107,255,.18));color:var(--tx);box-shadow:inset 0 0 0 1px rgba(45,212,191,.4)}
.pane{display:none}.pane.on{display:block}
.banner{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:10px 14px;border-radius:12px;margin-bottom:12px;border:1px solid rgba(247,147,26,.45);background:rgba(247,147,26,.11);font-size:12.5px}
.banner.warn{border-color:rgba(239,68,68,.45);background:rgba(239,68,68,.11)}
.bclose{background:transparent;border:1px solid rgba(255,255,255,.22);color:var(--tx);width:26px;height:26px;border-radius:8px;cursor:pointer;font-size:16px;line-height:1;display:grid;place-items:center;flex-shrink:0}
.bclose:hover{background:rgba(255,255,255,.1)}
.g2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:13px}
.g3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
.g4{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:11px}
@media(max-width:860px){.g4{grid-template-columns:repeat(2,minmax(0,1fr))}.g3{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:640px){.g2,.g3{grid-template-columns:1fr}.tab{min-width:74px;padding:8px 8px;font-size:12px}}
.card{background:var(--card);border:1px solid var(--bd);border-radius:var(--r);padding:15px;box-shadow:var(--sh);margin-bottom:13px;position:relative;overflow:hidden}
.card.ac-cy{border-top:2px solid var(--cy)}.card.ac-tl{border-top:2px solid var(--tl)}.card.ac-pu{border-top:2px solid var(--pu)}.card.ac-or{border-top:2px solid var(--or)}.card.ac-gn{border-top:2px solid var(--gn)}
.ch{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:11px;flex-wrap:wrap}
.ct{font-size:13.5px;font-weight:800;letter-spacing:.2px;text-transform:uppercase;color:var(--mut)}
.ct b{color:var(--tx)}
.hero{display:grid;grid-template-columns:1.15fr 1fr;gap:14px;align-items:center}
@media(max-width:700px){.hero{grid-template-columns:1fr}}
.hr-big{font-size:44px;font-weight:900;line-height:1.05;letter-spacing:-1px;background:linear-gradient(90deg,var(--tl),var(--cy),var(--pu));-webkit-background-clip:text;background-clip:text;color:transparent}
.hr-unit{font-size:17px;font-weight:700;color:var(--mut);margin-left:5px}
.spark{width:100%;height:78px;display:block}
.stat{background:var(--card2);border:1px solid var(--bd);border-radius:12px;padding:11px 13px;transition:.2s}
.stat.dim{opacity:.42;filter:saturate(.4)}
.stat.lit-all{border-color:rgba(247,147,26,.45);background:linear-gradient(135deg,rgba(247,147,26,.12),var(--card2))}
.stat.lit{border-color:rgba(45,212,191,.38)}
.sl{font-size:11px;font-weight:700;text-transform:uppercase;letter-spacing:.45px;color:var(--mut)}
.sv{font-size:21px;font-weight:800;margin-top:3px;word-break:break-word}
.ss{font-size:11.5px;color:var(--mut);margin-top:2px}
.sv.cy{color:var(--cy)}.sv.tl{color:var(--tl)}.sv.pu{color:var(--pu)}.sv.or{color:var(--or)}.sv.gn{color:var(--gn)}
.pool-row{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:4px}
.plink{display:inline-flex;align-items:center;gap:4px;font-size:11.5px;font-weight:700;padding:3px 9px;border-radius:999px;background:rgba(45,212,191,.14);border:1px solid rgba(45,212,191,.4);color:var(--tl);transition:.15s}
.plink:hover{background:rgba(45,212,191,.24);color:#fff}
.fgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:11px}
@media(max-width:640px){.fgrid{grid-template-columns:1fr}}
.fld{display:flex;flex-direction:column;gap:4px}
.fld.full{grid-column:1/-1}
.fld label{font-size:12px;font-weight:700;color:var(--mut)}
input[type=text],input[type=password],input[type=number],input[type=time],select,input[type=file]{width:100%;padding:9px 11px;border-radius:10px;border:1px solid var(--bd);background:var(--bg2);color:var(--tx);font:13.5px inherit;outline:none;transition:.15s}
input:focus,select:focus{border-color:var(--tl);box-shadow:0 0 0 3px rgba(45,212,191,.15)}
input[type=range]{width:100%;accent-color:var(--tl)}
/* Sleek slider-pill toggle */
.trow{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:9px 12px;background:var(--card2);border:1px solid var(--bd);border-radius:11px}
.trow .tl{font-weight:700;font-size:13px}.trow .ts{font-size:11.5px;color:var(--mut)}
.sw{position:relative;display:inline-block;width:44px;height:24px;flex-shrink:0}
.sw input{opacity:0;width:0;height:0;position:absolute}
.sw span{position:absolute;inset:0;background:rgba(143,160,200,.28);border-radius:999px;cursor:pointer;transition:.2s;border:1px solid var(--bd)}
.sw span:before{content:"";position:absolute;width:18px;height:18px;left:2px;top:2px;background:#fff;border-radius:50%;transition:.2s;box-shadow:0 2px 5px rgba(0,0,0,.3)}
.sw input:checked+span{background:linear-gradient(135deg,var(--tl),var(--cy));border-color:transparent}
.sw input:checked+span:before{transform:translateX(20px)}
/* Neat centred checkbox */
input[type=checkbox].chk{appearance:none;-webkit-appearance:none;width:18px;height:18px;border-radius:5px;border:1.5px solid var(--mut);background:var(--bg2);display:inline-grid;place-content:center;cursor:pointer;vertical-align:middle;margin:0}
input[type=checkbox].chk:checked{background:var(--tl);border-color:var(--tl)}
input[type=checkbox].chk:checked:after{content:"";width:5px;height:9px;border:solid #04131c;border-width:0 2.2px 2.2px 0;transform:rotate(45deg);margin-top:-2px}
/* Buttons */
.brow{display:flex;gap:9px;flex-wrap:wrap;align-items:center;margin-top:12px}
.btn{padding:9px 15px;border:0;border-radius:10px;font:700 13px inherit;cursor:pointer;transition:.16s;display:inline-flex;align-items:center;gap:6px}
.btn.pri{background:linear-gradient(135deg,var(--tl),var(--cy));color:#04131c}
.btn.pu{background:linear-gradient(135deg,var(--pu),#7c3aed);color:#fff}
.btn.or{background:linear-gradient(135deg,var(--or),#ea580c);color:#fff}
.btn.sec{background:var(--card2);color:var(--tx);border:1px solid var(--bd)}
.btn.bad{background:rgba(239,68,68,.16);color:var(--rd);border:1px solid rgba(239,68,68,.4)}
.btn.sm{padding:6px 11px;font-size:12px}
.btn:hover{filter:brightness(1.08);transform:translateY(-1px)}
.btn:disabled{opacity:.5;cursor:not-allowed;transform:none}
/* Tables & Milestones & 31d SVG */
.tbl{width:100%;border-collapse:collapse;font-size:12.5px}
.tbl th,.tbl td{padding:8px 9px;border-bottom:1px solid var(--bd);text-align:left}
.tbl th{font-size:11px;text-transform:uppercase;letter-spacing:.45px;color:var(--mut)}
.pbar{height:9px;background:var(--bg2);border-radius:999px;overflow:hidden;border:1px solid var(--bd);margin:8px 0}
.pbar>i{display:block;height:100%;background:linear-gradient(90deg,var(--tl),var(--cy),var(--pu),var(--or));transition:width .35s}
.ms-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:8px;margin-top:9px}
.ms{padding:7px 8px;border-radius:10px;border:1px solid var(--bd);background:var(--card2);text-align:center;font-size:11.5px;font-weight:800;color:var(--mut)}
.ms.hit{border-color:rgba(34,197,94,.45);background:rgba(34,197,94,.12);color:var(--gn)}
.ms small{display:block;font-weight:600;font-size:10px;opacity:.8}
.svg31{width:100%;height:155px;display:block;user-select:none}
.svg31 rect.bar{cursor:pointer;transition:opacity .15s}
.svg31 rect.bar:hover{opacity:.82}
/* Swarm */
.sw-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(265px,1fr));gap:12px;margin-top:12px}
.sw-card{background:var(--card2);border:1px solid var(--bd);border-radius:12px;padding:12px}
.sw-card.off{opacity:.65}
.sw-top{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:7px}
.sw-ip{font-weight:800;font-size:13.5px}
/* Coffee card */
.coffee{display:flex;gap:14px;align-items:center;flex-wrap:wrap}
.coffee-qr{width:112px;height:112px;background:#fff;padding:6px;border-radius:10px;flex-shrink:0}
.coffee-addr{display:flex;gap:7px;align-items:center;flex-wrap:wrap;margin:6px 0}
.coffee-addr code{padding:6px 9px;border-radius:8px;background:var(--bg2);border:1px solid var(--bd);font-size:12px;word-break:break-all}
/* Celebrations overlay */
#celFx{position:fixed;inset:0;pointer-events:none;z-index:999;overflow:hidden}
@keyframes celRing{0%{transform:translate(-50%,-50%) scale(.2);opacity:.95}100%{transform:translate(-50%,-50%) scale(3.2);opacity:0}}
@keyframes celStar{0%{transform:translate(-15vw,10vh) rotate(12deg);opacity:0}15%{opacity:1}85%{opacity:1}100%{transform:translate(115vw,42vh) rotate(12deg);opacity:0}}
.cel-ring{position:fixed;left:50%;top:45%;width:180px;height:180px;border-radius:50%;border:5px solid #f7931a;box-shadow:0 0 36px #f7931a,inset 0 0 24px #fbbf24;animation:celRing 1.3s ease-out forwards}
.cel-star{position:fixed;left:0;top:0;width:160px;height:5px;border-radius:99px;background:linear-gradient(90deg,transparent,#f7931a,#fde68a,#fff);box-shadow:0 0 18px #f7931a;animation:celStar 1.35s ease-in-out forwards}
/* Toast */
#toast{position:fixed;right:16px;bottom:16px;padding:11px 16px;border-radius:11px;background:var(--card);border:1px solid var(--tl);color:var(--tx);box-shadow:var(--sh);font-weight:700;font-size:13px;opacity:0;pointer-events:none;transform:translateY(10px);transition:.22s;z-index:99}
#toast.show{opacity:1;transform:translateY(0)}
#toast.err{border-color:var(--rd);color:var(--rd)}
.hint{font-size:11.5px;color:var(--mut);margin-top:6px}
.ft{text-align:center;color:var(--mut);font-size:11.5px;margin-top:18px}
.hide{display:none!important}
`;

const HTML_BODY = `
<div class="wrap">
  <header class="top">
    <div class="hdr-l">
      <span class="pill" id="pLive"><span class="dot" id="liveDot"></span><span id="liveTxt">Connecting</span></span>
      <span class="pill pu" id="pVer">v0.1.0-beta.6</span>
    </div>
    <div class="hdr-c">
      <span class="logo" id="hdrLogoDef">&#8383;</span>
      <img class="hdr-logo hide" id="hdrLogoImg" alt="Custom header logo">
      <div class="btitle">
        <span class="wm"><span class="wm-hc">hc</span><span class="wm-uk">uk</span><span class="wm-os">OS</span></span>
        <span class="pill tl" id="pBoard">--</span>
      </div>
    </div>
    <div class="hdr-r hc-name-pill" id="hdrPill" title="Device IP and name">
      <div class="hdr-ip" id="hdrSub">--</div>
      <span class="hdr-sep">&middot;</span>
      <div class="hdr-name" id="hdrDev">CYD</div>
    </div>
  </header>

  <nav class="tabs" id="navTabs">
    <button class="tab on" data-t="dash">Dashboard</button>
    <button class="tab" data-t="swarm">Swarm</button>
    <button class="tab" data-t="pools">Pools</button>
    <button class="tab" data-t="best">Best Shares</button>
    <button class="tab" data-t="sys">System</button>
    <button class="tab" data-t="disp" id="tabDisp">Display</button>
  </nav>

  <div id="jffBanner" class="banner hide">
    <span>&#128155; Factory default active: donating hashrate to <b>Justice for Fury</b> (<code>bc1qjrgp&#8230;w6p84</code>) on <b>stratum.directpool.io:3333</b> (backup <code>public-pool.io:13333</code>). Set your own pool &amp; BTC address on the <b>Pools</b> tab anytime.</span>
  </div>
  <div id="pwBanner" class="banner warn hide">
    <span>&#9888;&#65039; Default web password (<code>MineYourCoins</code>) is still active. Change it on the <b>System</b> tab.</span>
    <button class="bclose" id="btnDismissPw" title="Dismiss banner" aria-label="Dismiss default password banner" onclick="dismissPwBanner()">&times;</button>
  </div>

  <!-- DASHBOARD -->
  <section class="pane on" id="pane-dash">
    <div class="card ac-tl">
      <div class="ch">
        <span class="ct">Live <b>Hashrate</b></span>
        <div class="pills">
          <span class="pill" id="dPoolBadge">Pool: --</span>
          <span class="pill" id="dAuthBadge">--</span>
        </div>
      </div>
      <div class="hero">
        <div>
          <div><span class="hr-big" id="dKh">--</span><span class="hr-unit">kH/s</span></div>
          <div class="ss" id="dAvg">Avg since boot: -- kH/s</div>
          <div class="pool-row">
            <span class="ss" id="dPoolHost" style="margin:0">Pool: --</span>
            <a id="dPoolLink" class="plink hide" href="#" target="_blank" rel="noopener noreferrer">Wallet Stats &#8599;</a>
          </div>
        </div>
        <div>
          <svg class="spark" id="spark" viewBox="0 0 360 78" preserveAspectRatio="none">
            <defs><linearGradient id="sg" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#2dd4bf" stop-opacity=".35"/><stop offset="100%" stop-color="#2dd4bf" stop-opacity="0"/></linearGradient></defs>
            <path id="spArea" fill="url(#sg)" d=""/>
            <path id="spLine" fill="none" stroke="#2dd4bf" stroke-width="2" d=""/>
          </svg>
          <div class="ss" style="display:flex;justify-content:space-between"><span id="spMin">Min --</span><span id="spMax">Max --</span></div>
        </div>
      </div>
    </div>

    <div class="g4">
      <div class="stat"><div class="sl">Shares Accepted</div><div class="sv gn" id="dAcc">0</div><div class="ss" id="dRej">Rejected: 0 (0.0%)</div></div>
      <div class="stat"><div class="sl">Session Best Diff</div><div class="sv tl" id="dSBest">0</div><div class="ss" id="dABest">All-time: 0</div></div>
      <div class="stat"><div class="sl">Blocks Found</div><div class="sv or" id="dBlk">0</div><div class="ss" id="dSh32">32-bit shares: 0</div></div>
      <div class="stat"><div class="sl">Pool Difficulty</div><div class="sv pu" id="dDiff">--</div><div class="ss" id="dTmpl">Templates: 0</div></div>
    </div>

    <div class="g4" style="margin-top:11px">
      <div class="stat"><div class="sl">Uptime</div><div class="sv" id="dUp">--</div><div class="ss" id="dMHash">Total: 0 MH</div></div>
      <div class="stat"><div class="sl">Wi-Fi &amp; IP</div><div class="sv" style="font-size:17px" id="dIp">--</div><div class="ss" id="dWifi">RSSI: -- dBm</div></div>
      <div class="stat"><div class="sl">Free Heap</div><div class="sv" id="dHeap">--</div><div class="ss" id="dMinHeap">Min free: --</div></div>
      <div class="stat"><div class="sl">BTC Price &amp; Tip</div><div class="sv or" id="dBtc">--</div><div class="ss" id="dHgt">Height: --</div></div>
    </div>
  </section>

  <!-- POOLS -->
  <section class="pane" id="pane-pools">
    <div id="poolsAuthCard" class="card ac-or hide">
      <div class="ch"><span class="ct">Unlock <b>Configuration</b></span></div>
      <p style="margin:0 0 10px">Sign in with user <code>admin</code> and your web password (default <code>MineYourCoins</code>) to view and edit pool settings.</p>
      <button class="btn pri" onclick="loadConfig(true)">Unlock Settings</button>
    </div>
    <div id="poolsBody">
      <div class="card ac-pu">
        <div class="ch">
          <span class="ct">Auto-Failover &amp; <b>Stratum</b></span>
          <span class="pill" id="pActivePill">Active: --</span>
        </div>
        <div class="g3">
          <div class="trow">
            <div><div class="tl">Auto-Failover</div><div class="ts">Switch to backup after 3 fails</div></div>
            <label class="sw"><input type="checkbox" id="cBackupEn"><span></span></label>
          </div>
          <div class="fld">
            <label for="cFailback">Failback Recheck Interval (minutes)</label>
            <input type="number" id="cFailback" min="1" max="1440" value="10">
          </div>
          <div class="fld">
            <label for="cSugDiff">Suggested Difficulty (mining.suggest_difficulty)</label>
            <input type="number" id="cSugDiff" min="0.00001" max="1000000" step="any" value="0.001">
          </div>
        </div>
      </div>

      <div class="g2">
        <div class="card ac-tl">
          <div class="ch"><span class="ct"><b>Primary</b> Pool</span><span class="pill tl">Slot 1</span></div>
          <div class="fgrid">
            <div class="fld full"><label for="cPUrl">Pool Host / URL</label><input type="text" id="cPUrl" placeholder="stratum.directpool.io"></div>
            <div class="fld"><label for="cPPort">Port</label><input type="number" id="cPPort" min="1" max="65535" value="3333"></div>
            <div class="fld"><label for="cPPass">Password</label><input type="text" id="cPPass" value="x"></div>
            <div class="fld full"><label for="cPWal">BTC Address / Worker</label><input type="text" id="cPWal" maxlength="79" placeholder="bc1q....worker (omit .worker to use Device Name)"></div>
          </div>
        </div>

        <div class="card ac-or">
          <div class="ch"><span class="ct"><b>Backup</b> Pool</span><span class="pill or">Failover Slot</span></div>
          <div class="fgrid">
            <div class="fld full"><label for="cBUrl">Backup Pool Host / URL</label><input type="text" id="cBUrl" placeholder="public-pool.io"></div>
            <div class="fld"><label for="cBPort">Port</label><input type="number" id="cBPort" min="0" max="65535" value="13333"></div>
            <div class="fld"><label for="cBPass">Password</label><input type="text" id="cBPass" value="x"></div>
            <div class="fld full"><label for="cBWal">Backup BTC Address / Worker (optional)</label><input type="text" id="cBWal" maxlength="79" placeholder="Empty = same as primary"></div>
          </div>
        </div>
      </div>

      <div class="card ac-cy">
        <div class="ch"><span class="ct">Pool-Wallet <b>Quick Link</b> Override</span><span class="pill cy">Optional</span></div>
        <div class="fld">
          <label for="cCustomPoolUrl">Custom Pool Dashboard URL (use <code>{address}</code> for active wallet without .worker)</label>
          <input type="text" id="cCustomPoolUrl" maxlength="160" placeholder="Leave empty for built-in auto-map (DirectPool, Mineshop, hcukPOOL, Paperclip, HarloLabs, CKPool, DATUM...)">
        </div>
      </div>

      <div class="card ac-or">
        <div class="ch"><span class="ct">Quick <b>Presets</b> &amp; Stratum V2</span><span class="pill or">SV1 Only</span></div>
        <div class="brow" style="margin-top:0">
          <button class="btn sec" type="button" onclick="fillRabid(false)">P1 &rarr; Rabid Mining z0 (:23333)</button>
          <button class="btn sec" type="button" onclick="fillRabid(true)">Backup &rarr; Rabid Mining z0 (:23333)</button>
          <a class="plink" href="https://pool.rabidmining.com/z0#mystats" target="_blank" rel="noopener noreferrer">Rabid z0 My Stats &#8599;</a>
        </div>
        <p class="hint" id="sv2Note" style="margin-bottom:0">Stratum V2: checking hardware RAM gate...</p>
        <hr style="border:0;border-top:1px solid var(--bd);margin:12px 0">
        <div class="ch"><span class="ct">Pool <b>Presets</b></span><span class="pill" id="presetState">8 slots</span></div>
        <p class="hint" style="margin-top:0">A preset stores the pool name, host and port only, never your wallet or worker. Apply fills the chosen pool; nothing is saved until <b>Save Pool Settings</b>.</p>
        <div style="overflow-x:auto;max-width:100%"><table class="preset-tbl" id="presetTbl"><thead><tr><th>#</th><th>Preset</th><th>Host</th><th>Port</th><th>Apply to</th><th></th></tr></thead><tbody id="presetBody"></tbody></table></div>
        <div class="brow">
          <button class="btn sec sm" type="button" onclick="savePresets()">Save Presets</button>
          <button class="btn sec sm" type="button" onclick="resetPresets()">Reset presets to defaults</button>
        </div>
      </div>

      <div class="brow">
        <button class="btn pri" id="btnSavePools" onclick="savePools()">Save Pool Settings</button>
        <span class="hint" style="margin:0">Applies live without rebooting the miner.</span>
      </div>
    </div>
  </section>

  <!-- BEST SHARES -->
  <section class="pane" id="pane-best">
    <div class="g4">
      <div class="stat lit-all"><div class="sl">All-Time Best</div><div class="sv or" id="bsAll">0</div><div class="ss" id="bsAllTs">Persisted in flash</div></div>
      <div class="stat lit"><div class="sl">Session Best</div><div class="sv tl" id="bsSess">0</div><div class="ss" id="bsSessTs">Since last boot</div></div>
      <div class="stat"><div class="sl">Blocks Found</div><div class="sv gn" id="bsBlk">0</div><div class="ss" id="bsBlkSub">Session: 0</div></div>
      <div class="stat"><div class="sl">NTP Clock &amp; History</div><div class="sv pu" id="bsHistDays">Day 1</div><div class="ss" id="bsClockBadge">Waiting for NTP</div></div>
    </div>

    <div class="card ac-tl" style="margin-top:13px">
      <div class="ch">
        <span class="ct">Rolling <b>Best Shares</b> Windows</span>
        <span class="pill tl" id="bsRollSub">Stepped highlight</span>
      </div>
      <div class="g4" id="bsRollGrid">
        <div class="stat lit" id="rc1d"><div class="sl">24H / 1D</div><div class="sv tl" id="rv1d">0</div><div class="ss">Active Day 1+</div></div>
        <div class="stat dim" id="rc7d"><div class="sl">7D Best</div><div class="sv cy" id="rv7d">0</div><div class="ss">Active Day 2+</div></div>
        <div class="stat dim" id="rc30d"><div class="sl">30D Best</div><div class="sv pu" id="rv30d">0</div><div class="ss">Active Day 8+</div></div>
        <div class="stat dim" id="rc60d"><div class="sl">60D Best</div><div class="sv" id="rv60d">0</div><div class="ss">Active Day 31+</div></div>
        <div class="stat dim" id="rc90d"><div class="sl">90D Best</div><div class="sv" id="rv90d">0</div><div class="ss">Active Day 61+</div></div>
        <div class="stat dim" id="rc120d"><div class="sl">120D Best</div><div class="sv" id="rv120d">0</div><div class="ss">Active Day 91+</div></div>
        <div class="stat dim" id="rc150d"><div class="sl">150D Best</div><div class="sv" id="rv150d">0</div><div class="ss">Active Day 121+</div></div>
        <div class="stat dim" id="rc180d"><div class="sl">180D Best</div><div class="sv" id="rv180d">0</div><div class="ss">Active Day 151+</div></div>
        <div class="stat dim" id="rc210d"><div class="sl">210D Best</div><div class="sv" id="rv210d">0</div><div class="ss">Active Day 181+</div></div>
        <div class="stat dim" id="rc240d"><div class="sl">240D Best</div><div class="sv" id="rv240d">0</div><div class="ss">Active Day 211+</div></div>
        <div class="stat dim" id="rc270d"><div class="sl">270D Best</div><div class="sv" id="rv270d">0</div><div class="ss">Active Day 241+</div></div>
        <div class="stat dim" id="rc300d"><div class="sl">300D Best</div><div class="sv" id="rv300d">0</div><div class="ss">Active Day 271+</div></div>
        <div class="stat dim" id="rc330d"><div class="sl">330D Best</div><div class="sv" id="rv330d">0</div><div class="ss">Active Day 301+</div></div>
        <div class="stat dim" id="rc365d"><div class="sl">365D Best</div><div class="sv" id="rv365d">0</div><div class="ss">Active Day 331+</div></div>
        <div class="stat lit-all" id="rcAll"><div class="sl">All-Time Best</div><div class="sv or" id="rvAll">0</div><div class="ss">Always highlighted</div></div>
      </div>
    </div>

    <div class="card ac-or">
      <div class="ch">
        <span class="ct">31-Day Daily <b>Best Shares</b> (Log Scale)</span>
        <span class="pill or" id="bsBarReadout">Tap or hover a day</span>
      </div>
      <svg class="svg31" id="bsSvg31" viewBox="0 0 620 155" preserveAspectRatio="none" role="img" aria-label="31-day daily best shares chart"></svg>
      <div class="ss" style="display:flex;justify-content:space-between;margin-top:4px"><span id="bs31Start">--</span><span id="bs31Peak">31d Peak: --</span><span id="bs31End">Today (UTC)</span></div>
    </div>

    <div class="card ac-gn">
      <div class="ch"><span class="ct">Difficulty <b>Milestones</b></span><span class="pill gn" id="bsNextMs">Next: --</span></div>
      <div class="pbar"><i id="bsBar" style="width:0%"></i></div>
      <div class="ms-grid" id="msGrid"></div>
    </div>

    <div class="card ac-pu">
      <div class="ch">
        <span class="ct">Top 25 <b>Shares Log</b> (Flash Persisted)</span>
        <div id="bsResetBox">
          <button class="btn bad" onclick="askResetBs(true)">Reset Best Shares</button>
        </div>
      </div>
      <div style="overflow-x:auto">
        <table class="tbl">
          <thead><tr><th>#</th><th>Difficulty</th><th>Pool</th><th>Date &amp; Time</th><th>Type</th></tr></thead>
          <tbody id="bsRows"><tr><td colspan="5" style="color:var(--mut)">No shares recorded yet.</td></tr></tbody>
        </table>
      </div>
    </div>
  </section>

  <!-- SWARM -->
  <section class="pane" id="pane-swarm">
    <div class="card ac-tl">
      <div class="ch">
        <span class="ct">CYD &amp; ESP32 <b>Swarm</b></span>
        <span class="pill tl">Browser-Polled &middot; 0 ESP32 RAM</span>
      </div>
      <div class="g4" style="margin-bottom:12px">
        <div class="stat"><div class="sl">Combined Hashrate</div><div class="sv tl" id="swKh">0.0 kH/s</div></div>
        <div class="stat"><div class="sl">Online Miners</div><div class="sv gn" id="swOn">0 / 0</div></div>
        <div class="stat"><div class="sl">Total Shares</div><div class="sv pu" id="swSh">0</div></div>
        <div class="stat"><div class="sl">Fleet Best Diff</div><div class="sv or" id="swBest">0</div></div>
      </div>
      <div class="fgrid">
        <div class="fld"><label for="swIp">Miner LAN IP (e.g. 192.168.50.12)</label><input type="text" id="swIp" placeholder="192.168.50.12"></div>
        <div class="fld"><label for="swLbl">Label (optional)</label><input type="text" id="swLbl" placeholder="Bennu / CYD01"></div>
        <div class="fld"><label for="swSub">Auto-Discover Subnet Prefix</label><input type="text" id="swSub" placeholder="192.168.50"></div>
        <div class="fld" style="justify-content:flex-end">
          <label>View Mode</label>
          <div class="seg"><button type="button" id="swViewCards" class="on" onclick="setSwarmView('cards')">Cards</button><button type="button" id="swViewList" onclick="setSwarmView('list')">List</button></div>
        </div>
      </div>
      <div class="brow">
        <button class="btn pri" id="btnScanSwarm" onclick="scanSwarm()">Auto-Discover LAN</button>
        <button class="btn sec" onclick="addSwarm()">Add Miner</button>
        <button class="btn sec" onclick="addSelfSwarm()">Add This Miner</button>
        <button class="btn sec" onclick="pollSwarm()">Refresh Now</button>
        <span class="hint" id="swScanStatus" style="margin:0"></span>
      </div>
      <div class="sw-grid" id="swGrid"></div>
    </div>
  </section>

  <!-- DISPLAY -->
  <section class="pane" id="pane-disp">
    <div id="dispHeadless" class="card ac-pu hide">
      <div class="ch"><span class="ct">Headless <b>ESP32</b></span></div>
      <p style="margin:0;color:var(--mut)">This firmware build is for a headless bare ESP32 board (no TFT LCD). Use the <b>System</b> tab for the Onboard Status LED toggle.</p>
    </div>
    <div id="dispBody">
      <div class="card ac-or">
        <div class="ch"><span class="ct">2.8&quot; TFT <b>Display &amp; RGB LED</b> Controls</span></div>
        <div class="fgrid">
          <div class="fld">
            <label for="cAccent">TFT Accent Colour</label>
            <select id="cAccent">
              <option value="0">hcukOS Orange / Navy</option>
              <option value="1">Ice / Violet</option>
              <option value="2">Mint / Azure</option>
              <option value="3">Amber / Rose</option>
              <option value="4">Magenta / Indigo</option>
              <option value="5">Lime / Teal</option>
            </select>
          </div>
          <div class="fld">
            <label for="cBright">Screen Brightness: <b id="vBright">250</b></label>
            <input type="range" id="cBright" min="0" max="255" value="250" oninput="el('vBright').textContent=this.value">
          </div>
          <div class="fld">
            <label for="cTimeout">Screen Timeout (minutes, 0 = always on)</label>
            <input type="number" id="cTimeout" min="0" max="1440" value="0">
          </div>
          <div class="trow">
            <div><div class="tl">Invert Display Colours</div><div class="ts">Applies live &middot; zero mining pause</div></div>
            <label class="sw"><input type="checkbox" id="cInvert"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">Flip Display 180&deg;</div><div class="ts">USB on left &middot; restarts on change</div></div>
            <label class="sw"><input type="checkbox" id="cFlip"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">Onboard RGB LED</div><div class="ts">Turn CYD status LED cleanly On/Off live</div></div>
            <label class="sw"><input type="checkbox" id="cLedEn"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">LED Off When Screen Sleeps</div><div class="ts">Turns RGB LED off when backlight is off</div></div>
            <label class="sw"><input type="checkbox" id="cLedScrOff"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">LED Off When Screen Dimmed</div><div class="ts">Also turns RGB LED off during Quiet Hours Dim / Night Dim</div></div>
            <label class="sw"><input type="checkbox" id="cLedScrDim"><span></span></label>
          </div>
          <div class="fld">
            <label for="cTftRefresh">LCD Refresh Rate (Hashrate Boost)</label>
            <select id="cTftRefresh">
              <option value="1">1 s (Smooth)</option>
              <option value="2">2 s (Balanced &mdash; Default)</option>
              <option value="5">5 s (Max Hashrate)</option>
            </select>
          </div>
          <div class="trow">
            <div><div class="tl">Sun Night Dimming</div><div class="ts">Optional sunset/sunrise fade</div></div>
            <label class="sw"><input type="checkbox" id="cNightDim"><span></span></label>
          </div>
          <div class="fld">
            <label for="cNightB">Night Brightness (1-255)</label>
            <input type="number" id="cNightB" min="1" max="255" value="40">
          </div>
          <div class="fld">
            <label for="cNightF">Night Fade (minutes)</label>
            <input type="number" id="cNightF" min="1" max="240" value="60">
          </div>
        </div>
      </div>

      <div class="card ac-pu">
        <div class="ch">
          <span class="ct">Quiet Hours <b>Screen Schedule</b> (NTP)</span>
          <span class="pill pu" id="quietPill">Inactive</span>
        </div>
        <div class="fgrid">
          <div class="trow full" style="grid-column:1/-1">
            <div><div class="tl">Enable Quiet Hours</div><div class="ts">Automatically dims or sleeps the TFT overnight using NTP local time &amp; wakes cleanly</div></div>
            <label class="sw"><input type="checkbox" id="cQuietEn"><span></span></label>
          </div>
          <div class="fld">
            <label for="cQuietStart">Quiet Start Time</label>
            <input type="time" id="cQuietStart" value="22:00">
          </div>
          <div class="fld">
            <label for="cQuietEnd">Quiet End Time (Wake Up)</label>
            <input type="time" id="cQuietEnd" value="07:00">
          </div>
          <div class="fld">
            <label for="cQuietMode">Quiet Mode</label>
            <select id="cQuietMode">
              <option value="0">Dim Screen</option>
              <option value="1">Screen Off (Sleep)</option>
            </select>
          </div>
          <div class="fld">
            <label for="cQuietBright">Dim Brightness (1-255)</label>
            <input type="number" id="cQuietBright" min="1" max="255" value="20">
          </div>
        </div>
        <div class="brow">
          <button class="btn or" onclick="saveDisplay()">Save Display &amp; Quiet Hours</button>
        </div>
      </div>
    </div>
  </section>

  <!-- SYSTEM -->
  <section class="pane" id="pane-sys">
    <div class="card ac-tl">
      <div class="ch"><span class="ct">Per-Core <b>Hashrate</b></span><span class="pill tl" id="sHwMode">--</span></div>
      <div class="kpis" style="grid-template-columns:repeat(auto-fit,minmax(160px,1fr));margin-bottom:0">
        <div class="kpi"><div class="sl">Core 1 &middot; HW SHA</div><div class="kv" id="sCore1">--</div><div class="ks">Dedicated hardware SHA loop</div></div>
        <div class="kpi"><div class="sl">Core 0 &middot; SW SHA</div><div class="kv" id="sCore0">--</div><div class="ks">Software miner + Wi-Fi / Web</div></div>
        <div class="kpi"><div class="sl">Combined (10 s)</div><div class="kv" id="sCoreTot">--</div><div class="ks">Live total hashrate</div></div>
      </div>
    </div>

    <div id="sysAuthCard" class="card ac-or hide">
      <div class="ch"><span class="ct">Unlock <b>System Settings</b></span></div>
      <p style="margin:0 0 10px">Sign in with user <code>admin</code> and your web password to access System settings, Backup/Restore, and OTA updates.</p>
      <button class="btn pri" onclick="loadConfig(true)">Unlock System</button>
    </div>

    <div class="g2">
      <div class="card ac-tl">
        <div class="ch"><span class="ct">Device &amp; <b>General Settings</b></span></div>
        <div class="fgrid">
          <div class="fld full">
            <label for="cDevName">Unified Device Name (Banner &middot; Tab Title &middot; mDNS &middot; Default Worker)</label>
            <input type="text" id="cDevName" maxlength="32" placeholder="e.g. Bennu or CYD01">
            <div class="hint" id="cHostHint" style="margin:2px 0 0">mDNS: hcukos-cyd.local</div>
          </div>
          <div class="fld">
            <label for="cTheme">Web Theme</label>
            <select id="cTheme">
              <option value="0">Dark Navy (Tabit)</option>
              <option value="1">Cyber Neon</option>
              <option value="2">Clean Light</option>
            </select>
          </div>
          <div class="fld">
            <label for="cTz">Timezone (UTC offset hours)</label>
            <input type="number" id="cTz" min="-12" max="14" value="0">
          </div>
          <div class="fld">
            <label for="cCur">Fiat Currency</label>
            <select id="cCur">
              <option value="gbp">GBP (&pound;)</option>
              <option value="usd">USD ($)</option>
              <option value="eur">EUR (&euro;)</option>
              <option value="cad">CAD ($)</option>
              <option value="aud">AUD ($)</option>
              <option value="chf">CHF</option>
              <option value="jpy">JPY (&yen;)</option>
            </select>
          </div>
          <div class="trow">
            <div><div class="tl">Save Mining Stats</div><div class="ts">Persist counters to NVS</div></div>
            <label class="sw"><input type="checkbox" id="cSaveStats"><span></span></label>
          </div>
          <div class="fld">
            <label for="cAutoRestart">Auto Restart every N hours (0 = off)</label>
            <input type="number" id="cAutoRestart" min="0" max="5000" step="1" value="0">
            <div class="hint" style="margin:2px 0 0">Off by default. Counts hours since the last boot; best shares are saved before the restart.</div>
          </div>
          <div class="trow" id="sysLedRow">
            <div><div class="tl">Onboard Status LED</div><div class="ts">Turn onboard LED On/Off live</div></div>
            <label class="sw"><input type="checkbox" id="cSysLedEn"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">Default Password Banner</div><div class="ts">Show warning while MineYourCoins is active</div></div>
            <label class="sw"><input type="checkbox" id="cShowPwBanner" checked><span></span></label>
          </div>
          <div class="trow full" style="grid-column:1/-1">
            <div><div class="tl">Low-Overhead Mining Mode</div><div class="ts">Pauses external BTC price / global HTTPS fetches so Core 1 HW SHA never stalls on TLS &amp; heap stays maximally free</div></div>
            <label class="sw"><input type="checkbox" id="cLowOverhead"><span></span></label>
          </div>
          <div class="fld">
            <label for="cPw1">New Web Password</label>
            <input type="password" id="cPw1" maxlength="63" placeholder="Leave empty to keep">
          </div>
          <div class="fld">
            <label for="cPw2">Confirm New Password</label>
            <input type="password" id="cPw2" maxlength="63" placeholder="Repeat password">
          </div>
        </div>
        <div class="brow"><button class="btn pri" onclick="saveGeneral()">Save General Settings</button></div>
      </div>

      <div class="card ac-pu">
        <div class="ch"><span class="ct">Alerts &amp; <b>Celebrations</b></span><span class="pill pu">Browser-Side &middot; 0 RAM</span></div>
        <p class="hint" style="margin-top:0">Choose celebratory animations triggered live in your browser when this miner beats its All-Time Best or finds a Possible Block.</p>
        <div id="lcdAlertBox" style="margin-bottom:10px">
          <div class="trow">
            <div><div class="tl">LCD Best Share / Block Alert</div><div class="ts">Wakes the CYD screen from Quiet Hours/sleep on a new All-Time Best or Block; tap screen to dismiss</div></div>
            <label class="sw"><input type="checkbox" id="cLcdAlert" checked onchange="saveLcdAlert()"><span></span></label>
          </div>
          <div class="brow" style="margin-top:8px">
            <button class="btn sec sm" type="button" onclick="previewLcdAlert(false)">Preview LCD Best</button>
            <button class="btn sec sm" type="button" onclick="previewLcdAlert(true)">Preview LCD Block</button>
          </div>
        </div>
        <div class="fgrid">
          <div class="fld">
            <label for="cCelBest">New All-Time Best Celebration</label>
            <select id="cCelBest" onchange="saveCel()">
              <option value="sparks">Forge Sparks (Default)</option>
              <option value="confetti">Confetti</option>
              <option value="star">Shooting Star</option>
              <option value="pulse">Gold Forcefield Pulse</option>
              <option value="off">Off</option>
            </select>
          </div>
          <div class="fld" style="justify-content:flex-end">
            <label>&nbsp;</label>
            <button class="btn sec" type="button" onclick="runCelebration(el('cCelBest').value)">Preview Best Share</button>
          </div>
          <div class="fld">
            <label for="cCelBlock">Possible Block Celebration</label>
            <select id="cCelBlock" onchange="saveCel()">
              <option value="confetti">Confetti (Default)</option>
              <option value="sparks">Forge Sparks</option>
              <option value="star">Shooting Star</option>
              <option value="pulse">Gold Forcefield Pulse</option>
              <option value="off">Off</option>
            </select>
          </div>
          <div class="fld" style="justify-content:flex-end">
            <label>&nbsp;</label>
            <button class="btn or" type="button" onclick="runCelebration(el('cCelBlock').value)">Preview Block</button>
          </div>
        </div>

        <hr style="border:0;border-top:1px solid var(--bd);margin:14px 0">
        <div class="ch"><span class="ct">Header <b>Logo</b></span><span class="pill" id="logoState">Default</span></div>
        <p class="hint" style="margin-top:0">Replace the small logo left of the hcukOS wordmark with your own picture (PNG, JPEG, WebP or GIF, up to 256 KB; larger pictures are scaled down to fit 32 KB on the miner). Included in Settings Backup.</p>
        <input type="file" id="logoFile" accept="image/png,image/jpeg,image/webp,image/gif">
        <div class="trow" style="margin-top:8px">
          <div><div class="tl">Hide header logo</div><div class="ts">Hides the logo picture only; the hcukOS wordmark stays</div></div>
          <label class="sw"><input type="checkbox" id="cLogoHide" onchange="hideLogo(this.checked)"><span></span></label>
        </div>
        <div class="brow">
          <button class="btn sec sm" type="button" onclick="uploadLogo()">Upload Logo</button>
          <button class="btn sec sm" type="button" onclick="resetLogo()">Reset to default</button>
        </div>
        <hr style="border:0;border-top:1px solid var(--bd);margin:14px 0">
        <div class="ch"><span class="ct">Settings <b>Backup &amp; Restore</b></span></div>
        <p class="hint" style="margin-top:0">Export all miner settings (plus Swarm IPs, Celebration choices, Auto Restart, pool presets and the custom header logo) as JSON, or restore a saved backup cleanly.</p>
        <div class="brow">
          <button class="btn pu" onclick="downloadBackup()">Download Backup JSON</button>
        </div>
        <div style="margin-top:12px">
          <label style="font-size:12px;font-weight:700;color:var(--mut);display:block;margin-bottom:4px">Restore from JSON file</label>
          <input type="file" id="restFile" accept=".json,application/json">
          <div class="brow">
            <button class="btn sec" onclick="restoreBackup()">Restore Backup</button>
          </div>
        </div>
      </div>
    </div>

    <div class="g2">
      <div class="card ac-or">
        <div class="ch"><span class="ct">Buy Me a <b>Coffee</b> &#9889;</span><span class="pill or">Lightning</span></div>
        <div class="coffee">
          <svg class="coffee-qr" viewBox="0 0 37 37" shape-rendering="crispEdges" role="img" aria-label="Lightning address QR code">
            <rect width="37" height="37" fill="#fff"/><path fill="#000" d="${DONATE_QR_PATH}"/>
          </svg>
          <div style="flex:1;min-width:190px">
            <div class="sl">Lightning Address</div>
            <div class="coffee-addr">
              <code id="lnAddr">chasingtheblocks@mannabitcoin.com</code>
              <button class="btn or" id="btnCopyLn" onclick="copyLn()">COPY</button>
            </div>
            <p class="hint">Donations are completely optional and just a thank-you. They don't add or unlock anything, because hcukOS is already fully unlocked.</p>
          </div>
        </div>
      </div>

      <div class="card ac-gn">
        <div class="ch"><span class="ct">OTA Firmware <b>Update</b> &amp; Power</span><span class="pill gn" id="otaPill">Dual-OTA</span></div>
        <div style="padding:10px 12px;border-radius:10px;background:var(--card2);border:1px solid var(--bd);margin-bottom:11px">
          <div style="display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap">
            <div><div class="tl">GitHub Update Checker</div><div class="ts" id="updCur">Installed: hcukOS v0.1.0-beta.6</div></div>
            <div style="display:flex;align-items:center;gap:10px">
              <label style="font-size:11.5px;color:var(--mut);display:flex;align-items:center;gap:5px;cursor:pointer"><input type="checkbox" class="chk" id="cIncPre" checked> Pre-releases</label>
              <button class="btn sec sm" type="button" id="btnChkUpd" onclick="checkUpdates()">Check for Updates</button>
            </div>
          </div>
          <div class="hint" id="updRes" style="margin-top:6px">Checks <code>tadets-hash/hcukOS-CYD</code> using full semver (browser-side, 0 ESP32 RAM).</div>
        </div>
        <p class="hint" style="margin-top:0">Upload a matching <code>*-app-update.bin</code> image (never upload a merged <code>*-factory.bin</code> here). Settings are kept.</p>
        <input type="file" id="otaFile" accept=".bin">
        <div class="pbar hide" id="otaBarWrap"><i id="otaBar" style="width:0%"></i></div>
        <div class="hint" id="otaMsg"></div>
        <div class="brow">
          <button class="btn pri" onclick="uploadOta()">Upload &amp; Flash</button>
          <button class="btn sec" id="btnReboot" onclick="askPower('reboot')">Reboot</button>
          <button class="btn bad" id="btnFReset" onclick="askPower('factory')">Factory Reset</button>
        </div>
      </div>
    </div>

    <div class="card">
      <div class="ch"><span class="ct">About &amp; <b>Credits</b></span><span class="pill" id="abInfo">--</span></div>
      <p style="margin:0 0 6px"><span class="wm"><span class="wm-hc">hc</span><span class="wm-uk">uk</span><span class="wm-os">OS</span></span> <b>CYD</b> brings the Tabit-style Set B interface, Primary + Backup pool failover/failback, flash-persisted Best Shares + 365-day daily ring, NTP Quiet Hours, browser-polled Swarm monitoring, Settings Backup/Restore, and Dual-OTA web updates to ESP32 NerdMiner boards.</p>
      <p style="margin:0 0 6px;color:var(--mut)">Warm shout-outs to <b>BitMaker-hub</b> (NerdMiner_v2), <b>HenrysCat</b> (NerdMiner-Modded, pipelined HW SHA-256), and <b>zotas238</b> (NerdMiner-UARTurbo, S3 batched PIE SHA technique). Upstream MIT license and copyright notices are preserved.</p>
      <p style="margin:0"><b>Designed, directed, and hardware-tested by @HashChaserUK &middot; Built with Grok Bot</b></p>
    </div>
  </section>

  <footer class="ft"><span class="wm"><span class="wm-hc">hc</span><span class="wm-uk">uk</span><span class="wm-os">OS</span></span> CYD &middot; Designed, directed, and hardware-tested by @HashChaserUK &middot; Built with Grok Bot</footer>
</div>
<div id="celFx"></div>
<div id="toast"></div>
`;

const JS = String.raw`
const el = id => document.getElementById(id);
const MS_LIST = [
  { v: 1, l: "1" }, { v: 10, l: "10" }, { v: 100, l: "100" }, { v: 1e3, l: "1K" },
  { v: 1e4, l: "10K" }, { v: 1e5, l: "100K" }, { v: 1e6, l: "1M" }, { v: 1e7, l: "10M" },
  { v: 1e8, l: "100M" }, { v: 1e9, l: "1G" }, { v: 1e12, l: "1T" }
];
let S = null, CFG = null, HIST = [], curTab = "dash", cfgUnlocked = false, pwArm = null;
let prevAllBest = null, prevAllBlk = null;

function toast(msg, err) {
  const t = el("toast");
  t.textContent = msg;
  t.className = err ? "show err" : "show";
  clearTimeout(toast._t);
  toast._t = setTimeout(() => { t.className = ""; }, 3400);
}

function fmtDiff(d) {
  d = Number(d) || 0;
  if (d <= 0) return "0";
  if (d >= 1e12) return (d / 1e12).toFixed(2) + "T";
  if (d >= 1e9) return (d / 1e9).toFixed(2) + "G";
  if (d >= 1e6) return (d / 1e6).toFixed(2) + "M";
  if (d >= 1e3) return (d / 1e3).toFixed(2) + "K";
  if (d >= 1) return d.toFixed(2);
  if (d >= 0.01) return d.toFixed(4);
  return d.toPrecision(3);
}

function fmtUp(s) {
  s = Math.max(0, Math.floor(Number(s) || 0));
  const d = Math.floor(s / 86400), h = Math.floor((s % 86400) / 3600), m = Math.floor((s % 3600) / 60), sc = s % 60;
  if (d) return d + "d " + h + "h " + m + "m";
  if (h) return h + "h " + m + "m";
  return m + "m " + sc + "s";
}

function fmtTs(ts, hasEp, fallback) {
  if (hasEp && Number(ts) > 1700000000) return new Date(Number(ts) * 1000).toLocaleString();
  return fallback || "--";
}

function minToTime(m) {
  m = Math.max(0, Math.min(1439, Number(m) || 0));
  return String(Math.floor(m / 60)).padStart(2, "0") + ":" + String(m % 60).padStart(2, "0");
}

function timeToMin(str, def) {
  if (!str || !str.includes(":")) return def;
  const p = str.split(":");
  const h = Number(p[0]), m = Number(p[1]);
  if (isNaN(h) || isNaN(m)) return def;
  return Math.max(0, Math.min(1439, h * 60 + m));
}

function esc(s) {
  return String(s == null ? "" : s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}

// ---- POOL-WALLET QUICK LINK MAP (Live-verified 25 Dec 2026) ----
function isLanHost(h) {
  return /^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.|127\.|localhost$)/.test(h) || h.endsWith(".local");
}

function stripWorker(w) {
  if (!w) return "";
  const s = String(w).trim();
  const i = s.indexOf(".");
  return i > 0 ? s.slice(0, i) : s;
}

function buildPoolWalletUrl(host, port, wallet, customTpl) {
  const h = String(host || "").trim().toLowerCase();
  const p = Number(port) || 0;
  const addr = stripWorker(wallet);
  if (customTpl && customTpl.trim()) {
    return customTpl.trim().replace(/\{address\}/gi, encodeURIComponent(addr));
  }
  if (!h) return "";
  if (h === "z0.rabidmining.com" || h.includes("rabidmining.com")) return "https://pool.rabidmining.com/z0#mystats";
  if (h.includes("directpool.io")) return addr ? ("https://directpool.io/address/" + encodeURIComponent(addr) + "/") : "https://directpool.io/";
  if (h.includes("mineshop.eu")) {
    const cleanBch = addr.replace(/^bitcoincash:/i, "");
    const isBch = h.startsWith("bch.") || /^bitcoincash:/i.test(addr) || /^[qp][a-z0-9]{30,}$/i.test(cleanBch);
    if (isBch) return cleanBch ? ("https://solo.mineshop.eu/miner/bch/?wallet=" + encodeURIComponent(cleanBch)) : "https://solo.mineshop.eu/?coin=bch";
    return addr ? ("https://solo.mineshop.eu/miner/?wallet=" + encodeURIComponent(addr)) : "https://solo.mineshop.eu/";
  }
  if (h.includes("paperclip-xbt.xyz") || h.includes("paperclippool.xyz")) {
    return addr ? ("https://pool.paperclip-xbt.xyz/address/#address=" + encodeURIComponent(addr)) : "https://pool.paperclip-xbt.xyz/address/";
  }
  if (h.includes("harlolabs.com") || h === "34.238.201.48") return "https://pool.harlolabs.com/myaccount/workers";
  if (isLanHost(h)) {
    if (p === 23334) return "http://" + h + ":7152/";
    if (p === 23335 || p === 23336 || p === 28915) return "http://" + h + ":7153/";
    if (p >= 4331 && p <= 4337) return "http://" + h + ":4330/";
    return "http://" + h + "/";
  }
  if (h.includes("public-pool.io")) return addr ? ("https://web.public-pool.io/#/app/" + encodeURIComponent(addr)) : "https://web.public-pool.io/";
  if (h === "eusolo.ckpool.org") return addr ? ("https://eusolo.ckpool.org/users/" + encodeURIComponent(addr)) : "https://eusolo.ckpool.org/";
  if (h.includes("ckpool.org")) return addr ? ("https://solo.ckpool.org/users/" + encodeURIComponent(addr)) : "https://solo.ckpool.org/";
  if (h.includes("ocean.xyz")) return addr ? ("https://ocean.xyz/stats/" + encodeURIComponent(addr)) : "https://ocean.xyz/";
  if (h.includes("braiins") || h.includes("slushpool")) return "https://braiins.com/pool";
  if (h.includes("atlaspool.io")) return "https://atlaspool.io/";
  return "";
}

// ---- CELEBRATIONS (Browser-only, 0 ESP32 RAM) ----
const CEL_KEY = "hcukos_cyd_cel_v1";
function getCel() {
  try {
    const o = JSON.parse(localStorage.getItem(CEL_KEY) || "{}");
    return { best: o.best || "sparks", block: o.block || "confetti" };
  } catch { return { best: "sparks", block: "confetti" }; }
}
function saveCel() {
  const o = { best: el("cCelBest").value, block: el("cCelBlock").value };
  localStorage.setItem(CEL_KEY, JSON.stringify(o));
  toast("Celebration preference saved");
}
function initCelUi() {
  const o = getCel();
  if (el("cCelBest")) el("cCelBest").value = o.best;
  if (el("cCelBlock")) el("cCelBlock").value = o.block;
}
function runCelebration(kind) {
  if (!kind || kind === "off") return;
  const host = el("celFx");
  if (!host) return;
  if (kind === "pulse") {
    const r = document.createElement("div"); r.className = "cel-ring"; host.appendChild(r);
    setTimeout(() => r.remove(), 1450); return;
  }
  if (kind === "star") {
    const s = document.createElement("div"); s.className = "cel-star"; host.appendChild(s);
    setTimeout(() => s.remove(), 1500); return;
  }
  const cv = document.createElement("canvas");
  cv.width = window.innerWidth; cv.height = window.innerHeight;
  cv.style.cssText = "position:fixed;inset:0;width:100%;height:100%";
  host.appendChild(cv);
  const ctx = cv.getContext("2d");
  if (!ctx) { cv.remove(); return; }
  const cols = kind === "sparks" ? ["#f7931a", "#fbbf24", "#fb923c", "#ef4444", "#fde68a"] : ["#2dd4bf", "#f7931a", "#ef3b4d", "#9d6bff", "#22c55e", "#00d4ff"];
  const pts = Array.from({ length: 48 }, () => ({
    x: kind === "sparks" ? cv.width * 0.5 : Math.random() * cv.width,
    y: kind === "sparks" ? cv.height * 0.72 : -15 - Math.random() * 60,
    vx: (Math.random() - 0.5) * (kind === "sparks" ? 9 : 4),
    vy: kind === "sparks" ? (-5 - Math.random() * 8) : (2 + Math.random() * 4),
    sz: 4 + Math.random() * 5,
    c: cols[Math.floor(Math.random() * cols.length)],
    life: 65 + Math.random() * 35
  }));
  let frame = 0;
  function step() {
    ctx.clearRect(0, 0, cv.width, cv.height);
    let alive = false;
    for (const p of pts) {
      if (p.life <= 0) continue;
      alive = true;
      p.x += p.vx; p.y += p.vy; p.vy += 0.16; p.life--;
      ctx.globalAlpha = Math.max(0, p.life / 90);
      ctx.fillStyle = p.c;
      ctx.fillRect(p.x, p.y, p.sz, p.sz * 0.7);
    }
    if (alive && ++frame < 110) requestAnimationFrame(step);
    else cv.remove();
  }
  requestAnimationFrame(step);
}

function switchTab(t) {
  curTab = t;
  document.querySelectorAll(".tab").forEach(b => b.classList.toggle("on", b.dataset.t === t));
  document.querySelectorAll(".pane").forEach(p => p.classList.toggle("on", p.id === "pane-" + t));
  if (location.hash !== "#" + t) history.replaceState(null, "", "#" + t);
  if (t === "best") pollBest();
  if (t === "swarm") pollSwarm();
  if ((t === "pools" || t === "disp" || t === "sys") && !cfgUnlocked) loadConfig(false);
}

el("navTabs").addEventListener("click", e => {
  const b = e.target.closest(".tab");
  if (b && b.dataset.t) switchTab(b.dataset.t);
});

function drawSpark() {
  if (!HIST.length) return;
  const vals = HIST.slice(-60);
  const mn = Math.min(...vals), mx = Math.max(...vals);
  const pad = Math.max(5, (mx - mn) * 0.15);
  const lo = Math.max(0, mn - pad), hi = mx + pad;
  const w = 360, h = 78;
  const pts = vals.map((v, i) => {
    const x = vals.length === 1 ? w : (i / (vals.length - 1)) * w;
    const y = h - 4 - ((v - lo) / (hi - lo || 1)) * (h - 10);
    return [x.toFixed(1), y.toFixed(1)];
  });
  const line = "M" + pts.map(p => p[0] + "," + p[1]).join(" L");
  const area = line + " L" + w + "," + h + " L0," + h + " Z";
  el("spLine").setAttribute("d", line);
  el("spArea").setAttribute("d", area);
  el("spMin").textContent = "Min " + mn.toFixed(1) + " kH/s";
  el("spMax").textContent = "Max " + mx.toFixed(1) + " kH/s";
}

function applyTheme(idx) {
  document.body.className = "t" + (Number(idx) || 0);
}

function renderStatus(d) {
  S = d;
  applyTheme(d.theme);
  const kh = Number(d.hashrate_khs) || 0;
  const devName = (d.device_name && d.device_name.trim()) ? d.device_name.trim() : (d.board || "CYD");
  el("hdrDev").textContent = devName;
  document.title = devName + " | " + kh.toFixed(1) + " kH/s";

  el("pBoard").textContent = d.board || "ESP32";
  el("pVer").textContent = d.hcukos || "v0.1.0-beta.6";
  const ipStr = (d.wifi && d.wifi.ip) || "";
  el("hdrSub").textContent = ipStr || (d.hostname ? (d.hostname + ".local") : "--");
  if (el("updCur")) el("updCur").textContent = "Installed: hcukOS " + (d.hcukos || "v0.1.0-beta.6") + " (" + (d.board || "ESP32") + ")";
  if (ipStr && el("swSub") && !el("swSub").value) { const pts = ipStr.split("."); if (pts.length === 4) el("swSub").value = pts.slice(0, 3).join("."); }
  el("abInfo").textContent = (d.board || "ESP32") + " · " + (d.hcukos || "");

  const dot = el("liveDot"), lt = el("liveTxt");
  if (d.state === "mining") { dot.className = "dot ok"; lt.textContent = "Mining"; }
  else if (d.state === "connecting") { dot.className = "dot warn"; lt.textContent = "Connecting"; }
  else { dot.className = "dot warn"; lt.textContent = d.state || "Starting"; }

  el("dKh").textContent = kh.toFixed(1);
  el("dAvg").textContent = "Avg since boot: " + (Number(d.hashrate_avg_khs) || 0).toFixed(1) + " kH/s";
  if (el("sCore1")) {
    el("sCore1").textContent = (Number(d.core1_hw_khs) || 0).toFixed(1) + " kH/s";
    el("sCore0").textContent = (Number(d.core0_sw_khs) || 0).toFixed(1) + " kH/s";
    el("sCoreTot").textContent = kh.toFixed(1) + " kH/s";
    el("sHwMode").textContent = d.hw_sha_mode || "hw";
  }
  const isBak = !!(d.pool && d.pool.backup);
  const pb = el("dPoolBadge");
  pb.className = isBak ? "pill or" : "pill gn";
  pb.textContent = isBak ? "BACKUP POOL" : "PRIMARY POOL";
  el("dPoolHost").textContent = "Pool: " + (d.pool ? d.pool.address + ":" + d.pool.port : "--");

  const pl = el("dPoolLink");
  const pUrl = d.pool ? buildPoolWalletUrl(d.pool.address, d.pool.port, d.pool.wallet || "", d.custom_pool_url || "") : "";
  if (pUrl) { pl.href = pUrl; pl.classList.remove("hide"); }
  else { pl.classList.add("hide"); }

  const ab = el("dAuthBadge");
  if (d.pool && d.pool.authorized === true) { ab.className = "pill tl"; ab.textContent = "Authorized"; }
  else if (d.pool && d.pool.authorized === false) { ab.className = "pill rd"; ab.textContent = "Auth Refused"; }
  else { ab.className = "pill"; ab.textContent = d.pool && d.pool.subscribed ? "Subscribed" : "Waiting"; }

  const ap = el("pActivePill");
  if (ap) { ap.className = isBak ? "pill or" : "pill gn"; ap.textContent = "Active: " + (isBak ? "Backup" : "Primary"); }

  const qp = el("quietPill");
  if (qp) {
    qp.className = d.quiet_hours_active ? "pill or" : "pill pu";
    qp.textContent = d.quiet_hours_active ? "Quiet Active Now" : (d.clock && d.clock.synced ? ("NTP " + d.clock.time) : "Waiting for NTP");
  }

  const allB = Number(d.all_time_best != null ? d.all_time_best : d.best_diff) || 0;
  const allBlk = Number(d.all_time_blocks != null ? d.all_time_blocks : (d.blocks_found || 0)) || 0;
  if (prevAllBest !== null && allB > prevAllBest) runCelebration(getCel().best);
  if (prevAllBlk !== null && allBlk > prevAllBlk) runCelebration(getCel().block);
  prevAllBest = allB; prevAllBlk = allBlk;

  el("dAcc").textContent = (d.shares_accepted || 0).toLocaleString();
  el("dRej").textContent = "Rejected: " + (d.shares_rejected || 0) + " (" + (d.reject_pct || 0).toFixed(1) + "%)";
  el("dSBest").textContent = fmtDiff(d.session_best != null ? d.session_best : d.best_diff);
  el("dABest").textContent = "All-time: " + fmtDiff(allB);
  el("dBlk").textContent = allBlk;
  el("dSh32").textContent = "32-bit shares: " + (d.shares_32bit || 0);
  el("dDiff").textContent = d.pool && d.pool.difficulty ? fmtDiff(d.pool.difficulty) : "--";
  el("dTmpl").textContent = "Templates: " + (d.templates || 0).toLocaleString();
  el("dUp").textContent = fmtUp(d.uptime_s);
  el("dMHash").textContent = "Total: " + (d.total_mhashes || 0).toLocaleString() + " MH";
  el("dIp").textContent = d.wifi ? d.wifi.ip : "--";
  el("dWifi").textContent = d.wifi ? (d.wifi.ssid + " · " + d.wifi.rssi + " dBm") : "--";
  el("dHeap").textContent = ((d.free_heap || 0) / 1024).toFixed(1) + " KB";
  el("dMinHeap").textContent = "Min free: " + ((d.min_free_heap || 0) / 1024).toFixed(1) + " KB";
  if (d.btc && d.btc.price > 0) el("dBtc").textContent = (d.btc.prefix || "$") + Number(d.btc.price).toLocaleString();
  else el("dBtc").textContent = "--";
  el("dHgt").textContent = d.btc && d.btc.block_height ? ("Height: #" + Number(d.btc.block_height).toLocaleString()) : "Height: --";

  el("jffBanner").classList.toggle("hide", !d.jff_default);
  if (d.default_password != null) {
    el("pwBanner").classList.toggle("hide", !(d.default_password && !d.hide_def_pw_banner));
  }
  if (d.headless) {
    el("tabDisp").classList.add("hide");
    el("dispHeadless").classList.remove("hide");
    el("dispBody").classList.add("hide");
    if (el("lcdAlertBox")) el("lcdAlertBox").classList.add("hide");
  }

  HIST.push(kh);
  if (HIST.length > 120) HIST.shift();
  drawSpark();
}

async function dismissPwBanner() {
  el("pwBanner").classList.add("hide");
  await postConfig({ hide_def_pw_banner: true });
}

async function pollStatus() {
  try {
    const r = await fetch("/api/status", { cache: "no-store" });
    if (!r.ok) throw new Error(r.status);
    renderStatus(await r.json());
  } catch (e) {
    el("liveDot").className = "dot bad";
    el("liveTxt").textContent = "Offline";
  }
}

async function loadHistory() {
  try {
    const r = await fetch("/api/history", { cache: "no-store" });
    if (r.ok) {
      const h = await r.json();
      if (Array.isArray(h.khs) && h.khs.length) { HIST = h.khs.slice(-120); drawSpark(); }
    }
  } catch (e) {}
}

// ---- BEST SHARES + 31-DAY SVG ----
function renderDaily31(arr) {
  const svg = el("bsSvg31");
  if (!svg) return;
  if (!Array.isArray(arr) || !arr.length) {
    svg.innerHTML = "<text x='310' y='82' text-anchor='middle' fill='#8fa0c8' font-size='13'>Waiting for NTP clock sync to populate 31-day history</text>";
    el("bs31Start").textContent = "--";
    el("bs31Peak").textContent = "31d Peak: --";
    return;
  }
  const W = 620, H = 155, padB = 18, padT = 10, plotH = H - padB - padT;
  let peak = 0, peakIdx = -1;
  arr.forEach((x, i) => { const v = Number(x.diff) || 0; if (v > peak) { peak = v; peakIdx = i; } });
  const maxLog = peak > 0 ? Math.log10(1 + peak) : 1;
  const step = W / arr.length;
  const bw = Math.max(6, step - 4);
  let out = "<line x1='0' y1='" + (H - padB) + "' x2='" + W + "' y2='" + (H - padB) + "' stroke='rgba(255,255,255,.12)' stroke-width='1'/>";
  arr.forEach((x, i) => {
    const v = Number(x.diff) || 0;
    const bh = v > 0 ? Math.max(5, (Math.log10(1 + v) / maxLog) * plotH) : 2;
    const rx = (i * step + (step - bw) / 2).toFixed(1);
    const ry = (H - padB - bh).toFixed(1);
    const col = (i === peakIdx && v > 0) ? "#f7931a" : (v > 0 ? "#2dd4bf" : "rgba(143,160,200,.25)");
    out += "<rect class='bar' x='" + rx + "' y='" + ry + "' width='" + bw.toFixed(1) + "' height='" + bh.toFixed(1) + "' rx='2.5' fill='" + col + "' data-d='" + esc(x.date) + "' data-v='" + v + "'><title>" + esc(x.date) + ": " + fmtDiff(v) + "</title></rect>";
  });
  svg.innerHTML = out;
  el("bs31Start").textContent = arr[0].date || "--";
  el("bs31End").textContent = (arr[arr.length - 1].date || "Today") + " (UTC)";
  el("bs31Peak").textContent = peak > 0 ? ("31d Peak: " + fmtDiff(peak) + " (" + arr[peakIdx].date + ")") : "31d Peak: 0";
  svg.onmousemove = svg.onclick = ev => {
    const r = ev.target && ev.target.closest && ev.target.closest("rect.bar");
    if (r) el("bsBarReadout").textContent = r.dataset.d + " · Best: " + fmtDiff(Number(r.dataset.v));
  };
}

async function pollBest() {
  try {
    const r = await fetch("/api/best-shares", { cache: "no-store" });
    if (!r.ok) return;
    const b = await r.json();
    const allB = Number(b.all_time_best) || 0;
    el("bsAll").textContent = fmtDiff(allB);
    el("bsAllTs").textContent = fmtTs(b.all_time_best_ts, b.all_time_best_has_epoch, "Persisted in flash");
    el("bsSess").textContent = fmtDiff(b.session_best);
    el("bsSessTs").textContent = fmtTs(b.session_best_ts, b.session_best_has_epoch, "Since last boot");
    el("bsBlk").textContent = b.all_time_blocks || 0;
    el("bsBlkSub").textContent = "Session: " + (b.session_blocks || 0);
    el("bsClockBadge").textContent = b.clock_synced ? ("NTP Synced · " + new Date((b.now_epoch || 0) * 1000).toLocaleTimeString()) : "Waiting for NTP sync";

    const rl = b.rolling || {};
    const lt = b.lit || {};
    el("bsHistDays").textContent = "Day " + (rl.history_days || 1);
    el("bsRollSub").textContent = "History: Day " + (rl.history_days || 1);
    const map = [["1d", rl.w1d, lt.w1d], ["7d", rl.w7d, lt.w7d], ["30d", rl.w30d, lt.w30d], ["60d", rl.w60d, lt.w60d], ["90d", rl.w90d, lt.w90d], ["120d", rl.w120d, lt.w120d], ["150d", rl.w150d, lt.w150d], ["180d", rl.w180d, lt.w180d], ["210d", rl.w210d, lt.w210d], ["240d", rl.w240d, lt.w240d], ["270d", rl.w270d, lt.w270d], ["300d", rl.w300d, lt.w300d], ["330d", rl.w330d, lt.w330d], ["365d", rl.w365d, lt.w365d]];
    for (const [k, val, isLit] of map) {
      el("rv" + k).textContent = fmtDiff(val);
      const card = el("rc" + k);
      card.classList.toggle("dim", !isLit);
      card.classList.toggle("lit", !!isLit);
    }
    el("rvAll").textContent = fmtDiff(allB);
    renderDaily31(b.daily31 || []);

    const nextMs = MS_LIST.find(m => allB < m.v) || MS_LIST[MS_LIST.length - 1];
    const pct = nextMs ? Math.min(100, (allB / nextMs.v) * 100) : 100;
    el("bsNextMs").textContent = allB >= nextMs.v ? "All milestones hit!" : ("Next: " + nextMs.l + " (" + pct.toFixed(1) + "%)");
    el("bsBar").style.width = pct.toFixed(1) + "%";
    el("msGrid").innerHTML = MS_LIST.map(m => "<div class='ms" + (allB >= m.v ? " hit" : "") + "'>" + m.l + "<small>" + (allB >= m.v ? "ACHIEVED" : "LOCKED") + "</small></div>").join("");

    const rows = Array.isArray(b.top) ? b.top : [];
    if (!rows.length) {
      el("bsRows").innerHTML = "<tr><td colspan='5' style='color:var(--mut)'>No shares recorded yet.</td></tr>";
    } else {
      el("bsRows").innerHTML = rows.map((x, i) => {
        const when = x.has_epoch && x.ts > 1700000000 ? new Date(x.ts * 1000).toLocaleString() : ("Uptime " + fmtUp(x.uptime_s));
        const pBadge = x.backup ? "<span class='pill or'>Backup</span>" : "<span class='pill tl'>Primary</span>";
        const tBadge = x.block ? "<span class='pill gn'>BLOCK!</span>" : "<span class='pill'>Share</span>";
        return "<tr><td><b>#" + (i + 1) + "</b></td><td style='color:var(--tl);font-weight:800'>" + fmtDiff(x.diff) + "</td><td>" + esc(x.pool || "--") + " " + pBadge + "</td><td>" + esc(when) + "</td><td>" + tBadge + "</td></tr>";
      }).join("");
    }
  } catch (e) {}
}

function askResetBs(arm) {
  const box = el("bsResetBox");
  if (arm) {
    box.innerHTML = "<button class='btn bad' onclick='doResetBs()'>Confirm Reset?</button> <button class='btn sec' onclick='askResetBs(false)'>Cancel</button>";
  } else {
    box.innerHTML = "<button class='btn bad' onclick='askResetBs(true)'>Reset Best Shares</button>";
  }
}

async function doResetBs() {
  try {
    const r = await fetch("/api/best-shares/reset", { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("Auth required or failed (" + r.status + ")");
    toast("Best shares & 365d ring reset");
    askResetBs(false);
    pollBest();
    pollStatus();
  } catch (e) { toast(e.message, true); askResetBs(false); }
}

// ---- CONFIG ----
async function loadConfig(interactive) {
  try {
    const r = await fetch("/api/config", { credentials: "same-origin", cache: "no-store" });
    if (r.status === 401) {
      el("poolsAuthCard").classList.remove("hide");
      el("sysAuthCard").classList.remove("hide");
      if (interactive) toast("Authentication cancelled", true);
      return;
    }
    if (!r.ok) throw new Error("HTTP " + r.status);
    CFG = await r.json();
    cfgUnlocked = true;
    el("poolsAuthCard").classList.add("hide");
    el("sysAuthCard").classList.add("hide");
    el("pwBanner").classList.toggle("hide", !(CFG.default_password && !CFG.hide_def_pw_banner));

    el("cBackupEn").checked = !!CFG.backup_enabled;
    el("cFailback").value = CFG.failback_min || 10;
    el("cSugDiff").value = CFG.suggest_diff || 0.001;
    el("cPUrl").value = CFG.pool_url || "";
    el("cPPort").value = CFG.pool_port || 3333;
    el("cPPass").value = CFG.pool_pass || "x";
    el("cPWal").value = CFG.wallet || "";
    el("cBUrl").value = CFG.backup_url || "";
    el("cBPort").value = CFG.backup_port || 0;
    el("cBPass").value = CFG.backup_pass || "";
    el("cBWal").value = CFG.backup_wallet || "";
    el("cCustomPoolUrl").value = CFG.custom_pool_url || "";

    el("cAccent").value = String(CFG.tft_accent || 0);
    el("cBright").value = CFG.brightness != null ? CFG.brightness : 250;
    el("vBright").textContent = el("cBright").value;
    el("cTimeout").value = CFG.screen_timeout || 0;
    el("cInvert").checked = !!CFG.invert_colors;
    el("cFlip").checked = !!CFG.flip_display;
    el("cLedEn").checked = CFG.led_enabled !== false;
    el("cLedScrOff").checked = !!CFG.led_screen_off;
    if (el("cLedScrDim")) el("cLedScrDim").checked = !!CFG.led_screen_dim;
    if (el("cTftRefresh")) el("cTftRefresh").value = String(CFG.tft_refresh_sec || 2);
    if (el("cLcdAlert")) el("cLcdAlert").checked = CFG.lcd_alert !== false;
    if (el("cLowOverhead")) el("cLowOverhead").checked = !!CFG.low_overhead;
    if (el("sv2Note") && CFG.sv2_note) el("sv2Note").textContent = "Stratum V2: " + CFG.sv2_note;
    el("cNightDim").checked = !!CFG.night_dim;
    el("cNightB").value = CFG.night_brightness || 40;
    el("cNightF").value = CFG.night_fade || 60;
    el("cQuietEn").checked = !!CFG.quiet_hours;
    el("cQuietStart").value = minToTime(CFG.quiet_start != null ? CFG.quiet_start : 1320);
    el("cQuietEnd").value = minToTime(CFG.quiet_end != null ? CFG.quiet_end : 420);
    el("cQuietMode").value = String(CFG.quiet_mode || 0);
    el("cQuietBright").value = CFG.quiet_brightness || 20;

    el("cDevName").value = CFG.device_name || "";
    el("cHostHint").textContent = "mDNS: " + (CFG.hostname || "hcukos-cyd") + ".local";
    el("cTheme").value = String(CFG.web_theme || 0);
    el("cTz").value = CFG.timezone || 0;
    el("cCur").value = (CFG.currency || "usd").toLowerCase();
    el("cSaveStats").checked = !!CFG.save_stats;
    loadPresets();
    if (el("cAutoRestart")) el("cAutoRestart").value = String(CFG.auto_restart_hours || 0);
    el("cSysLedEn").checked = CFG.led_enabled !== false;
    el("cShowPwBanner").checked = !CFG.hide_def_pw_banner;
    if (CFG.has_ota) el("otaPill").textContent = "Dual-OTA (" + CFG.ota_slot_kb + " KB)";
    else el("otaPill").textContent = "Single-Slot";
  } catch (e) {
    if (interactive) toast("Failed to load config: " + e.message, true);
  }
}

async function postConfig(payload) {
  try {
    const r = await fetch("/api/config", {
      method: "POST",
      credentials: "same-origin",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });
    const j = await r.json().catch(() => ({ ok: r.ok, message: r.statusText }));
    if (!r.ok || !j.ok) throw new Error(j.message || ("HTTP " + r.status));
    toast(j.message || "Saved!");
    if (j.restart) setTimeout(() => location.reload(), 3500);
    else { loadConfig(false); pollStatus(); }
  } catch (e) { toast(e.message, true); }
}

function savePools() {
  postConfig({
    backup_enabled: el("cBackupEn").checked,
    failback_min: Number(el("cFailback").value) || 10,
    suggest_diff: Number(el("cSugDiff").value) || 0.001,
    pool_url: el("cPUrl").value.trim(),
    pool_port: Number(el("cPPort").value) || 3333,
    pool_pass: el("cPPass").value,
    wallet: el("cPWal").value.trim(),
    backup_url: el("cBUrl").value.trim(),
    backup_port: Number(el("cBPort").value) || 0,
    backup_pass: el("cBPass").value,
    backup_wallet: el("cBWal").value.trim(),
    custom_pool_url: el("cCustomPoolUrl").value.trim()
  });
}

function saveDisplay() {
  postConfig({
    tft_accent: Number(el("cAccent").value) || 0,
    brightness: Number(el("cBright").value),
    screen_timeout: Number(el("cTimeout").value) || 0,
    invert_colors: el("cInvert").checked,
    flip_display: el("cFlip").checked,
    led_enabled: el("cLedEn").checked,
    led_screen_off: el("cLedScrOff").checked,
    led_screen_dim: el("cLedScrDim") ? el("cLedScrDim").checked : false,
    tft_refresh_sec: el("cTftRefresh") ? (Number(el("cTftRefresh").value) || 2) : 2,
    night_dim: el("cNightDim").checked,
    night_brightness: Number(el("cNightB").value) || 40,
    night_fade: Number(el("cNightF").value) || 60,
    quiet_hours: el("cQuietEn").checked,
    quiet_start: timeToMin(el("cQuietStart").value, 1320),
    quiet_end: timeToMin(el("cQuietEnd").value, 420),
    quiet_mode: Number(el("cQuietMode").value) || 0,
    quiet_brightness: Number(el("cQuietBright").value) || 20
  });
}

function saveGeneral() {
  const pw1 = el("cPw1").value, pw2 = el("cPw2").value;
  if (pw1 && pw1 !== pw2) { toast("Passwords do not match", true); return; }
  const p = {
    device_name: el("cDevName").value.trim(),
    web_theme: Number(el("cTheme").value) || 0,
    timezone: Number(el("cTz").value) || 0,
    currency: el("cCur").value,
    save_stats: el("cSaveStats").checked,
    auto_restart_hours: Math.max(0, Math.min(5000, Math.floor(Number(el("cAutoRestart").value) || 0))),
    led_enabled: el("cSysLedEn").checked,
    hide_def_pw_banner: !el("cShowPwBanner").checked,
    low_overhead: el("cLowOverhead") ? el("cLowOverhead").checked : false
  };
  if (pw1) p.web_password = pw1;
  applyTheme(p.web_theme);
  postConfig(p);
  el("cPw1").value = ""; el("cPw2").value = "";
}

// ---- SWARM (Browser-Polled, 0 ESP32 RAM) ----
const SW_KEY = "hcukos_cyd_swarm_v1";
function getSwarm() {
  try { return JSON.parse(localStorage.getItem(SW_KEY) || "[]"); } catch { return []; }
}
function setSwarm(list) { localStorage.setItem(SW_KEY, JSON.stringify(list)); }

function addSwarm() {
  const ip = el("swIp").value.trim().replace(/^https?:\/\//, "").replace(/\/.*$/, "");
  const label = el("swLbl").value.trim();
  if (!ip) { toast("Enter a LAN IP address", true); return; }
  const list = getSwarm();
  if (!list.some(x => x.ip === ip)) list.push({ ip, label: label || ip });
  setSwarm(list);
  el("swIp").value = ""; el("swLbl").value = "";
  pollSwarm();
}

function addSelfSwarm() {
  const ip = (S && S.wifi && S.wifi.ip) || location.hostname;
  if (!ip) return;
  const list = getSwarm();
  const lbl = (S && S.device_name) || (S && S.board) || "CYD";
  if (!list.some(x => x.ip === ip)) list.push({ ip, label: lbl });
  setSwarm(list);
  pollSwarm();
}

function rmSwarm(ip) {
  setSwarm(getSwarm().filter(x => x.ip !== ip));
  pollSwarm();
}

let swView = localStorage.getItem("hcukos_cyd_sw_view") || "cards";
function setSwarmView(v) {
  swView = (v === "list") ? "list" : "cards";
  localStorage.setItem("hcukos_cyd_sw_view", swView);
  if (el("swViewCards")) el("swViewCards").classList.toggle("on", swView === "cards");
  if (el("swViewList")) el("swViewList").classList.toggle("on", swView === "list");
  pollSwarm();
}

function fillRabid(isBackup) {
  if (isBackup) {
    el("cBUrl").value = "z0.rabidmining.com";
    el("cBPort").value = 23333;
    el("cBPass").value = "x";
    el("cBackupEn").checked = true;
    toast("Backup filled with Rabid Mining z0 (:23333). Enter your wallet.worker and Save.");
  } else {
    el("cPUrl").value = "z0.rabidmining.com";
    el("cPPort").value = 23333;
    el("cPPass").value = "x";
    toast("Primary filled with Rabid Mining z0 (:23333). Enter your wallet.worker and Save.");
  }
}

function saveLcdAlert() {
  if (el("cLcdAlert")) postConfig({ lcd_alert: el("cLcdAlert").checked });
}

async function previewLcdAlert(isBlock) {
  try {
    const r = await fetch("/api/lcd-alert-preview" + (isBlock ? "?block=1" : ""), { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("Sign in first (HTTP " + r.status + ")");
    toast(isBlock ? "Block alert sent to CYD LCD (tap screen to dismiss)" : "Best Share alert sent to CYD LCD (tap screen to dismiss)");
  } catch (e) { toast(e.message, true); }
}

function parseSemver(v) {
  const clean = String(v || "").trim().replace(/^v/i, "").split("+")[0];
  const [core, ...preParts] = clean.split("-");
  const nums = core.split(".").map(x => parseInt(x, 10) || 0);
  while (nums.length < 3) nums.push(0);
  const pre = preParts.length ? preParts.join("-").split(".") : [];
  return { nums, pre };
}

function compareSemver(a, b) {
  const pa = parseSemver(a), pb = parseSemver(b);
  for (let i = 0; i < 3; i++) if (pa.nums[i] !== pb.nums[i]) return pa.nums[i] > pb.nums[i] ? 1 : -1;
  if (!pa.pre.length && !pb.pre.length) return 0;
  if (!pa.pre.length) return 1;
  if (!pb.pre.length) return -1;
  const n = Math.max(pa.pre.length, pb.pre.length);
  for (let i = 0; i < n; i++) {
    if (i >= pa.pre.length) return -1;
    if (i >= pb.pre.length) return 1;
    const x = pa.pre[i], y = pb.pre[i];
    const xn = /^\d+$/.test(x), yn = /^\d+$/.test(y);
    if (xn && yn) { const d = Number(x) - Number(y); if (d !== 0) return d > 0 ? 1 : -1; }
    else if (xn !== yn) return xn ? -1 : 1;
    else if (x.toLowerCase() !== y.toLowerCase()) return x.toLowerCase() > y.toLowerCase() ? 1 : -1;
  }
  return 0;
}

async function checkUpdates() {
  const out = el("updRes"), btn = el("btnChkUpd");
  if (!out) return;
  const repo = (S && S.github_repo) || (CFG && CFG.github_repo) || "tadets-hash/hcukOS-CYD";
  const curVer = (S && S.hcukos) || "v0.1.0-beta.6";
  const incPre = el("cIncPre") ? el("cIncPre").checked : true;
  if (btn) btn.disabled = true;
  out.textContent = "Checking GitHub (" + repo + ")...";
  try {
    const r = await fetch("https://api.github.com/repos/" + repo + "/releases", { cache: "no-store" });
    if (r.status === 404) {
      out.innerHTML = "Repository <code>" + esc(repo) + "</code> has no published releases yet. Current: <b>" + esc(curVer) + "</b>.";
      return;
    }
    if (!r.ok) throw new Error("GitHub HTTP " + r.status);
    const rels = (await r.json()).filter(x => !x.draft && (incPre || !x.prerelease));
    if (!rels.length) {
      out.textContent = "No matching releases found on " + repo + ".";
      return;
    }
    rels.sort((a, b) => compareSemver(b.tag_name, a.tag_name));
    const top = rels[0];
    const cmp = compareSemver(top.tag_name, curVer);
    const bid = (S && S.board_id) || "";
    const needle = bid.includes("S3") ? "esp32-s3" : (bid.includes("Headless") ? "esp32-headless" : "cyd-2usb");
    const asset = (top.assets || []).find(a => a.name.toLowerCase().includes(needle) && a.name.toLowerCase().includes("app-update.bin"));
    if (cmp > 0) {
      out.innerHTML = "<b style='color:var(--gn)'>Update available: " + esc(top.tag_name) + "</b> (installed: " + esc(curVer) + ") &middot; " +
        "<a class='plink' href='" + esc(asset ? asset.browser_download_url : top.html_url) + "' target='_blank' rel='noopener noreferrer'>" +
        (asset ? ("Download " + esc(asset.name)) : "View Release") + " &#8599;</a>";
    } else {
      out.innerHTML = "<b style='color:var(--tl)'>Up to date</b> (installed <b>" + esc(curVer) + "</b>; latest on GitHub is <b>" + esc(top.tag_name) + "</b>).";
    }
  } catch (e) {
    out.textContent = "Update check failed: " + e.message;
  } finally {
    if (btn) btn.disabled = false;
  }
}

async function probeMinerIp(ip, timeoutMs) {
  const tryUrl = async (url, kind) => {
    const ctrl = new AbortController();
    const tid = setTimeout(() => ctrl.abort(), timeoutMs);
    try {
      const r = await fetch(url, { signal: ctrl.signal, cache: "no-store" });
      clearTimeout(tid);
      if (!r.ok) return null;
      const d = await r.json();
      if (kind === "cyd" && (d.hashrate_khs != null || d.hcukos)) {
        return { kind: "cyd", label: d.device_name || d.board || ip, khs: Number(d.hashrate_khs) || 0, d };
      }
      if (kind === "axe" && (d.hashRate != null || d.ASICModel || d.hostname)) {
        return { kind: "axe", label: d.hostname || d.ASICModel || ip, khs: (Number(d.hashRate) || 0) * 1e6, d };
      }
    } catch { clearTimeout(tid); }
    return null;
  };
  return (await tryUrl("http://" + ip + "/api/status", "cyd")) || (await tryUrl("http://" + ip + "/api/system/info", "axe"));
}

async function scanSwarm() {
  const btn = el("btnScanSwarm"), st = el("swScanStatus");
  const sub = (el("swSub") && el("swSub").value.trim()) || "";
  if (btn) btn.disabled = true;
  let found = 0;
  const list = getSwarm();
  const addFound = (ip, label) => {
    if (!ip || list.some(x => x.ip === ip)) return;
    list.push({ ip, label: label || ip });
    found++;
  };

  try {
    if (st) st.textContent = "Checking mDNS...";
    try {
      const mr = await fetch("/api/swarm-mdns", { cache: "no-store" });
      if (mr.ok) {
        const mj = await mr.json();
        for (const m of (mj.miners || [])) addFound(m.ip, m.label);
      }
    } catch {}

    if (/^\d+\.\d+\.\d+$/.test(sub)) {
      const ips = [];
      for (let i = 1; i <= 254; i++) ips.push(sub + "." + i);
      const BATCH = 16;
      for (let i = 0; i < ips.length; i += BATCH) {
        if (st) st.textContent = "Scanning " + sub + "." + (i + 1) + "-" + Math.min(254, i + BATCH) + " (" + found + " new)...";
        const res = await Promise.all(ips.slice(i, i + BATCH).map(async ip => {
          const hit = await probeMinerIp(ip, 850);
          return hit ? { ip, label: hit.label } : null;
        }));
        for (const h of res) if (h) addFound(h.ip, h.label);
      }
    }
    setSwarm(list);
    if (st) st.textContent = "Scan complete: " + found + " new miner(s) found.";
    toast("Swarm scan finished (" + found + " new)");
    pollSwarm();
  } finally {
    if (btn) btn.disabled = false;
  }
}

async function pollSwarm() {
  if (el("swViewCards")) el("swViewCards").classList.toggle("on", swView === "cards");
  if (el("swViewList")) el("swViewList").classList.toggle("on", swView === "list");
  const list = getSwarm();
  const grid = el("swGrid");
  if (!list.length) {
    el("swKh").textContent = "0.0 kH/s"; el("swOn").textContent = "0 / 0"; el("swSh").textContent = "0"; el("swBest").textContent = "0";
    grid.className = "sw-grid";
    grid.innerHTML = "<div class='hint'>No miners added yet. Click <b>Auto-Discover LAN</b>, <b>Add This Miner</b>, or enter a LAN IP above.</div>";
    return;
  }
  const res = await Promise.all(list.map(async m => {
    const hit = await probeMinerIp(m.ip, 3000);
    if (!hit) return { m, ok: false };
    return { m, ok: true, kind: hit.kind, d: hit.d, khs: hit.khs };
  }));

  let totKh = 0, online = 0, totSh = 0, bestD = 0;
  for (const x of res) {
    if (x.ok && x.d) {
      online++;
      totKh += x.khs;
      const sh = x.kind === "cyd" ? (Number(x.d.shares_accepted) || 0) : (Number(x.d.sharesAccepted) || 0);
      totSh += sh;
      const b = x.kind === "cyd" ? (Number(x.d.all_time_best != null ? x.d.all_time_best : x.d.best_diff) || 0) : (Number(x.d.bestDiff) || 0);
      if (b > bestD) bestD = b;
    }
  }
  const fmtRate = k => k >= 1e9 ? (k / 1e9).toFixed(2) + " TH/s" : (k >= 1e6 ? (k / 1e6).toFixed(2) + " GH/s" : (k >= 1e3 ? (k / 1e3).toFixed(2) + " MH/s" : k.toFixed(1) + " kH/s"));
  el("swKh").textContent = fmtRate(totKh);
  el("swOn").textContent = online + " / " + list.length;
  el("swSh").textContent = totSh.toLocaleString();
  el("swBest").textContent = fmtDiff(bestD);

  if (swView === "list") {
    grid.className = "";
    grid.innerHTML = "<div style='overflow-x:auto;margin-top:12px'><table class='tbl'><thead><tr><th>Miner</th><th>IP</th><th>Rate</th><th>Shares</th><th>Best Diff</th><th>Pool</th><th></th></tr></thead><tbody>" +
      res.map(x => {
        if (!x.ok) return "<tr><td>" + esc(x.m.label) + "</td><td>" + esc(x.m.ip) + "</td><td><span class='pill rd'>Offline</span></td><td>--</td><td>--</td><td>--</td><td><button class='btn bad sm' onclick=\"rmSwarm('" + esc(x.m.ip) + "')\">Remove</button></td></tr>";
        const d = x.d;
        const title = x.kind === "cyd" ? ((d.device_name && d.device_name.trim()) ? d.device_name.trim() : x.m.label) : (d.hostname || x.m.label);
        const sh = x.kind === "cyd" ? (d.shares_accepted || 0) : (d.sharesAccepted || 0);
        const best = x.kind === "cyd" ? (d.all_time_best != null ? d.all_time_best : d.best_diff) : (d.bestDiff || 0);
        const pool = x.kind === "cyd" ? (d.pool ? d.pool.address + ":" + d.pool.port : "--") : (d.stratumURL || "--");
        return "<tr><td><a href='http://" + esc(x.m.ip) + "/' target='_blank' style='color:var(--tx);font-weight:700'>" + esc(title) + "</a></td><td>" + esc(x.m.ip) + "</td><td style='color:var(--gn);font-weight:700'>" + fmtRate(x.khs) + "</td><td>" + sh + "</td><td>" + fmtDiff(best) + "</td><td>" + esc(pool) + "</td><td><button class='btn bad sm' onclick=\"rmSwarm('" + esc(x.m.ip) + "')\">Remove</button></td></tr>";
      }).join("") + "</tbody></table></div>";
    return;
  }

  grid.className = "sw-grid";
  grid.innerHTML = res.map(x => {
    if (!x.ok) {
      return "<div class='sw-card off'><div class='sw-top'><span class='sw-ip'>" + esc(x.m.label) + "</span><span class='pill rd'>Offline</span></div><div class='ss'>" + esc(x.m.ip) + "</div><div class='brow'><button class='btn bad sm' onclick=\"rmSwarm('" + esc(x.m.ip) + "')\">Remove</button></div></div>";
    }
    const d = x.d;
    const isBak = x.kind === "cyd" && !!(d.pool && d.pool.backup);
    const title = x.kind === "cyd" ? ((d.device_name && d.device_name.trim()) ? d.device_name.trim() : x.m.label) : (d.hostname || x.m.label);
    const sub = x.kind === "cyd" ? (esc(x.m.ip) + " &middot; " + esc(d.board || "ESP32") + " &middot; " + esc(d.hcukos || "")) : (esc(x.m.ip) + " &middot; " + esc(d.ASICModel || "Miner") + " &middot; " + esc(d.version || ""));
    const pool = x.kind === "cyd" ? (d.pool ? d.pool.address + ":" + d.pool.port : "--") : (d.stratumURL || "--");
    const sh = x.kind === "cyd" ? (d.shares_accepted || 0) : (d.sharesAccepted || 0);
    const best = x.kind === "cyd" ? (d.all_time_best != null ? d.all_time_best : d.best_diff) : (d.bestDiff || 0);
    return "<div class='sw-card'><div class='sw-top'><span class='sw-ip'><a href='http://" + esc(x.m.ip) + "/' target='_blank'>" + esc(title) + "</a></span><span class='pill " + (isBak ? "or" : "gn") + "'>" + fmtRate(x.khs) + "</span></div>" +
      "<div class='ss'>" + sub + "</div>" +
      "<div class='ss'>Pool: " + esc(pool) + "</div>" +
      "<div class='ss'>Shares: <b>" + sh + "</b> &middot; Best: <b>" + fmtDiff(best) + "</b></div>" +
      "<div class='brow'><a class='btn sec sm' href='http://" + esc(x.m.ip) + "/' target='_blank'>Open</a><button class='btn bad sm' onclick=\"rmSwarm('" + esc(x.m.ip) + "')\">Remove</button></div></div>";
  }).join("");
}


// ---- beta.6: pool presets + header logo ----
let PRESETS = [];
async function loadPresets() {
  try {
    const j = await (await fetch("/api/presets", { credentials: "same-origin", cache: "no-store" })).json();
    PRESETS = (j.presets || []).map(p => ({ name: p.name || "", url: p.url || "", port: p.port || 0, empty: !!p.empty }));
    while (PRESETS.length < 8) PRESETS.push({ name: "", url: "", port: 0, empty: true });
    if (el("presetState")) el("presetState").textContent = j.custom ? "Custom" : "Defaults";
    renderPresets();
  } catch (e) { /* ignore */ }
}
function renderPresets() {
  const b = el("presetBody"); if (!b) return;
  b.innerHTML = PRESETS.map((p, i) => "<tr><td>" + (i + 1) + "</td>" +
    "<td><input type='text' maxlength='32' id='psN" + i + "' value=\"" + esc(p.name) + "\" placeholder='name'></td>" +
    "<td><input type='text' maxlength='96' id='psU" + i + "' value=\"" + esc(p.url) + "\" placeholder='host'></td>" +
    "<td><input type='number' min='1' max='65535' id='psP" + i + "' value='" + (p.port || "") + "' placeholder='port'></td>" +
    "<td><select id='psT" + i + "'><option value='p'>Primary</option><option value='b'>Backup</option></select></td>" +
    "<td style='white-space:nowrap'>" + (p.empty ? "" : "<button class='btn sec sm' type='button' onclick='applyPreset(" + i + ")'>Apply</button> ") +
    "<button class='btn sec sm' type='button' onclick='savePoolAsPreset(" + i + ")' title='Save the chosen pool (not its wallet / worker) into this preset'>Save pool here</button> " +
    (p.empty ? "" : "<button class='btn bad sm' type='button' onclick='deletePreset(" + i + ")'>Delete</button>") + "</td></tr>").join("");
}
function collectPresets() {
  return PRESETS.map((p, i) => ({ name: el("psN" + i).value.trim(), url: el("psU" + i).value.trim(), port: Number(el("psP" + i).value) || 0 }));
}
async function postPresets(body) {
  const r = await fetch("/api/presets", { method: "POST", credentials: "same-origin", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(j.message || ("HTTP " + r.status + (r.status === 401 ? " (sign in first)" : "")));
  PRESETS = (j.presets || []).map(p => ({ name: p.name || "", url: p.url || "", port: p.port || 0, empty: !!p.empty }));
  if (el("presetState")) el("presetState").textContent = j.custom ? "Custom" : "Defaults";
  renderPresets();
}
async function savePresets() {
  try { await postPresets({ presets: collectPresets() }); toast("Presets saved"); } catch (e) { toast("Presets: " + e.message, true); }
}
async function resetPresets() {
  try { await postPresets({ reset: true }); toast("Presets reset to defaults"); } catch (e) { toast("Presets: " + e.message, true); }
}
function applyPreset(i) {
  const p = collectPresets()[i];
  if (!p.url) return;
  const bak = el("psT" + i).value === "b";
  el(bak ? "cBUrl" : "cPUrl").value = p.url;
  el(bak ? "cBPort" : "cPPort").value = p.port;
  if (bak) el("cBackupEn").checked = true;
  toast((bak ? "Backup" : "Primary") + " filled with " + (p.name || p.url) + ". Your wallet.worker is unchanged. Press Save Pool Settings.");
}
async function savePoolAsPreset(i) {
  const bak = el("psT" + i).value === "b";
  const list = collectPresets();
  list[i] = { name: list[i].name || (bak ? "Backup pool" : "Primary pool"), url: el(bak ? "cBUrl" : "cPUrl").value.trim(), port: Number(el(bak ? "cBPort" : "cPPort").value) || 0 };
  if (!list[i].url) { toast("That pool has no host to save", true); return; }
  try { await postPresets({ presets: list }); toast("Preset " + (i + 1) + " saved"); } catch (e) { toast("Presets: " + e.message, true); }
}
async function deletePreset(i) {
  const list = collectPresets(); list[i] = { name: "", url: "", port: 0 };
  try { await postPresets({ presets: list }); toast("Preset " + (i + 1) + " deleted"); } catch (e) { toast("Presets: " + e.message, true); }
}

async function loadLogo() {
  try {
    const j = await (await fetch("/api/logo", { cache: "no-store" })).json();
    const img = el("hdrLogoImg"), def = el("hdrLogoDef");
    if (img && def) {
      if (j.hidden) { img.classList.add("hide"); def.classList.add("hide"); }
      else if (j.custom) { img.src = "/api/logo/header?t=" + Date.now(); img.classList.remove("hide"); def.classList.add("hide"); }
      else { img.classList.add("hide"); def.classList.remove("hide"); }
    }
    if (el("cLogoHide")) el("cLogoHide").checked = !!j.hidden;
    if (el("logoState")) el("logoState").textContent = j.hidden ? "Hidden" : (j.custom ? "Custom" : "Default");
  } catch (e) { /* ignore */ }
}
async function shrinkLogo(file) {
  if (file.size <= 32 * 1024) return file;
  const bmp = await createImageBitmap(file);
  let scale = Math.min(1, 480 / Math.max(bmp.width, bmp.height));
  for (let k = 0; k < 8; k++) {
    const c = document.createElement("canvas");
    c.width = Math.max(1, Math.round(bmp.width * scale)); c.height = Math.max(1, Math.round(bmp.height * scale));
    c.getContext("2d").drawImage(bmp, 0, 0, c.width, c.height);
    const blob = await new Promise(res => c.toBlob(res, "image/png"));
    if (blob && blob.size <= 32 * 1024) return blob;
    scale *= 0.75;
  }
  throw new Error("Could not scale the logo under 32 KB");
}
async function uploadLogo() {
  const f = el("logoFile").files[0];
  if (!f) { toast("Choose a logo image first", true); return; }
  if (f.size > 256 * 1024) { toast("Logo must be 256 KB or smaller", true); return; }
  try {
    const blob = await shrinkLogo(f);
    const fd = new FormData(); fd.append("logo", blob, "logo");
    const r = await fetch("/api/logo/header", { method: "POST", credentials: "same-origin", body: fd });
    const j = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(j.message || ("HTTP " + r.status));
    toast("Header logo updated"); loadLogo();
  } catch (e) { toast("Logo upload failed: " + e.message, true); }
}
async function resetLogo() {
  try {
    const r = await fetch("/api/logo/header/reset", { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("HTTP " + r.status);
    toast("Header logo reset to default"); loadLogo();
  } catch (e) { toast("Logo reset failed: " + e.message, true); }
}
async function hideLogo(on) {
  try {
    const r = await fetch("/api/logo/header/hide?on=" + (on ? 1 : 0), { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("HTTP " + r.status);
    loadLogo();
  } catch (e) { toast("Could not change header logo visibility: " + e.message, true); }
}

// ---- BACKUP / RESTORE / COFFEE / OTA / POWER ----
async function downloadBackup() {
  try {
    const r = await fetch("/api/backup", { credentials: "same-origin", cache: "no-store" });
    if (!r.ok) throw new Error("Sign in first (HTTP " + r.status + ")");
    const obj = await r.json();
    const sw = getSwarm();
    if (sw.length) obj.hcukos_swarm = sw;
    obj.hcukos_celebrations = getCel();
    try {
      const li = await (await fetch("/api/logo", { cache: "no-store" })).json();
      if (li.custom) {
        const lb = await (await fetch("/api/logo/header?t=" + Date.now(), { cache: "no-store" })).blob();
        const du = await new Promise((res, rej) => { const fr = new FileReader(); fr.onload = () => res(String(fr.result)); fr.onerror = rej; fr.readAsDataURL(lb); });
        obj.headerLogo = { mime: lb.type || du.slice(5, du.indexOf(";")), data: du.slice(du.indexOf(",") + 1) };
      }
    } catch (e) { /* logo not readable: back up settings anyway */ }
    const blob = new Blob([JSON.stringify(obj, null, 2)], { type: "application/json" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = "hcukos-cyd-settings.json";
    a.click();
    toast("Backup downloaded");
  } catch (e) { toast(e.message, true); }
}

async function restoreBackup() {
  const f = el("restFile").files[0];
  if (!f) { toast("Choose a settings .json file first", true); return; }
  try {
    const txt = await f.text();
    const parsed = JSON.parse(txt);
    if (Array.isArray(parsed.hcukos_swarm)) setSwarm(parsed.hcukos_swarm);
    if (parsed.hcukos_celebrations) { localStorage.setItem(CEL_KEY, JSON.stringify(parsed.hcukos_celebrations)); initCelUi(); }
    // beta.6: the logo travels in the backup but is uploaded separately (restore body limit)
    const lg = parsed.headerLogo;
    delete parsed.headerLogo;
    const fd = new FormData();
    fd.append("backup", new Blob([JSON.stringify(parsed)], { type: "application/json" }), f.name);
    const r = await fetch("/api/restore", { method: "POST", credentials: "same-origin", body: fd });
    const msg = await r.text();
    if (!r.ok) throw new Error(msg || ("HTTP " + r.status));
    if (lg && lg.data) {
      try {
        const bin = atob(lg.data); const arr = new Uint8Array(bin.length);
        for (let i = 0; i < bin.length; i++) arr[i] = bin.charCodeAt(i);
        const lfd = new FormData(); lfd.append("logo", new Blob([arr], { type: lg.mime || "image/png" }), "logo");
        const lr = await fetch("/api/logo/header", { method: "POST", credentials: "same-origin", body: lfd });
        if (!lr.ok) toast("Settings restored, but the header logo could not be restored", true);
      } catch (e) { toast("Settings restored, but the header logo could not be restored", true); }
    }
    loadLogo();
    loadPresets();
    toast(msg);
    if (msg.toLowerCase().includes("restart")) setTimeout(() => location.reload(), 3500);
    else { loadConfig(false); pollStatus(); }
  } catch (e) { toast("Restore failed: " + e.message, true); }
}

function copyLn() {
  const addr = el("lnAddr").textContent.trim();
  const done = () => { el("btnCopyLn").textContent = "COPIED!"; setTimeout(() => { el("btnCopyLn").textContent = "COPY"; }, 1800); toast("Lightning address copied"); };
  if (navigator.clipboard && navigator.clipboard.writeText) navigator.clipboard.writeText(addr).then(done).catch(() => fallbackCopy(addr, done));
  else fallbackCopy(addr, done);
}
function fallbackCopy(t, done) {
  const a = document.createElement("textarea"); a.value = t; document.body.appendChild(a); a.select();
  try { document.execCommand("copy"); done(); } catch { toast("Select and copy manually", true); }
  a.remove();
}

function uploadOta() {
  const f = el("otaFile").files[0];
  if (!f) { toast("Choose an *-app-update.bin file first", true); return; }
  const x = new XMLHttpRequest(), fd = new FormData();
  fd.append("firmware", f, f.name);
  el("otaBarWrap").classList.remove("hide");
  el("otaMsg").textContent = "Uploading " + f.name + "...";
  x.upload.onprogress = e => { if (e.lengthComputable) el("otaBar").style.width = Math.round((e.loaded / e.total) * 100) + "%"; };
  x.onload = () => {
    if (x.status === 200) { el("otaBar").style.width = "100%"; el("otaMsg").textContent = x.responseText; toast("OTA flashed! Rebooting..."); setTimeout(() => location.reload(), 6500); }
    else { el("otaMsg").textContent = x.responseText || ("Error " + x.status); toast("OTA failed", true); }
  };
  x.onerror = () => { el("otaMsg").textContent = "Network error during upload"; toast("OTA upload error", true); };
  x.open("POST", "/update");
  x.withCredentials = true;
  x.send(fd);
}

async function askPower(kind) {
  const btn = el(kind === "reboot" ? "btnReboot" : "btnFReset");
  if (pwArm !== kind) {
    pwArm = kind;
    btn.textContent = kind === "reboot" ? "Confirm Reboot?" : "Confirm Factory Reset?";
    setTimeout(() => { if (pwArm === kind) { pwArm = null; btn.textContent = kind === "reboot" ? "Reboot" : "Factory Reset"; } }, 5000);
    return;
  }
  pwArm = null;
  try {
    const r = await fetch(kind === "reboot" ? "/api/reboot" : "/api/factory-reset", { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("Auth required or failed (" + r.status + ")");
    toast(kind === "reboot" ? "Rebooting miner..." : "Factory reset complete, rebooting...");
    setTimeout(() => location.reload(), 5500);
  } catch (e) { toast(e.message, true); }
}

// ---- INIT ----
initCelUi();
loadLogo();
const initHash = (location.hash || "").replace("#", "");
if (["dash", "pools", "best", "swarm", "disp", "sys"].includes(initHash)) switchTab(initHash);
loadHistory();
pollStatus();
setInterval(pollStatus, 3000);
setInterval(() => { if (curTab === "best") pollBest(); if (curTab === "swarm") pollSwarm(); }, 10000);
`;

// Syntax-check JS before embedding
const tmpJs = path.join(os.tmpdir(), "hcukos_cyd_ui_check.js");
fs.writeFileSync(tmpJs, JS, "utf8");
execFileSync(process.execPath, ["--check", tmpJs], { stdio: "inherit" });
fs.unlinkSync(tmpJs);

const HTML = `<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>hcukOS CYD</title><style>${CSS}</style></head><body class="t0">${HTML_BODY}<script>${JS}</script></body></html>`;

const gz = zlib.gzipSync(Buffer.from(HTML, "utf8"), { level: 9 });
const bytes = [];
for (let i = 0; i < gz.length; i += 16) {
  bytes.push("  " + Array.from(gz.subarray(i, i + 16), b => "0x" + b.toString(16).padStart(2, "0")).join(", "));
}

const outPath = path.resolve(path.dirname(new URL(import.meta.url).pathname), "../src/hcukosWebUi.h");
const header = `#pragma once
// Auto-generated by tools/build_web_ui.mjs — do not hand-edit.
// hcukOS CYD v0.1.0-beta.3 Tabit-style Set B Web GUI (raw: ${HTML.length} B, gzip: ${gz.length} B)
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include <Arduino.h>

static const size_t HCUKOS_UI_GZ_LEN = ${gz.length};
static const uint8_t HCUKOS_UI_GZ[] PROGMEM = {
${bytes.join(",\n")}
};
`;
fs.writeFileSync(outPath, header, "utf8");
console.log(`Wrote ${outPath} (raw ${HTML.length} bytes -> gzip ${gz.length} bytes)`);
