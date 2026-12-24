#!/usr/bin/env node
// Generates src/hcukosWebUi.h (gzipped PROGMEM Tabit-style Set B Web GUI for hcukOS-CYD).
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
import fs from "node:fs";
import zlib from "node:zlib";
import { execFileSync } from "node:child_process";
import os from "node:os";
import path from "node:path";

const DONATE_QR_PATH = "M4 4h1v1h-1zM5 4h1v1h-1zM6 4h1v1h-1zM7 4h1v1h-1zM8 4h1v1h-1zM9 4h1v1h-1zM10 4h1v1h-1zM12 4h1v1h-1zM13 4h1v1h-1zM14 4h1v1h-1zM15 4h1v1h-1zM16 4h1v1h-1zM17 4h1v1h-1zM18 4h1v1h-1zM19 4h1v1h-1zM21 4h1v1h-1zM22 4h1v1h-1zM26 4h1v1h-1zM27 4h1v1h-1zM28 4h1v1h-1zM29 4h1v1h-1zM30 4h1v1h-1zM31 4h1v1h-1zM32 4h1v1h-1zM4 5h1v1h-1zM10 5h1v1h-1zM14 5h1v1h-1zM16 5h1v1h-1zM19 5h1v1h-1zM21 5h1v1h-1zM24 5h1v1h-1zM26 5h1v1h-1zM32 5h1v1h-1zM4 6h1v1h-1zM6 6h1v1h-1zM7 6h1v1h-1zM8 6h1v1h-1zM10 6h1v1h-1zM12 6h1v1h-1zM14 6h1v1h-1zM16 6h1v1h-1zM17 6h1v1h-1zM21 6h1v1h-1zM22 6h1v1h-1zM23 6h1v1h-1zM24 6h1v1h-1zM26 6h1v1h-1zM28 6h1v1h-1zM29 6h1v1h-1zM30 6h1v1h-1zM32 6h1v1h-1zM4 7h1v1h-1zM6 7h1v1h-1zM7 7h1v1h-1zM8 7h1v1h-1zM10 7h1v1h-1zM13 7h1v1h-1zM14 7h1v1h-1zM16 7h1v1h-1zM19 7h1v1h-1zM20 7h1v1h-1zM21 7h1v1h-1zM22 7h1v1h-1zM26 7h1v1h-1zM28 7h1v1h-1zM29 7h1v1h-1zM30 7h1v1h-1zM32 7h1v1h-1zM4 8h1v1h-1zM6 8h1v1h-1zM7 8h1v1h-1zM8 8h1v1h-1zM10 8h1v1h-1zM15 8h1v1h-1zM19 8h1v1h-1zM20 8h1v1h-1zM22 8h1v1h-1zM26 8h1v1h-1zM28 8h1v1h-1zM29 8h1v1h-1zM30 8h1v1h-1zM32 8h1v1h-1zM4 9h1v1h-1zM10 9h1v1h-1zM12 9h1v1h-1zM13 9h1v1h-1zM15 9h1v1h-1zM16 9h1v1h-1zM17 9h1v1h-1zM18 9h1v1h-1zM20 9h1v1h-1zM26 9h1v1h-1zM32 9h1v1h-1zM4 10h1v1h-1zM5 10h1v1h-1zM6 10h1v1h-1zM7 10h1v1h-1zM8 10h1v1h-1zM9 10h1v1h-1zM10 10h1v1h-1zM12 10h1v1h-1zM14 10h1v1h-1zM16 10h1v1h-1zM18 10h1v1h-1zM20 10h1v1h-1zM22 10h1v1h-1zM24 10h1v1h-1zM26 10h1v1h-1zM27 10h1v1h-1zM28 10h1v1h-1zM29 10h1v1h-1zM30 10h1v1h-1zM31 10h1v1h-1zM32 10h1v1h-1zM15 11h1v1h-1zM17 11h1v1h-1zM22 11h1v1h-1zM23 11h1v1h-1zM24 11h1v1h-1zM4 12h1v1h-1zM6 12h1v1h-1zM10 12h1v1h-1zM11 12h1v1h-1zM13 12h1v1h-1zM14 12h1v1h-1zM16 12h1v1h-1zM17 12h1v1h-1zM19 12h1v1h-1zM20 12h1v1h-1zM24 12h1v1h-1zM27 12h1v1h-1zM30 12h1v1h-1zM32 12h1v1h-1zM6 13h1v1h-1zM7 13h1v1h-1zM9 13h1v1h-1zM12 13h1v1h-1zM16 13h1v1h-1zM20 13h1v1h-1zM22 13h1v1h-1zM23 13h1v1h-1zM24 13h1v1h-1zM26 13h1v1h-1zM27 13h1v1h-1zM31 13h1v1h-1zM32 13h1v1h-1zM5 14h1v1h-1zM10 14h1v1h-1zM14 14h1v1h-1zM16 14h1v1h-1zM17 14h1v1h-1zM18 14h1v1h-1zM20 14h1v1h-1zM21 14h1v1h-1zM23 14h1v1h-1zM24 14h1v1h-1zM27 14h1v1h-1zM28 14h1v1h-1zM32 14h1v1h-1zM4 15h1v1h-1zM5 15h1v1h-1zM7 15h1v1h-1zM8 15h1v1h-1zM12 15h1v1h-1zM14 15h1v1h-1zM15 15h1v1h-1zM16 15h1v1h-1zM18 15h1v1h-1zM19 15h1v1h-1zM20 15h1v1h-1zM23 15h1v1h-1zM24 15h1v1h-1zM25 15h1v1h-1zM26 15h1v1h-1zM27 15h1v1h-1zM28 15h1v1h-1zM29 15h1v1h-1zM31 15h1v1h-1zM5 16h1v1h-1zM6 16h1v1h-1zM7 16h1v1h-1zM10 16h1v1h-1zM11 16h1v1h-1zM12 16h1v1h-1zM17 16h1v1h-1zM18 16h1v1h-1zM20 16h1v1h-1zM24 16h1v1h-1zM26 16h1v1h-1zM27 16h1v1h-1zM29 16h1v1h-1zM31 16h1v1h-1zM32 16h1v1h-1zM4 17h1v1h-1zM6 17h1v1h-1zM7 17h1v1h-1zM8 17h1v1h-1zM13 17h1v1h-1zM15 17h1v1h-1zM17 17h1v1h-1zM18 17h1v1h-1zM23 17h1v1h-1zM24 17h1v1h-1zM26 17h1v1h-1zM27 17h1v1h-1zM30 17h1v1h-1zM32 17h1v1h-1zM7 18h1v1h-1zM10 18h1v1h-1zM12 18h1v1h-1zM13 18h1v1h-1zM14 18h1v1h-1zM19 18h1v1h-1zM22 18h1v1h-1zM23 18h1v1h-1zM25 18h1v1h-1zM26 18h1v1h-1zM27 18h1v1h-1zM30 18h1v1h-1zM32 18h1v1h-1zM5 19h1v1h-1zM8 19h1v1h-1zM9 19h1v1h-1zM13 19h1v1h-1zM14 19h1v1h-1zM15 19h1v1h-1zM16 19h1v1h-1zM17 19h1v1h-1zM20 19h1v1h-1zM22 19h1v1h-1zM25 19h1v1h-1zM26 19h1v1h-1zM29 19h1v1h-1zM4 20h1v1h-1zM6 20h1v1h-1zM7 20h1v1h-1zM10 20h1v1h-1zM11 20h1v1h-1zM12 20h1v1h-1zM13 20h1v1h-1zM15 20h1v1h-1zM16 20h1v1h-1zM17 20h1v1h-1zM20 20h1v1h-1zM23 20h1v1h-1zM24 20h1v1h-1zM26 20h1v1h-1zM27 20h1v1h-1zM29 20h1v1h-1zM31 20h1v1h-1zM6 21h1v1h-1zM8 21h1v1h-1zM13 21h1v1h-1zM14 21h1v1h-1zM15 21h1v1h-1zM19 21h1v1h-1zM20 21h1v1h-1zM21 21h1v1h-1zM23 21h1v1h-1zM24 21h1v1h-1zM26 21h1v1h-1zM27 21h1v1h-1zM29 21h1v1h-1zM30 21h1v1h-1zM32 21h1v1h-1zM4 22h1v1h-1zM5 22h1v1h-1zM7 22h1v1h-1zM8 22h1v1h-1zM9 22h1v1h-1zM10 22h1v1h-1zM16 22h1v1h-1zM17 22h1v1h-1zM18 22h1v1h-1zM19 22h1v1h-1zM23 22h1v1h-1zM25 22h1v1h-1zM28 22h1v1h-1zM29 22h1v1h-1zM32 22h1v1h-1zM7 23h1v1h-1zM9 23h1v1h-1zM11 23h1v1h-1zM15 23h1v1h-1zM16 23h1v1h-1zM18 23h1v1h-1zM19 23h1v1h-1zM20 23h1v1h-1zM22 23h1v1h-1zM24 23h1v1h-1zM25 23h1v1h-1zM26 23h1v1h-1zM27 23h1v1h-1zM29 23h1v1h-1zM31 23h1v1h-1zM32 23h1v1h-1zM4 24h1v1h-1zM5 24h1v1h-1zM6 24h1v1h-1zM7 24h1v1h-1zM10 24h1v1h-1zM14 24h1v1h-1zM15 24h1v1h-1zM16 24h1v1h-1zM17 24h1v1h-1zM18 24h1v1h-1zM20 24h1v1h-1zM24 24h1v1h-1zM25 24h1v1h-1zM26 24h1v1h-1zM27 24h1v1h-1zM28 24h1v1h-1zM29 24h1v1h-1zM31 24h1v1h-1zM32 24h1v1h-1zM12 25h1v1h-1zM13 25h1v1h-1zM14 25h1v1h-1zM17 25h1v1h-1zM18 25h1v1h-1zM19 25h1v1h-1zM20 25h1v1h-1zM21 25h1v1h-1zM24 25h1v1h-1zM28 25h1v1h-1zM29 25h1v1h-1zM32 25h1v1h-1zM4 26h1v1h-1zM5 26h1v1h-1zM6 26h1v1h-1zM7 26h1v1h-1zM8 26h1v1h-1zM9 26h1v1h-1zM10 26h1v1h-1zM12 26h1v1h-1zM13 26h1v1h-1zM14 26h1v1h-1zM15 26h1v1h-1zM16 26h1v1h-1zM19 26h1v1h-1zM21 26h1v1h-1zM22 26h1v1h-1zM24 26h1v1h-1zM26 26h1v1h-1zM28 26h1v1h-1zM32 26h1v1h-1zM4 27h1v1h-1zM10 27h1v1h-1zM14 27h1v1h-1zM15 27h1v1h-1zM17 27h1v1h-1zM19 27h1v1h-1zM22 27h1v1h-1zM23 27h1v1h-1zM24 27h1v1h-1zM28 27h1v1h-1zM29 27h1v1h-1zM31 27h1v1h-1zM4 28h1v1h-1zM6 28h1v1h-1zM7 28h1v1h-1zM8 28h1v1h-1zM10 28h1v1h-1zM14 28h1v1h-1zM16 28h1v1h-1zM17 28h1v1h-1zM19 28h1v1h-1zM20 28h1v1h-1zM23 28h1v1h-1zM24 28h1v1h-1zM25 28h1v1h-1zM26 28h1v1h-1zM27 28h1v1h-1zM28 28h1v1h-1zM31 28h1v1h-1zM32 28h1v1h-1zM4 29h1v1h-1zM6 29h1v1h-1zM7 29h1v1h-1zM8 29h1v1h-1zM10 29h1v1h-1zM13 29h1v1h-1zM19 29h1v1h-1zM20 29h1v1h-1zM21 29h1v1h-1zM25 29h1v1h-1zM28 29h1v1h-1zM29 29h1v1h-1zM32 29h1v1h-1zM4 30h1v1h-1zM6 30h1v1h-1zM7 30h1v1h-1zM8 30h1v1h-1zM10 30h1v1h-1zM12 30h1v1h-1zM14 30h1v1h-1zM16 30h1v1h-1zM17 30h1v1h-1zM18 30h1v1h-1zM19 30h1v1h-1zM20 30h1v1h-1zM23 30h1v1h-1zM24 30h1v1h-1zM28 30h1v1h-1zM29 30h1v1h-1zM30 30h1v1h-1zM31 30h1v1h-1zM32 30h1v1h-1zM4 31h1v1h-1zM10 31h1v1h-1zM13 31h1v1h-1zM19 31h1v1h-1zM20 31h1v1h-1zM29 31h1v1h-1zM4 32h1v1h-1zM5 32h1v1h-1zM6 32h1v1h-1zM7 32h1v1h-1zM8 32h1v1h-1zM9 32h1v1h-1zM10 32h1v1h-1zM12 32h1v1h-1zM15 32h1v1h-1zM18 32h1v1h-1zM20 32h1v1h-1zM22 32h1v1h-1zM24 32h1v1h-1zM27 32h1v1h-1zM29 32h1v1h-1zM32 32h1v1h-1z";

const CSS = `
:root{
  --bg:#060b18;--bg2:#0a1224;--card:#0e1830;--card2:#132140;--line:#1e325a;
  --txt:#e9f0ff;--mut:#8ba1c7;--cy:#00d4ff;--or:#ff8c00;--pu:#a855f7;--gn:#22c55e;--rd:#ef4444;
  --acc:var(--or);--acc2:#ffc44d;--sh:0 8px 24px rgba(0,0,0,.35)
}
body.t1{
  --bg:#05060f;--bg2:#090b1a;--card:#0d1026;--card2:#14193a;--line:#2a3166;
  --txt:#eafcff;--mut:#8e9cd4;--acc:var(--cy);--acc2:#ff54be
}
body.t2{
  --bg:#f2f5fb;--bg2:#e8eef8;--card:#ffffff;--card2:#f3f6fc;--line:#cfd9ea;
  --txt:#121e36;--mut:#566685;--acc:#d97706;--acc2:#b45309;--sh:0 6px 18px rgba(15,23,42,.08)
}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(1200px 600px at 10% -10%,rgba(0,212,255,.08),transparent 55%),radial-gradient(900px 500px at 95% 0%,rgba(168,85,247,.08),transparent 50%),var(--bg);color:var(--txt);font:14px/1.48 system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;min-height:100vh}
body.t2{background:var(--bg)}
.wrap{max-width:1040px;margin:0 auto;padding:12px 14px 36px}
header.top{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:8px 0 12px;border-bottom:1px solid var(--line)}
.brand{display:flex;align-items:center;gap:9px}
.logo{width:36px;height:36px;border-radius:10px;display:inline-flex;align-items:center;justify-content:center;background:linear-gradient(135deg,var(--or),#ffc44d);color:#090e1c;font-weight:900;font-size:20px;box-shadow:0 0 18px rgba(255,140,0,.28)}
.btitle{font-size:19px;font-weight:800;letter-spacing:.3px;line-height:1.1}
.btitle b{color:var(--cy)}
.bsub{font-size:11px;color:var(--mut);letter-spacing:.4px}
.pills{display:flex;align-items:center;gap:6px;flex-wrap:wrap;margin-left:auto}
.pill{font-size:11.5px;font-weight:700;padding:3px 9px;border-radius:999px;border:1px solid var(--line);background:var(--card);color:var(--txt);display:inline-flex;align-items:center;gap:5px}
.pill.cy{border-color:rgba(0,212,255,.5);color:var(--cy)}
.pill.or{border-color:rgba(255,140,0,.55);color:var(--or)}
.pill.pu{border-color:rgba(168,85,247,.55);color:var(--pu)}
.pill.gn{border-color:rgba(34,197,94,.55);color:var(--gn)}
.pill.rd{border-color:rgba(239,68,68,.55);color:var(--rd)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--mut);display:inline-block}
.dot.ok{background:var(--gn);box-shadow:0 0 8px var(--gn)}
.dot.warn{background:var(--or);box-shadow:0 0 8px var(--or)}
.dot.bad{background:var(--rd);box-shadow:0 0 8px var(--rd)}
nav.tabs{display:flex;gap:6px;overflow-x:auto;padding:12px 0 14px;scrollbar-width:none}
nav.tabs::-webkit-scrollbar{display:none}
.tab{border:1px solid var(--line);background:var(--card);color:var(--mut);padding:8px 14px;border-radius:10px;font-weight:700;font-size:13px;cursor:pointer;white-space:nowrap;transition:.15s;display:inline-flex;align-items:center;gap:6px}
.tab:hover{color:var(--txt);border-color:rgba(0,212,255,.45)}
.tab.on{background:linear-gradient(135deg,rgba(0,212,255,.16),rgba(168,85,247,.14));border-color:var(--cy);color:var(--txt);box-shadow:0 0 0 1px rgba(0,212,255,.2)}
.pane{display:none}.pane.on{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:15px 16px;margin-bottom:13px;box-shadow:var(--sh);position:relative;overflow:hidden}
.card.ac-cy{border-top:2px solid var(--cy)}
.card.ac-or{border-top:2px solid var(--or)}
.card.ac-pu{border-top:2px solid var(--pu)}
.card.ac-gn{border-top:2px solid var(--gn)}
.ch{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;flex-wrap:wrap}
.ct{font-size:12.5px;font-weight:800;text-transform:uppercase;letter-spacing:.9px;color:var(--mut)}
.ct b{color:var(--cy)}
.g2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:13px}
.g3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:11px}
.g4{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:11px}
@media(max-width:780px){.g4{grid-template-columns:repeat(2,minmax(0,1fr))}.g3{grid-template-columns:repeat(2,minmax(0,1fr))}.g2{grid-template-columns:1fr}}
@media(max-width:460px){.g3{grid-template-columns:1fr}}
.stat{background:var(--card2);border:1px solid var(--line);border-radius:11px;padding:11px 12px}
.sl{font-size:11px;text-transform:uppercase;letter-spacing:.7px;color:var(--mut);font-weight:700}
.sv{font-size:21px;font-weight:800;margin-top:3px;font-variant-numeric:tabular-nums;line-height:1.15}
.sv.cy{color:var(--cy)}.sv.or{color:var(--or)}.sv.pu{color:var(--pu)}.sv.gn{color:var(--gn)}.sv.rd{color:var(--rd)}
.ss{font-size:11.5px;color:var(--mut);margin-top:3px}
.hero{display:grid;grid-template-columns:minmax(200px,260px) 1fr;gap:14px;align-items:center}
@media(max-width:680px){.hero{grid-template-columns:1fr}}
.hr-big{font-size:40px;font-weight:900;letter-spacing:-.5px;font-variant-numeric:tabular-nums;line-height:1;background:linear-gradient(90deg,var(--cy),var(--pu));-webkit-background-clip:text;background-clip:text;color:transparent}
.hr-unit{font-size:16px;font-weight:800;color:var(--mut);margin-left:4px}
.spark{width:100%;height:78px;display:block}
.banner{background:linear-gradient(135deg,rgba(255,140,0,.13),rgba(168,85,247,.1));border:1px solid rgba(255,140,0,.45);border-radius:12px;padding:10px 13px;margin-bottom:13px;font-size:13px;display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.banner.warn{border-color:rgba(239,68,68,.55);background:rgba(239,68,68,.1)}
.fgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:11px}
@media(max-width:640px){.fgrid{grid-template-columns:1fr}}
.fld{display:flex;flex-direction:column;gap:4px}
.fld.full{grid-column:1/-1}
.fld label{font-size:12px;font-weight:700;color:var(--mut)}
input[type=text],input[type=number],input[type=password],select,input[type=file]{
  width:100%;padding:8px 10px;border-radius:9px;border:1px solid var(--line);
  background:var(--bg2);color:var(--txt);font:inherit;outline:none;transition:.15s
}
input:focus,select:focus{border-color:var(--cy);box-shadow:0 0 0 2px rgba(0,212,255,.16)}
input[type=range]{width:100%;accent-color:var(--cy)}
/* Sleek slider-pill toggle */
.trow{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:8px 10px;border-radius:10px;background:var(--card2);border:1px solid var(--line)}
.trow .tl{font-size:13px;font-weight:600}.trow .ts{font-size:11.5px;color:var(--mut)}
.sw{position:relative;display:inline-block;width:42px;height:24px;flex:0 0 42px;cursor:pointer}
.sw input{opacity:0;width:0;height:0;position:absolute}
.sw span{position:absolute;inset:0;background:var(--bg2);border:1px solid var(--line);border-radius:999px;transition:.18s}
.sw span:before{content:"";position:absolute;width:18px;height:18px;left:2px;top:2px;border-radius:50%;background:var(--mut);transition:.18s}
.sw input:checked+span{background:rgba(0,212,255,.22);border-color:var(--cy)}
.sw input:checked+span:before{transform:translateX(18px);background:var(--cy);box-shadow:0 0 8px rgba(0,212,255,.6)}
/* Neat centred checkbox */
.chk{display:inline-flex;align-items:center;gap:8px;cursor:pointer;font-size:13px;font-weight:600;user-select:none}
.chk input{appearance:none;-webkit-appearance:none;width:18px;height:18px;margin:0;border-radius:5px;border:1.5px solid var(--line);background:var(--bg2);display:grid;place-content:center;cursor:pointer;transition:.15s;flex:0 0 18px}
.chk input:checked{background:var(--cy);border-color:var(--cy)}
.chk input:checked:after{content:"";width:5px;height:9px;border:solid #06101e;border-width:0 2.2px 2.2px 0;transform:rotate(45deg) translate(-1px,-1px)}
/* Buttons */
.btn{border:0;border-radius:9px;padding:8px 14px;font:700 13px/1.2 inherit;cursor:pointer;display:inline-flex;align-items:center;justify-content:center;gap:6px;transition:.15s;text-decoration:none}
.btn.pri{background:linear-gradient(135deg,var(--cy),#38bdf8);color:#06101e}
.btn.or{background:linear-gradient(135deg,var(--or),#ffb830);color:#0c0f18}
.btn.pu{background:linear-gradient(135deg,var(--pu),#c084fc);color:#0c0818}
.btn.sec{background:var(--card2);color:var(--txt);border:1px solid var(--line)}
.btn.bad{background:rgba(239,68,68,.16);color:#ff7b86;border:1px solid rgba(239,68,68,.45)}
.btn:hover{filter:brightness(1.08)}.btn:disabled{opacity:.5;cursor:not-allowed}
.brow{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin-top:12px}
/* Tables & Milestones */
.tbl{width:100%;border-collapse:collapse;font-size:13px}
.tbl th{text-align:left;font-size:11px;text-transform:uppercase;letter-spacing:.7px;color:var(--mut);padding:7px 8px;border-bottom:1px solid var(--line)}
.tbl td{padding:8px;border-bottom:1px solid rgba(30,50,90,.45);font-variant-numeric:tabular-nums}
.tbl tr:last-child td{border-bottom:0}
.ms-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(84px,1fr));gap:7px;margin-top:8px}
.ms{border:1px solid var(--line);background:var(--card2);border-radius:9px;padding:7px 6px;text-align:center;font-size:12px;font-weight:800;color:var(--mut)}
.ms.hit{border-color:rgba(34,197,94,.6);background:rgba(34,197,94,.12);color:var(--gn)}
.ms small{display:block;font-size:10px;font-weight:600;opacity:.8}
.pbar{height:8px;border-radius:999px;background:var(--bg2);border:1px solid var(--line);overflow:hidden;margin-top:8px}
.pbar>i{display:block;height:100%;background:linear-gradient(90deg,var(--cy),var(--pu),var(--or));transition:width .3s}
/* Swarm */
.sw-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(275px,1fr));gap:12px;margin-top:12px}
.sw-card{background:var(--card2);border:1px solid var(--line);border-radius:12px;padding:12px;display:flex;flex-direction:column;gap:8px}
.sw-card.on{border-left:3px solid var(--gn)}.sw-card.off{border-left:3px solid var(--rd);opacity:.78}
.sw-kv{display:grid;grid-template-columns:repeat(2,1fr);gap:6px;font-size:12px}
.sw-kv b{display:block;font-size:14px;font-variant-numeric:tabular-nums}
/* Coffee card */
.coffee{display:flex;gap:14px;align-items:center;flex-wrap:wrap}
.coffee-qr{width:118px;height:118px;border-radius:10px;flex:0 0 118px;border:2px solid rgba(255,140,0,.45);background:#fff}
.coffee-addr{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin:6px 0}
.coffee-addr code{background:var(--bg2);border:1px solid var(--line);padding:5px 9px;border-radius:8px;font-size:12.5px;color:var(--or);word-break:break-all}
/* Toast */
#toast{position:fixed;bottom:16px;right:16px;z-index:99;padding:10px 15px;border-radius:10px;font-weight:700;font-size:13px;background:var(--card2);border:1px solid var(--cy);color:var(--txt);box-shadow:var(--sh);opacity:0;pointer-events:none;transition:.2s;max-width:340px}
#toast.show{opacity:1}
#toast.err{border-color:var(--rd);color:#ff9aa3}
.hint{font-size:12px;color:var(--mut);margin:5px 0 0}
footer.ft{margin-top:20px;text-align:center;color:var(--mut);font-size:12px;line-height:1.7}
footer.ft b{color:var(--txt)}
.hide{display:none!important}
`;

const HTML_BODY = `
<div class="wrap">
  <header class="top">
    <div class="brand">
      <span class="logo">&#8383;</span>
      <div>
        <div class="btitle">hcuk<b>OS</b> <span style="font-size:12px;color:var(--or);font-weight:800">CYD</span></div>
        <div class="bsub" id="hdrSub">ESP32 Solo Miner</div>
      </div>
    </div>
    <div class="pills">
      <span class="pill cy" id="pBoard">--</span>
      <span class="pill pu" id="pVer">--</span>
      <span class="pill" id="pLive"><span class="dot" id="liveDot"></span><span id="liveTxt">Connecting</span></span>
    </div>
  </header>

  <nav class="tabs" id="navTabs">
    <button class="tab on" data-t="dash">Dashboard</button>
    <button class="tab" data-t="pools">Pools</button>
    <button class="tab" data-t="best">Best Shares</button>
    <button class="tab" data-t="swarm">Swarm</button>
    <button class="tab" data-t="disp" id="tabDisp">Display</button>
    <button class="tab" data-t="sys">System</button>
  </nav>

  <div id="jffBanner" class="banner hide">
    <span>&#128155; Factory default active: donating hashrate to <b>Justice for Fury</b> (<code>bc1qjrgp&#8230;w6p84</code>) on <b>stratum.directpool.io:3333</b> (backup <code>public-pool.io:13333</code>). Set your own pool &amp; BTC address on the <b>Pools</b> tab anytime.</span>
  </div>
  <div id="pwBanner" class="banner warn hide">
    <span>&#9888;&#65039; Default web password (<code>MineYourCoins</code>) is still active. Change it on the <b>System</b> tab.</span>
  </div>

  <!-- DASHBOARD -->
  <section class="pane on" id="pane-dash">
    <div class="card ac-cy">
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
          <div class="ss" id="dPoolHost">Pool: --</div>
        </div>
        <div>
          <svg class="spark" id="spark" viewBox="0 0 360 78" preserveAspectRatio="none">
            <defs><linearGradient id="sg" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#00d4ff" stop-opacity=".35"/><stop offset="100%" stop-color="#00d4ff" stop-opacity="0"/></linearGradient></defs>
            <path id="spArea" fill="url(#sg)" d=""/>
            <path id="spLine" fill="none" stroke="#00d4ff" stroke-width="2" d=""/>
          </svg>
          <div class="ss" style="display:flex;justify-content:space-between"><span id="spMin">Min --</span><span id="spMax">Max --</span></div>
        </div>
      </div>
    </div>

    <div class="g4">
      <div class="stat"><div class="sl">Shares Accepted</div><div class="sv gn" id="dAcc">0</div><div class="ss" id="dRej">Rejected: 0 (0.0%)</div></div>
      <div class="stat"><div class="sl">Session Best Diff</div><div class="sv cy" id="dSBest">0</div><div class="ss" id="dABest">All-time: 0</div></div>
      <div class="stat"><div class="sl">Blocks Found</div><div class="sv or" id="dBlk">0</div><div class="ss" id="dSh32">32-bit shares: 0</div></div>
      <div class="stat"><div class="sl">Pool Difficulty</div><div class="sv pu" id="dDiff">--</div><div class="ss" id="dTmpl">Templates: 0</div></div>
    </div>

    <div class="g4" style="margin-top:11px">
      <div class="stat"><div class="sl">Uptime</div><div class="sv" id="dUp">--</div><div class="ss" id="dMHash">Total: 0 MH</div></div>
      <div class="stat"><div class="sl">Wi-Fi &amp; IP</div><div class="sv" style="font-size:17px" id="dIp">--</div><div class="ss" id="dWifi">RSSI: -- dBm</div></div>
      <div class="stat"><div class="sl">Free Heap</div><div class="sv" id="dHeap">--</div><div class="ss" id="dMinHeap">Min free: --</div></div>
      <div class="stat"><div class="sl">Bitcoin Network</div><div class="sv" style="font-size:17px" id="dBtc">--</div><div class="ss" id="dHgt">Height: --</div></div>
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
        <div class="card ac-cy">
          <div class="ch"><span class="ct"><b>Primary</b> Pool</span><span class="pill cy">Slot 1</span></div>
          <div class="fgrid">
            <div class="fld full"><label for="cPUrl">Pool Host / URL</label><input type="text" id="cPUrl" placeholder="stratum.directpool.io"></div>
            <div class="fld"><label for="cPPort">Port</label><input type="number" id="cPPort" min="1" max="65535" value="3333"></div>
            <div class="fld"><label for="cPPass">Password</label><input type="text" id="cPPass" value="x"></div>
            <div class="fld full"><label for="cPWal">BTC Address / Worker</label><input type="text" id="cPWal" maxlength="79" placeholder="bc1q....worker"></div>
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

      <div class="brow">
        <button class="btn pri" id="btnSavePools" onclick="savePools()">Save Pool Settings</button>
        <span class="hint" style="margin:0">Applies live without rebooting the miner.</span>
      </div>
    </div>
  </section>

  <!-- BEST SHARES -->
  <section class="pane" id="pane-best">
    <div class="g4">
      <div class="stat"><div class="sl">Session Best</div><div class="sv cy" id="bsSess">0</div><div class="ss">Since last boot</div></div>
      <div class="stat"><div class="sl">All-Time Best</div><div class="sv pu" id="bsAll">0</div><div class="ss">Persisted in flash</div></div>
      <div class="stat"><div class="sl">24h / 7d Best</div><div class="sv or" id="bsWin">0</div><div class="ss" id="bsWinSub">7d: 0</div></div>
      <div class="stat"><div class="sl">Blocks Found</div><div class="sv gn" id="bsBlk">0</div><div class="ss" id="bsBlkSub">Session: 0</div></div>
    </div>

    <div class="card ac-gn" style="margin-top:13px">
      <div class="ch"><span class="ct">Difficulty <b>Milestones</b></span><span class="pill gn" id="bsNextMs">Next: --</span></div>
      <div class="pbar"><i id="bsBar" style="width:0%"></i></div>
      <div class="ms-grid" id="msGrid"></div>
    </div>

    <div class="card ac-pu">
      <div class="ch">
        <span class="ct">Top 10 <b>Shares Log</b> (Flash Persisted)</span>
        <div id="bsResetBox">
          <button class="btn bad" onclick="askResetBs(true)">Reset Best Shares</button>
        </div>
      </div>
      <div style="overflow-x:auto">
        <table class="tbl">
          <thead><tr><th>#</th><th>Difficulty</th><th>Pool</th><th>Time / Uptime</th><th>Type</th></tr></thead>
          <tbody id="bsRows"><tr><td colspan="5" style="color:var(--mut)">No shares recorded yet.</td></tr></tbody>
        </table>
      </div>
    </div>
  </section>

  <!-- SWARM -->
  <section class="pane" id="pane-swarm">
    <div class="card ac-cy">
      <div class="ch"><span class="ct">CYD / ESP32 <b>Swarm Fleet</b></span><span class="pill cy">Browser-Polled &middot; 0 B ESP32 RAM</span></div>
      <div class="g4">
        <div class="stat"><div class="sl">Miners Online</div><div class="sv gn" id="swOn">0 / 0</div></div>
        <div class="stat"><div class="sl">Combined Hashrate</div><div class="sv cy" id="swKh">0 kH/s</div></div>
        <div class="stat"><div class="sl">Total Shares</div><div class="sv pu" id="swSh">0</div></div>
        <div class="stat"><div class="sl">Fleet Best Diff</div><div class="sv or" id="swBest">0</div></div>
      </div>
      <div class="brow" style="margin-top:14px">
        <input type="text" id="swIp" placeholder="LAN IP (e.g. 192.168.50.12)" style="max-width:220px">
        <input type="text" id="swLbl" placeholder="Label (e.g. CYD01)" style="max-width:180px">
        <button class="btn pri" onclick="addSwarm()">Add Miner</button>
        <button class="btn sec" onclick="addSelfSwarm()">Add This Miner</button>
        <button class="btn sec" onclick="pollSwarm()">Refresh Now</button>
      </div>
      <p class="hint">Saved in browser storage and automatically included in Settings Backup / Restore JSON.</p>
      <div class="sw-grid" id="swGrid"></div>
    </div>
  </section>

  <!-- DISPLAY -->
  <section class="pane" id="pane-disp">
    <div id="dispHeadless" class="card ac-pu hide">
      <div class="ch"><span class="ct">Headless <b>ESP32</b></span></div>
      <p style="margin:0;color:var(--mut)">This firmware build is for a headless bare ESP32 board (no TFT LCD). Display controls do not apply.</p>
    </div>
    <div id="dispBody">
      <div class="card ac-or">
        <div class="ch"><span class="ct">2.8&quot; TFT <b>Display Controls</b></span></div>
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
            <div><div class="tl">Invert Display Colours</div><div class="ts">Restarts board on change</div></div>
            <label class="sw"><input type="checkbox" id="cInvert"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">Flip Display 180&deg;</div><div class="ts">USB on left &middot; restarts on change</div></div>
            <label class="sw"><input type="checkbox" id="cFlip"><span></span></label>
          </div>
          <div class="trow">
            <div><div class="tl">Night Dimming</div><div class="ts">Auto-dim at night</div></div>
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
        <div class="brow">
          <button class="btn or" onclick="saveDisplay()">Save Display Settings</button>
        </div>
      </div>
    </div>
  </section>

  <!-- SYSTEM -->
  <section class="pane" id="pane-sys">
    <div id="sysAuthCard" class="card ac-or hide">
      <div class="ch"><span class="ct">Unlock <b>System Settings</b></span></div>
      <p style="margin:0 0 10px">Sign in with user <code>admin</code> and your web password to manage settings, backup/restore, OTA, and reboot.</p>
      <button class="btn pri" onclick="loadConfig(true)">Unlock Settings</button>
    </div>

    <div class="g2" id="sysBody">
      <div class="card ac-cy">
        <div class="ch"><span class="ct">General &amp; <b>Appearance</b></span></div>
        <div class="fgrid">
          <div class="fld">
            <label for="cTheme">Web UI Theme</label>
            <select id="cTheme">
              <option value="0">Dark Navy (Tabit default)</option>
              <option value="1">Cyber Neon</option>
              <option value="2">Clean Light</option>
            </select>
          </div>
          <div class="fld">
            <label for="cTz">Timezone (UTC offset)</label>
            <input type="number" id="cTz" min="-12" max="14" value="0">
          </div>
          <div class="fld">
            <label for="cCur">BTC Price Currency</label>
            <select id="cCur">
              <option value="usd">USD ($)</option>
              <option value="gbp">GBP (&pound;)</option>
              <option value="eur">EUR (&euro;)</option>
              <option value="cad">CAD</option>
              <option value="aud">AUD</option>
              <option value="chf">CHF</option>
              <option value="jpy">JPY</option>
            </select>
          </div>
          <div class="trow">
            <div><div class="tl">Save Mining Stats</div><div class="ts">Persist counters to NVS</div></div>
            <label class="sw"><input type="checkbox" id="cSaveStats"><span></span></label>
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
        <div class="ch"><span class="ct">Settings <b>Backup &amp; Restore</b></span></div>
        <p class="hint" style="margin-top:0">Export all miner settings (plus your Swarm IP list) as JSON, or restore a saved backup cleanly.</p>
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
      <p style="margin:0 0 6px"><b>hcukOS CYD</b> brings the Tabit-style Set B interface, Primary + Backup pool failover/failback, flash-persisted Best Shares, browser-polled Swarm monitoring, Settings Backup/Restore, and Dual-OTA web updates to ESP32 NerdMiner boards.</p>
      <p style="margin:0 0 6px;color:var(--mut)">Warm shout-outs to <b>BitMaker-hub</b> (NerdMiner_v2) and <b>HenrysCat</b> (NerdMiner-Modded, pipelined HW SHA-256). Upstream MIT license and copyright notices are preserved.</p>
      <p style="margin:0"><b>Designed, directed, and hardware-tested by @HashChaserUK &middot; Built with Grok Bot</b></p>
    </div>
  </section>

  <footer class="ft"><b>hcukOS CYD</b> &middot; Designed, directed, and hardware-tested by @HashChaserUK &middot; Built with Grok Bot</footer>
</div>
<div id="toast"></div>
`;

const JS = String.raw`
const el = id => document.getElementById(id);
const MS_LIST = [
  {v:0.01,l:"0.01"},{v:0.1,l:"0.1"},{v:1,l:"1 (32b)"},{v:10,l:"10"},
  {v:100,l:"100"},{v:1e3,l:"1K"},{v:1e4,l:"10K"},{v:1e5,l:"100K"},
  {v:1e6,l:"1M"},{v:1e9,l:"1G"}
];
let S = null, CFG = null, HIST = [], curTab = "dash", cfgUnlocked = false, pwArm = "";

function toast(msg, err) {
  const t = el("toast");
  t.textContent = msg;
  t.className = err ? "show err" : "show";
  clearTimeout(t._tid);
  t._tid = setTimeout(() => { t.className = ""; }, 3200);
}

function fmtDiff(d) {
  d = Number(d) || 0;
  if (d >= 1e12) return (d/1e12).toFixed(2) + "T";
  if (d >= 1e9) return (d/1e9).toFixed(2) + "G";
  if (d >= 1e6) return (d/1e6).toFixed(2) + "M";
  if (d >= 1e3) return (d/1e3).toFixed(2) + "K";
  if (d >= 10) return d.toFixed(2);
  if (d >= 1) return d.toFixed(3);
  if (d > 0) return d.toFixed(4);
  return "0";
}

function fmtUp(s) {
  s = Math.max(0, Math.floor(Number(s) || 0));
  const d = Math.floor(s / 86400), h = Math.floor((s % 86400) / 3600), m = Math.floor((s % 3600) / 60), sc = s % 60;
  if (d > 0) return d + "d " + h + "h " + m + "m";
  if (h > 0) return h + "h " + m + "m " + sc + "s";
  return m + "m " + sc + "s";
}

function esc(s) {
  return String(s == null ? "" : s).replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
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

document.querySelectorAll(".tab").forEach(b => b.addEventListener("click", () => switchTab(b.dataset.t)));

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
  el("pBoard").textContent = d.board || "ESP32";
  el("pVer").textContent = d.hcukos || "v0.1.0-beta.2";
  el("hdrSub").textContent = (d.board_id || "") + (d.wifi && d.wifi.ip ? " · " + d.wifi.ip : "");
  el("abInfo").textContent = (d.board || "ESP32") + " · " + (d.hcukos || "");

  const dot = el("liveDot"), lt = el("liveTxt");
  if (d.state === "mining") { dot.className = "dot ok"; lt.textContent = "Mining"; }
  else if (d.state === "connecting") { dot.className = "dot warn"; lt.textContent = "Connecting"; }
  else { dot.className = "dot warn"; lt.textContent = d.state || "Starting"; }

  const kh = Number(d.hashrate_khs) || 0;
  el("dKh").textContent = kh.toFixed(1);
  el("dAvg").textContent = "Avg since boot: " + (Number(d.hashrate_avg_khs) || 0).toFixed(1) + " kH/s";
  const isBak = !!(d.pool && d.pool.backup);
  const pb = el("dPoolBadge");
  pb.className = isBak ? "pill or" : "pill gn";
  pb.textContent = isBak ? "BACKUP POOL" : "PRIMARY POOL";
  el("dPoolHost").textContent = "Pool: " + (d.pool ? d.pool.address + ":" + d.pool.port : "--");

  const ab = el("dAuthBadge");
  if (d.pool && d.pool.authorized === true) { ab.className = "pill cy"; ab.textContent = "Authorized"; }
  else if (d.pool && d.pool.authorized === false) { ab.className = "pill rd"; ab.textContent = "Auth Refused"; }
  else { ab.className = "pill"; ab.textContent = d.pool && d.pool.subscribed ? "Subscribed" : "Waiting"; }

  const ap = el("pActivePill");
  if (ap) { ap.className = isBak ? "pill or" : "pill gn"; ap.textContent = "Active: " + (isBak ? "Backup" : "Primary"); }

  el("dAcc").textContent = (d.shares_accepted || 0).toLocaleString();
  el("dRej").textContent = "Rejected: " + (d.shares_rejected || 0) + " (" + (d.reject_pct || 0).toFixed(1) + "%)";
  el("dSBest").textContent = fmtDiff(d.session_best != null ? d.session_best : d.best_diff);
  el("dABest").textContent = "All-time: " + fmtDiff(d.all_time_best != null ? d.all_time_best : d.best_diff);
  el("dBlk").textContent = d.all_time_blocks != null ? d.all_time_blocks : (d.blocks_found || 0);
  el("dSh32").textContent = "32-bit shares: " + (d.shares_32bit || 0);
  el("dDiff").textContent = d.pool && d.pool.difficulty ? fmtDiff(d.pool.difficulty) : "--";
  el("dTmpl").textContent = "Templates: " + (d.templates || 0).toLocaleString();
  el("dUp").textContent = fmtUp(d.uptime_s);
  el("dMHash").textContent = "Total: " + (d.total_mhashes || 0).toLocaleString() + " MH";
  el("dIp").textContent = d.wifi ? d.wifi.ip : "--";
  el("dWifi").textContent = d.wifi ? (d.wifi.ssid + " · " + d.wifi.rssi + " dBm") : "--";
  el("dHeap").textContent = ((d.free_heap || 0) / 1024).toFixed(1) + " KB";
  el("dMinHeap").textContent = "Min free: " + ((d.min_free_heap || 0) / 1024).toFixed(1) + " KB";
  if (d.btc && d.btc.price > 0) {
    el("dBtc").textContent = (d.btc.prefix || "$") + Number(d.btc.price).toLocaleString();
  } else { el("dBtc").textContent = "--"; }
  el("dHgt").textContent = d.btc && d.btc.block_height ? ("Height: #" + Number(d.btc.block_height).toLocaleString()) : "Height: --";

  el("jffBanner").classList.toggle("hide", !d.jff_default);
  if (d.headless) {
    el("tabDisp").classList.add("hide");
    el("dispHeadless").classList.remove("hide");
    el("dispBody").classList.add("hide");
  }

  HIST.push(kh);
  if (HIST.length > 120) HIST.shift();
  drawSpark();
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

// ---- BEST SHARES ----
async function pollBest() {
  try {
    const r = await fetch("/api/best-shares", { cache: "no-store" });
    if (!r.ok) return;
    const b = await r.json();
    const allB = Number(b.all_time_best) || 0;
    el("bsSess").textContent = fmtDiff(b.session_best);
    el("bsAll").textContent = fmtDiff(allB);
    el("bsWin").textContent = fmtDiff(b.best_24h);
    el("bsWinSub").textContent = "7d: " + fmtDiff(b.best_7d);
    el("bsBlk").textContent = b.all_time_blocks || 0;
    el("bsBlkSub").textContent = "Session: " + (b.session_blocks || 0);

    let nextMs = MS_LIST.find(m => allB < m.v) || MS_LIST[MS_LIST.length - 1];
    const pct = nextMs ? Math.min(100, (allB / nextMs.v) * 100) : 100;
    el("bsNextMs").textContent = allB >= nextMs.v ? "All milestones hit!" : ("Next: " + nextMs.l + " (" + pct.toFixed(1) + "%)");
    el("bsBar").style.width = pct.toFixed(1) + "%";
    el("msGrid").innerHTML = MS_LIST.map(m => "<div class=\"ms" + (allB >= m.v ? " hit" : "") + "\">" + m.l + "<small>" + (allB >= m.v ? "ACHIEVED" : "LOCKED") + "</small></div>").join("");

    const rows = Array.isArray(b.top) ? b.top : [];
    if (!rows.length) {
      el("bsRows").innerHTML = "<tr><td colspan=\"5\" style=\"color:var(--mut)\">No shares recorded yet.</td></tr>";
    } else {
      el("bsRows").innerHTML = rows.map((x, i) => {
        const when = x.has_epoch && x.ts > 1700000000 ? new Date(x.ts * 1000).toLocaleString() : ("Uptime " + fmtUp(x.uptime_s));
        const pBadge = x.backup ? "<span class=\"pill or\">Backup</span>" : "<span class=\"pill cy\">Primary</span>";
        const tBadge = x.block ? "<span class=\"pill gn\">BLOCK!</span>" : "<span class=\"pill\">Share</span>";
        return "<tr><td><b>#" + (i + 1) + "</b></td><td style=\"color:var(--cy);font-weight:800\">" + fmtDiff(x.diff) + "</td><td>" + esc(x.pool || "--") + " " + pBadge + "</td><td>" + esc(when) + "</td><td>" + tBadge + "</td></tr>";
      }).join("");
    }
  } catch (e) {}
}

function askResetBs(arm) {
  const box = el("bsResetBox");
  if (arm) {
    box.innerHTML = "<button class=\"btn bad\" onclick=\"doResetBs()\">Confirm Reset?</button> <button class=\"btn sec\" onclick=\"askResetBs(false)\">Cancel</button>";
  } else {
    box.innerHTML = "<button class=\"btn bad\" onclick=\"askResetBs(true)\">Reset Best Shares</button>";
  }
}

async function doResetBs() {
  try {
    const r = await fetch("/api/best-shares/reset", { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("Auth required or failed (" + r.status + ")");
    toast("Best shares reset");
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
    el("pwBanner").classList.toggle("hide", !CFG.default_password);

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

    el("cAccent").value = String(CFG.tft_accent || 0);
    el("cBright").value = CFG.brightness != null ? CFG.brightness : 250;
    el("vBright").textContent = el("cBright").value;
    el("cTimeout").value = CFG.screen_timeout || 0;
    el("cInvert").checked = !!CFG.invert_colors;
    el("cFlip").checked = !!CFG.flip_display;
    el("cNightDim").checked = !!CFG.night_dim;
    el("cNightB").value = CFG.night_brightness || 40;
    el("cNightF").value = CFG.night_fade || 60;

    el("cTheme").value = String(CFG.web_theme || 0);
    el("cTz").value = CFG.timezone || 0;
    el("cCur").value = (CFG.currency || "usd").toLowerCase();
    el("cSaveStats").checked = !!CFG.save_stats;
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
    backup_wallet: el("cBWal").value.trim()
  });
}

function saveDisplay() {
  postConfig({
    tft_accent: Number(el("cAccent").value) || 0,
    brightness: Number(el("cBright").value),
    screen_timeout: Number(el("cTimeout").value) || 0,
    invert_colors: el("cInvert").checked,
    flip_display: el("cFlip").checked,
    night_dim: el("cNightDim").checked,
    night_brightness: Number(el("cNightB").value) || 40,
    night_fade: Number(el("cNightF").value) || 60
  });
}

function saveGeneral() {
  const pw1 = el("cPw1").value, pw2 = el("cPw2").value;
  if (pw1 && pw1 !== pw2) { toast("Passwords do not match", true); return; }
  const p = {
    web_theme: Number(el("cTheme").value) || 0,
    timezone: Number(el("cTz").value) || 0,
    currency: el("cCur").value,
    save_stats: el("cSaveStats").checked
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
  if (!list.some(x => x.ip === ip)) list.push({ ip, label: (S && S.board) || ip });
  setSwarm(list);
  pollSwarm();
}

function rmSwarm(ip) {
  setSwarm(getSwarm().filter(x => x.ip !== ip));
  pollSwarm();
}

async function pollSwarm() {
  const list = getSwarm();
  const grid = el("swGrid");
  if (!list.length) {
    el("swOn").textContent = "0 / 0"; el("swKh").textContent = "0 kH/s";
    el("swSh").textContent = "0"; el("swBest").textContent = "0";
    grid.innerHTML = "<p class=\"hint\">No miners added yet. Add your CYD or ESP32 LAN IPs above to monitor them together.</p>";
    return;
  }
  const res = await Promise.all(list.map(async m => {
    const ctrl = new AbortController();
    const tid = setTimeout(() => ctrl.abort(), 3500);
    try {
      const r = await fetch("http://" + m.ip + "/api/status", { signal: ctrl.signal, cache: "no-store" });
      clearTimeout(tid);
      if (!r.ok) throw new Error(r.status);
      return { ...m, ok: true, d: await r.json() };
    } catch {
      clearTimeout(tid);
      return { ...m, ok: false, d: null };
    }
  }));
  let on = 0, kh = 0, sh = 0, best = 0;
  res.forEach(x => {
    if (x.ok && x.d) {
      on++;
      kh += Number(x.d.hashrate_khs) || 0;
      sh += Number(x.d.shares_accepted) || 0;
      const b = Number(x.d.all_time_best != null ? x.d.all_time_best : x.d.best_diff) || 0;
      if (b > best) best = b;
    }
  });
  el("swOn").textContent = on + " / " + res.length;
  el("swKh").textContent = kh.toFixed(1) + " kH/s";
  el("swSh").textContent = sh.toLocaleString();
  el("swBest").textContent = fmtDiff(best);
  grid.innerHTML = res.map(x => {
    if (!x.ok) {
      return "<div class=\"sw-card off\"><div class=\"ch\"><b>" + esc(x.label) + "</b><span class=\"pill rd\">Offline</span></div><div class=\"hint\">" + esc(x.ip) + "</div><div class=\"brow\" style=\"margin-top:4px\"><button class=\"btn bad\" onclick=\"rmSwarm('" + esc(x.ip) + "')\">Remove</button></div></div>";
    }
    const d = x.d;
    const isBak = !!(d.pool && d.pool.backup);
    return "<div class=\"sw-card on\"><div class=\"ch\"><div><b>" + esc(x.label) + "</b> <span class=\"hint\">" + esc(x.ip) + "</span></div><span class=\"pill cy\">" + esc(d.board || "ESP32") + "</span></div>" +
      "<div class=\"sw-kv\"><div><span class=\"sl\">Hashrate</span><b style=\"color:var(--cy)\">" + (Number(d.hashrate_khs)||0).toFixed(1) + " kH/s</b></div>" +
      "<div><span class=\"sl\">Best Diff</span><b style=\"color:var(--pu)\">" + fmtDiff(d.all_time_best != null ? d.all_time_best : d.best_diff) + "</b></div>" +
      "<div><span class=\"sl\">Shares</span><b>" + (d.shares_accepted||0) + " / " + (d.shares_rejected||0) + "</b></div>" +
      "<div><span class=\"sl\">Pool</span><b>" + (isBak ? "Backup" : "Primary") + "</b></div></div>" +
      "<div class=\"brow\" style=\"margin-top:4px\"><a class=\"btn sec\" href=\"http://" + esc(x.ip) + "/\" target=\"_blank\" rel=\"noopener\">Open &#8599;</a><button class=\"btn bad\" onclick=\"rmSwarm('" + esc(x.ip) + "')\">Remove</button></div></div>";
  }).join("");
}

// ---- BACKUP / RESTORE ----
async function downloadBackup() {
  try {
    const r = await fetch("/api/backup", { credentials: "same-origin", cache: "no-store" });
    if (!r.ok) throw new Error("Auth required or failed (" + r.status + ")");
    const obj = await r.json();
    const sw = getSwarm();
    if (sw.length) obj.hcukos_swarm = sw;
    const blob = new Blob([JSON.stringify(obj, null, 2)], { type: "application/json" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = "hcukos-cyd-settings.json";
    a.click();
    URL.revokeObjectURL(a.href);
    toast("Backup downloaded");
  } catch (e) { toast(e.message, true); }
}

async function restoreBackup() {
  const f = el("restFile").files[0];
  if (!f) { toast("Choose a JSON backup file first", true); return; }
  try {
    const txt = await f.text();
    const parsed = JSON.parse(txt);
    if (Array.isArray(parsed.hcukos_swarm)) setSwarm(parsed.hcukos_swarm);
    const fd = new FormData();
    fd.append("backup", f, f.name);
    const r = await fetch("/api/restore", { method: "POST", credentials: "same-origin", body: fd });
    const msg = await r.text();
    if (!r.ok) throw new Error(msg || ("HTTP " + r.status));
    toast("Settings restored!");
    loadConfig(false);
    pollStatus();
  } catch (e) { toast("Restore failed: " + e.message, true); }
}

// ---- COFFEE ----
function copyLn() {
  const addr = el("lnAddr").textContent.trim();
  const done = () => { el("btnCopyLn").textContent = "COPIED!"; setTimeout(() => { el("btnCopyLn").textContent = "COPY"; }, 2000); };
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(addr).then(done, () => fallbackCopy(addr, done));
  } else fallbackCopy(addr, done);
}
function fallbackCopy(t, done) {
  const a = document.createElement("textarea"); a.value = t; document.body.appendChild(a); a.select();
  try { document.execCommand("copy"); done(); } catch {} a.remove();
}

// ---- OTA & POWER ----
function uploadOta() {
  const f = el("otaFile").files[0];
  if (!f) { toast("Choose a *-app-update.bin file first", true); return; }
  const x = new XMLHttpRequest(), fd = new FormData();
  fd.append("firmware", f, f.name);
  el("otaBarWrap").classList.remove("hide");
  el("otaBar").style.width = "0%";
  el("otaMsg").textContent = "Uploading " + f.name + "...";
  x.upload.onprogress = ev => {
    if (ev.lengthComputable) el("otaBar").style.width = Math.round(ev.loaded * 100 / ev.total) + "%";
  };
  x.onload = () => {
    el("otaMsg").textContent = x.responseText || ("HTTP " + x.status);
    if (x.status === 200) { toast("Update flashed! Rebooting..."); setTimeout(() => location.reload(), 8000); }
    else toast("OTA failed", true);
  };
  x.onerror = () => { el("otaMsg").textContent = "Upload error"; toast("Upload error", true); };
  x.open("POST", "/update");
  x.withCredentials = true;
  x.send(fd);
}

async function askPower(kind) {
  const btn = el(kind === "reboot" ? "btnReboot" : "btnFReset");
  if (pwArm !== kind) {
    pwArm = kind;
    btn.textContent = kind === "reboot" ? "Confirm Reboot?" : "Confirm Factory Reset?";
    setTimeout(() => { if (pwArm === kind) { pwArm = ""; btn.textContent = kind === "reboot" ? "Reboot" : "Factory Reset"; } }, 5000);
    return;
  }
  pwArm = "";
  try {
    const r = await fetch(kind === "reboot" ? "/api/reboot" : "/api/factory-reset", { method: "POST", credentials: "same-origin" });
    if (!r.ok) throw new Error("Auth required or failed (" + r.status + ")");
    toast(kind === "reboot" ? "Rebooting miner..." : "Factory reset complete, rebooting...");
    setTimeout(() => location.reload(), 6000);
  } catch (e) { toast(e.message, true); }
}

// ---- BOOT ----
const initHash = (location.hash || "").replace("#", "");
if (["dash","pools","best","swarm","disp","sys"].includes(initHash)) switchTab(initHash);
loadHistory();
pollStatus();
setInterval(pollStatus, 3000);
setInterval(() => { if (curTab === "best") pollBest(); if (curTab === "swarm") pollSwarm(); }, 5000);
`;

// Validate JS syntax with node --check!
const tmpJs = path.join(os.tmpdir(), "hcukos_cyd_ui_check.js");
fs.writeFileSync(tmpJs, JS, "utf8");
execFileSync(process.execPath, ["--check", tmpJs], { stdio: "inherit" });
fs.unlinkSync(tmpJs);

const HTML = `<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>hcukOS CYD</title><style>${CSS.trim()}</style></head><body class="t0">${HTML_BODY.trim()}<script>${JS.trim()}</script></body></html>`;

const gz = zlib.gzipSync(Buffer.from(HTML, "utf8"), { level: 9 });
const bytes = [];
for (let i = 0; i < gz.length; i += 16) {
  bytes.push("  " + Array.from(gz.subarray(i, i + 16)).map(b => "0x" + b.toString(16).padStart(2, "0")).join(","));
}

const outPath = path.resolve(path.dirname(new URL(import.meta.url).pathname), "../src/hcukosWebUi.h");
const header = `#pragma once
// Auto-generated by tools/build_web_ui.mjs — DO NOT EDIT BY HAND.
// Tabit-style Set B Web GUI for hcukOS-CYD (gzipped PROGMEM, zero heap cost).
// Raw HTML+CSS+JS: ${HTML.length} bytes -> Gzipped PROGMEM: ${gz.length} bytes.
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

static const size_t HCUKOS_UI_GZ_LEN = ${gz.length};
static const uint8_t HCUKOS_UI_GZ[${gz.length}] PROGMEM = {
${bytes.join(",\n")}
};
`;

fs.writeFileSync(outPath, header, "utf8");
console.log(`Generated ${outPath}: raw=${HTML.length} B, gzipped=${gz.length} B (node --check OK)`);
