// Dokira phone app (served at http://dokira.local) — edit app.html, then regenerate
#pragma once
#include <Arduino.h>
const char APP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="apple-mobile-web-app-title" content="Dokira">
<meta name="theme-color" content="#ffffff">
<meta name="color-scheme" content="light only">
<title>Dokira</title>
<link rel="apple-touch-icon" href="/apple-touch-icon.png">
<link rel="icon" type="image/png" href="/apple-touch-icon.png">
<style>
:root{
  color-scheme: light;
  --ink:#10222E; --ink2:#5E6E7A; --ink3:#9AA7B1;
  --glass:rgba(255,255,255,.58); --glassHi:rgba(255,255,255,.82); --edge:rgba(255,255,255,.9);
  --line:rgba(16,34,46,.08); --field:rgba(16,34,46,.045);
  --accent:#0E7C8E; --accentSoft:rgba(14,124,142,.10); --danger:#D24C4C;
  --shadow:0 10px 34px -14px rgba(24,52,74,.22), 0 2px 6px -2px rgba(24,52,74,.06);
  --display:"Didot","Bodoni 72","Bodoni Moda","Playfair Display",ui-serif,Georgia,serif;
  --text:"Avenir Next","Avenir","Nunito Sans","Segoe UI",system-ui,sans-serif;
  --round:"Avenir Next Rounded","Avenir Next",ui-rounded,system-ui,sans-serif;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:#fff}
body{margin:0 auto;color:var(--ink);font:16.5px/1.4 var(--text);-webkit-font-smoothing:antialiased;letter-spacing:.1px;
  padding:calc(env(safe-area-inset-top) + 12px) 18px calc(env(safe-area-inset-bottom) + 110px);max-width:560px;min-height:100vh}
/* soft colour washes that the glass floats over */
body::before{content:"";position:fixed;inset:-20vh -20vw;z-index:-1;pointer-events:none;
  background:
    radial-gradient(38vmax 30vmax at 12% 8%, rgba(140,240,248,.42), transparent 70%),
    radial-gradient(34vmax 28vmax at 92% 30%, rgba(255,190,220,.38), transparent 70%),
    radial-gradient(40vmax 32vmax at 30% 92%, rgba(205,196,255,.36), transparent 70%),
    #fff;}
button{font:inherit;color:inherit;background:none;border:0;padding:0;cursor:pointer}
:focus-visible{outline:2px solid var(--accent);outline-offset:2px;border-radius:10px}
input,select,textarea{font:inherit;color:var(--ink)}
svg{display:block}

/* ---------- titles ---------- */
.top{display:flex;align-items:center;justify-content:space-between;margin:4px 4px 18px;min-height:52px}
.title{font:400 42px/1 var(--display);letter-spacing:-.3px;margin:0}
.logo{height:30px;display:flex;align-items:center;margin:0}
.logo img{height:100%;width:auto;display:block}
.logo .word{font:400 38px/1 var(--display);letter-spacing:1px}
.conn{font-size:13px;color:var(--ink2);display:flex;align-items:center;gap:7px;padding:7px 12px;border-radius:999px;
  background:var(--glass);border:1px solid var(--edge);backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px)}
.conn i{width:7px;height:7px;border-radius:50%;background:var(--ink3)}
.conn.on i{background:#2DBE6C;box-shadow:0 0 0 3px rgba(45,190,108,.15)}
.head{font:500 13px/1.2 var(--text);letter-spacing:.6px;color:var(--ink2);margin:28px 6px 10px;display:flex;justify-content:space-between;align-items:baseline}
.head button{color:var(--accent);font-size:14px;font-weight:600;letter-spacing:0}
.foot{font-size:13px;color:var(--ink2);margin:10px 6px 0;line-height:1.45}

/* ---------- glass groups ---------- */
.group{background:var(--glass);border:1px solid var(--edge);border-radius:24px;overflow:hidden;box-shadow:var(--shadow);
  backdrop-filter:blur(22px) saturate(1.5);-webkit-backdrop-filter:blur(22px) saturate(1.5)}
.row{display:flex;align-items:center;gap:12px;min-height:54px;padding:11px 18px;position:relative}
.row + .row::before,.row + .sub::before,.sub + .row::before{content:"";position:absolute;top:0;left:18px;right:18px;border-top:1px solid var(--line)}
.row .grow{flex:1;min-width:0}
.row .grow .s{font-size:13px;color:var(--ink2);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.row .val{color:var(--ink2);font-size:15px;text-align:right}
.row.link{color:var(--accent);cursor:pointer;font-weight:500}
.row.link.danger{color:var(--danger)}
.row select{appearance:none;-webkit-appearance:none;border:0;background:none;color:var(--ink2);font-size:15.5px;text-align:right;text-align-last:right;padding:0 2px;max-width:60%}
.chev{color:var(--ink3);font-size:20px;line-height:1}
.sub{padding:4px 18px 18px;position:relative}
.field{width:100%;border:1px solid transparent;background:var(--field);border-radius:14px;padding:13px 14px;font-size:16px;outline:none;transition:border-color .15s, background .15s}
.field:focus{border-color:var(--accent);background:rgba(255,255,255,.9)}
textarea.field{resize:none;height:88px;line-height:1.45}
.lbl{font-size:12.5px;color:var(--ink2);margin:14px 2px 7px;display:block;letter-spacing:.3px}

/* toggles */
.tg{position:relative;width:51px;height:31px;flex:none}
.tg input{position:absolute;opacity:0;inset:0;margin:0;cursor:pointer;z-index:1}
.tg span{position:absolute;inset:0;background:rgba(16,34,46,.12);border-radius:31px;transition:background .2s}
.tg span::after{content:"";position:absolute;left:2px;top:2px;width:27px;height:27px;border-radius:50%;background:#fff;box-shadow:0 3px 8px rgba(0,0,0,.15);transition:transform .2s}
.tg input:checked + span{background:var(--accent)}
.tg input:checked + span::after{transform:translateX(20px)}

/* buttons */
.btn{display:block;width:100%;text-align:center;background:var(--ink);color:#fff;border-radius:16px;padding:15px;font-weight:600;font-size:16px;letter-spacing:.3px;box-shadow:0 10px 24px -12px rgba(16,34,46,.6)}
.btn:disabled{opacity:.35}
.btn.quiet{background:var(--glassHi);color:var(--ink);box-shadow:none;border:1px solid var(--line)}
.pill{background:var(--glassHi);color:var(--ink);border:1px solid var(--edge);box-shadow:var(--shadow);border-radius:999px;padding:8px 16px;font-size:14px;font-weight:600}

/* ---------- home: the mirror ---------- */
.stage{display:flex;flex-direction:column;align-items:center;padding:4px 0 6px}
.device{--d:min(64vw,244px);width:var(--d);height:var(--d);flex:none;border-radius:50%;padding:11px;
  background:linear-gradient(150deg,#ffffff 0%,#EEF2F5 45%,#D9E0E6 100%);
  box-shadow:0 30px 50px -24px rgba(20,48,70,.45), 0 4px 10px rgba(20,48,70,.08), inset 0 1px 1px #fff, inset 0 -2px 4px rgba(20,48,70,.08)}
.device svg{width:100%;height:100%;aspect-ratio:1;border-radius:50%;background:#000;box-shadow:inset 0 0 0 1px rgba(0,0,0,.6)}
.caption{margin-top:18px;font:400 26px/1.15 var(--display);text-align:center}
.caption small{display:block;font:400 14px/1.35 var(--text);color:var(--ink2);margin-top:5px;letter-spacing:.2px}
.capbtn{margin-top:12px}
.blink{transform-box:fill-box;transform-origin:center;animation:blink 5.2s infinite}
.drift{animation:drift 7s ease-in-out infinite}
.bob{animation:bob 2.6s ease-in-out infinite}
.float{animation:float 6s ease-in-out infinite}
@keyframes blink{0%,93%,100%{transform:scaleY(1)}96%{transform:scaleY(.08)}}
@keyframes drift{0%,100%{transform:translate(0,0)}30%{transform:translate(-7px,1px)}65%{transform:translate(6px,-2px)}}
@keyframes bob{0%,100%{transform:translateY(0)}50%{transform:translateY(-5px)}}
@keyframes float{0%,100%{transform:translateY(0)}50%{transform:translateY(-6px)}}
.note{transform-box:fill-box;transform-origin:center;opacity:0;animation:noteUp 3.6s ease-in-out infinite}
@keyframes noteUp{0%{opacity:0;transform:translate(0,12px) rotate(-8deg)}18%{opacity:1}75%{opacity:.85}100%{opacity:0;transform:translate(8px,-30px) rotate(10deg)}}
.eq{animation:eqPulse .55s ease-in-out infinite alternate}
@keyframes eqPulse{from{opacity:.35}to{opacity:1}}
@media (prefers-reduced-motion: reduce){ .blink,.drift,.bob,.float,.eq{animation:none} .note{animation:none;opacity:1} }

/* mood switch */
.seg{display:flex;gap:2px;background:var(--glass);border:1px solid var(--edge);border-radius:18px;padding:4px;margin-top:22px;box-shadow:var(--shadow);
  backdrop-filter:blur(18px);-webkit-backdrop-filter:blur(18px);overflow-x:auto;scrollbar-width:none}
.seg::-webkit-scrollbar{display:none}
.seg button{flex:1 0 auto;padding:9px 10px;border-radius:14px;font-size:14px;font-weight:500;color:var(--ink2);white-space:nowrap;transition:background .2s,color .2s}
.seg button.on{background:#fff;color:var(--ink);font-weight:600;box-shadow:0 4px 12px -4px rgba(20,48,70,.25)}

/* reactions */
.reacts{display:grid;grid-template-columns:repeat(5,1fr);padding:16px 8px 14px}
.reacts button{display:flex;flex-direction:column;align-items:center;gap:8px;font-size:12px;color:var(--ink2);letter-spacing:.3px}
.reacts .ic{width:48px;height:48px;border-radius:50%;background:rgba(255,255,255,.85);border:1px solid var(--edge);box-shadow:0 6px 14px -8px rgba(20,48,70,.35);display:grid;place-items:center;color:var(--ink);transition:transform .1s}
.reacts button:active .ic{transform:scale(.9)}
.presets{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}
.presets button{font-size:13.5px;padding:7px 13px;border-radius:999px;background:rgba(255,255,255,.75);border:1px solid var(--line);color:var(--ink)}

/* ---------- gifs ---------- */
.lib{display:grid;grid-template-columns:repeat(3,1fr);gap:20px 14px;padding:20px 16px}
.tile{display:flex;flex-direction:column;align-items:center;gap:9px;position:relative;font-size:13px;color:var(--ink)}
.tile .disc{width:100%;aspect-ratio:1;border-radius:50%;background:#000;overflow:hidden;border:4px solid #fff;box-shadow:0 10px 22px -12px rgba(20,48,70,.5);transition:box-shadow .2s}
.tile .disc img{width:100%;height:100%;object-fit:cover}
.tile.playing .disc{box-shadow:0 0 0 3px var(--accent),0 10px 22px -12px rgba(20,48,70,.5)}
.tile .nm{max-width:100%;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tile .del{position:absolute;top:-4px;left:-2px;width:26px;height:26px;border-radius:50%;background:var(--danger);color:#fff;display:none;place-items:center;font-size:18px;line-height:1}
.lib.editing .tile .del{display:grid}
.pick{display:flex;flex-direction:column;align-items:center;gap:10px;padding:20px 18px}
.pick img{width:136px;height:136px;border-radius:50%;object-fit:cover;background:#000;border:4px solid #fff;box-shadow:var(--shadow)}
.note{font-size:13px;color:#A5671A;margin:10px 6px 0;line-height:1.45}
.meter{height:4px;border-radius:4px;background:rgba(16,34,46,.08);overflow:hidden;margin:9px 6px 0}
.meter b{display:block;height:100%;background:var(--accent);width:0;transition:width .25s}

/* ---------- reminders ---------- */
.next{background:var(--glass);border:1px solid var(--edge);box-shadow:var(--shadow);backdrop-filter:blur(22px);-webkit-backdrop-filter:blur(22px);
  border-radius:24px;padding:20px 18px;display:flex;gap:16px;align-items:center}
.next .when{font:400 34px/1 var(--display);font-variant-numeric:lining-nums tabular-nums;white-space:nowrap}
.next .what{font-weight:600}
.next .rel{font-size:13.5px;color:var(--ink2);margin-top:3px}
.next .stripe{width:4px;align-self:stretch;border-radius:4px}
.ev .tm{width:72px;flex:none;font-variant-numeric:tabular-nums;font-size:14.5px;color:var(--ink2);white-space:nowrap}
.ev .dotc,.cal .dotc{width:10px;height:10px;border-radius:50%;flex:none}
.dayname{font:400 18px/1 var(--display);color:var(--ink);padding:16px 18px 4px}
.days{display:grid;grid-template-columns:repeat(7,1fr);gap:6px}
.days button{aspect-ratio:1;border-radius:50%;background:var(--field);font-size:14px;font-weight:600;color:var(--ink2)}
.days button.on{background:var(--ink);color:#fff}
.swatches{display:flex;gap:12px}
.swatches button{width:30px;height:30px;border-radius:50%;box-shadow:0 0 0 2px #fff,0 0 0 2px transparent}
.swatches button.on{box-shadow:0 0 0 2px #fff,0 0 0 4px var(--ink2)}
.minis{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.help ol{margin:6px 0 10px;padding-left:20px;font-size:13.5px;color:var(--ink2)}
.help h4{margin:14px 0 0;font:400 17px/1.2 var(--display)}
.empty{padding:20px 18px;color:var(--ink2);font-size:15px}
.minus{display:none;width:22px;height:22px;border-radius:50%;background:var(--danger);color:#fff;place-items:center;font-size:17px;line-height:1;flex:none}
.editing .minus{display:grid}
.editing .tg{display:none}

/* ---------- floating tab bar ---------- */
.tabs{position:fixed;left:0;right:0;bottom:calc(env(safe-area-inset-bottom) + 10px);display:flex;justify-content:center;z-index:5;pointer-events:none}
.tabs nav{display:flex;width:calc(100% - 28px);max-width:440px;pointer-events:auto;padding:7px;border-radius:28px;
  background:rgba(255,255,255,.66);border:1px solid var(--edge);box-shadow:0 18px 40px -16px rgba(20,48,70,.35);
  backdrop-filter:blur(22px) saturate(1.6);-webkit-backdrop-filter:blur(22px) saturate(1.6)}
.tabs button{flex:1;display:flex;flex-direction:column;align-items:center;gap:2px;font-size:10.5px;font-weight:500;color:var(--ink3);padding:6px 0;border-radius:20px;letter-spacing:.3px;transition:background .2s,color .2s}
.tabs button.on{color:var(--ink);background:rgba(255,255,255,.95);box-shadow:0 4px 12px -6px rgba(20,48,70,.3)}
.page{display:none}
.page.on{display:block}
.toast{position:fixed;left:50%;bottom:calc(env(safe-area-inset-bottom) + 98px);transform:translate(-50%,12px);background:rgba(16,34,46,.88);color:#fff;
  backdrop-filter:blur(10px);-webkit-backdrop-filter:blur(10px);padding:11px 18px;border-radius:16px;font-size:14.5px;opacity:0;transition:.22s;pointer-events:none;z-index:9;max-width:88vw;text-align:center}
.toast.show{opacity:1;transform:translate(-50%,0)}
.banner{display:none;background:rgba(255,236,236,.85);border:1px solid #fff;color:#9B2C2C;border-radius:18px;padding:13px 16px;font-size:14.5px;margin-bottom:14px;box-shadow:var(--shadow)}
.banner.show{display:block}
</style>
</head>
<body>

<div class="banner" id="offline">Can't reach Dokira. Join the Wi-Fi network called Dokira (password dokira123), then open 192.168.4.1.</div>

<!-- ================= DOKIRA ================= -->
<section class="page on" id="p-home">
  <div class="top"><h1 class="logo" id="logo"><img src="data:image/png;base64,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" alt="dokira.io"></h1><div class="conn" id="conn"><i></i><span>Connecting</span></div></div>

  <div class="group" id="setupCard" style="display:none;margin-bottom:16px">
    <div class="row"><div class="grow"><div><b>Finish setting up</b></div><div class="s">Dokira needs your Wi-Fi to sync calendars.</div></div></div>
    <div class="row link" onclick="tab('set')"><div class="grow">Choose Wi-Fi network</div><span class="chev">›</span></div>
  </div>

  <div class="stage">
    <div class="device float"><svg id="mirror" viewBox="0 0 240 240" aria-label="Dokira's screen"></svg></div>
    <div class="caption" id="caption">Dokira<small></small></div>
    <button class="pill capbtn" id="capBtn" style="display:none" onclick="stopNow()"></button>
  </div>

  <div class="seg" id="modes" role="tablist">
    <button data-m="0">Normal</button><button data-m="1">Music</button><button data-m="2">Love</button><button data-m="3">Motivation</button><button data-m="4">Clock</button>
  </div>

  <div class="head">React</div>
  <div class="group">
    <div class="reacts">
      <button onclick="act('poke')"><span class="ic"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="2.6" fill="currentColor" stroke="none"/><circle cx="12" cy="12" r="6"/><path d="M5.6 5.6a9 9 0 0 1 12.8 0M18.4 18.4a9 9 0 0 1-12.8 0" opacity=".55"/></svg></span>Poke</button>
      <button onclick="act('angry')"><span class="ic"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"><path d="M13 2.5L5 13.5h6l-1 8 8-11h-6l1-8z"/></svg></span>Angry</button>
      <button onclick="act('dizzy')"><span class="ic"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M12 12.2a1 1 0 1 1 1-1.2 2.6 2.6 0 0 1-2.9 3.2A4.2 4.2 0 0 1 7 9.4a5.8 5.8 0 0 1 7.2-3.6 7.4 7.4 0 0 1 4.6 8.3A9 9 0 0 1 8.5 20.3"/></svg></span>Dizzy</button>
      <button onclick="act('sleep')"><span class="ic"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"><path d="M19.5 14.5A7.5 7.5 0 0 1 9.5 4.5a7.5 7.5 0 1 0 10 10z"/></svg></span>Sleep</button>
      <button onclick="act('wake')"><span class="ic"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="4"/><path d="M12 2.5v2.2M12 19.3v2.2M2.5 12h2.2M19.3 12h2.2M5.3 5.3l1.6 1.6M17.1 17.1l1.6 1.6M5.3 18.7l1.6-1.6M17.1 6.9l1.6-1.6"/></svg></span>Wake</button>
    </div>
  </div>

  <div class="head">Show a message</div>
  <div class="group">
    <div class="sub" style="padding-top:16px">
      <textarea class="field" id="msg" maxlength="120" placeholder="What should Dokira say?"></textarea>
      <div class="presets" id="presets"></div>
    </div>
    <div class="row"><div class="grow">Keep it up for</div>
      <select id="msgSecs"><option value="0">Until I clear it</option><option value="10">10 seconds</option><option value="30">30 seconds</option><option value="60">1 minute</option><option value="300">5 minutes</option></select>
      <span class="chev">›</span></div>
    <div class="row link" onclick="sendMsg()"><div class="grow" style="font-weight:600">Show on Dokira</div></div>
  </div>
  <div class="foot">Letters, numbers and punctuation only. Emoji won't show on Dokira's screen.</div>
</section>

<!-- ================= GIFS ================= -->
<section class="page" id="p-gif">
  <div class="top"><h1 class="title">GIFs</h1></div>

  <div class="group">
    <label class="row link" for="file"><div class="grow">Upload a GIF</div><span class="chev">›</span></label>
    <input type="file" id="file" accept="image/gif" hidden>
    <div class="pick" id="pick" style="display:none">
      <img id="preview" alt="">
      <div class="foot" id="pickInfo" style="margin:0;text-align:center"></div>
      <input class="field" id="gifName" placeholder="Name" style="max-width:260px;text-align:center">
      <div class="meter" id="upBar" style="width:100%;max-width:260px;display:none"><b id="upProg"></b></div>
      <button class="btn" id="upBtn" style="max-width:260px" onclick="upload()">Upload to Dokira</button>
      <button style="color:var(--ink2);font-size:15px" onclick="resetPick()">Cancel</button>
    </div>
  </div>
  <div class="note" id="gifWarn"></div>
  <div class="foot">Square GIFs at 240 × 240 fill Dokira's screen exactly.</div>

  <div class="head">On Dokira <button id="editBtn" onclick="toggleEdit()">Edit</button></div>
  <div class="group"><div class="lib" id="lib"></div></div>
  <div class="foot" id="storage"></div>
  <div class="meter"><b id="storeBar"></b></div>
</section>

<!-- ================= REMINDERS ================= -->
<section class="page" id="p-rem">
  <div class="top"><h1 class="title">Reminders</h1></div>

  <div class="next" id="next" style="display:none"></div>

  <div class="head">Next 48 hours <button onclick="syncNow()">Sync now</button></div>
  <div class="group" id="upcoming"><div class="empty">Loading</div></div>
  <div class="foot" id="syncLine"></div>

  <div class="head">Calendars <button id="calEdit" onclick="toggleListEdit('cal')">Edit</button></div>
  <div class="group" id="calGroup">
    <div id="calList"></div>
    <div class="row link" id="calAddRow" onclick="openForm('cal')"><div class="grow">Add calendar</div><span class="chev">›</span></div>
    <div class="sub" id="calForm" style="display:none">
      <span class="lbl">Name</span><input class="field" id="calName" placeholder="Study" maxlength="22">
      <span class="lbl">Calendar link</span><input class="field" id="calUrl" placeholder="https:// or webcal://" autocapitalize="off" autocorrect="off" spellcheck="false">
      <span class="lbl">Colour</span><div class="swatches" id="calColors"></div>
      <div class="minis" style="margin-top:18px"><button class="btn quiet" onclick="closeForm('cal')">Cancel</button><button class="btn" onclick="addCal()">Add</button></div>
      <div class="help">
        <h4>Google Calendar</h4><ol><li>Open calendar.google.com on a computer and go to Settings.</li><li>Pick the calendar under Settings for my calendars.</li><li>In Integrate calendar, copy the secret address in iCal format.</li></ol>
        <h4>iPhone (iCloud)</h4><ol><li>In the Calendar app, tap Calendars, then the ⓘ next to a calendar.</li><li>Turn on Public Calendar and tap Share Link.</li><li>Anyone with the link can view it, so a separate study calendar works best.</li></ol>
        <h4>Outlook</h4><ol><li>On outlook.com, open Settings, Calendar, Shared calendars.</li><li>Publish a calendar with "Can view all details" and copy the ICS link.</li></ol>
      </div>
    </div>
  </div>
  <div class="foot">Dokira only shows calendars that are switched on. It checks them every 15 minutes.</div>

  <div class="head">My reminders <button id="manEdit" onclick="toggleListEdit('man')">Edit</button></div>
  <div class="group">
    <div id="manList"></div>
    <div class="row link" id="manAddRow" onclick="openForm('man')"><div class="grow">Add reminder</div><span class="chev">›</span></div>
    <div class="sub" id="manForm" style="display:none">
      <span class="lbl">Reminder</span><input class="field" id="manTitle" placeholder="Revise control systems" maxlength="46">
      <div class="minis">
        <div><span class="lbl">Time</span><input class="field" type="time" id="manTime" value="09:00"></div>
        <div><span class="lbl">Repeats</span><select class="field" id="manRep"><option value="w">On certain days</option><option value="o">Just once</option></select></div>
      </div>
      <div id="manDaysWrap"><span class="lbl">Days</span><div class="days" id="manDays"></div></div>
      <div id="manDateWrap" style="display:none"><span class="lbl">Date</span><input class="field" type="date" id="manDate"></div>
      <div class="minis" style="margin-top:18px"><button class="btn quiet" onclick="closeForm('man')">Cancel</button><button class="btn" onclick="addMan()">Add</button></div>
    </div>
  </div>

  <div class="head">How Dokira reminds you</div>
  <div class="group">
    <div class="row"><div class="grow">Heads-up before</div>
      <select id="lead"><option value="0">None</option><option value="5">5 minutes</option><option value="10">10 minutes</option><option value="15">15 minutes</option><option value="30">30 minutes</option><option value="60">1 hour</option></select><span class="chev">›</span></div>
    <div class="row"><div class="grow">Stay on screen</div>
      <select id="remSecs"><option value="30">30 seconds</option><option value="60">1 minute</option><option value="120">2 minutes</option><option value="300">5 minutes</option></select><span class="chev">›</span></div>
    <div class="row link" onclick="testRem()"><div class="grow">Send a test reminder</div></div>
  </div>
  <div class="foot">Dokira rings again when the event starts. Tap its button to dismiss.</div>
</section>

<!-- ================= SETTINGS ================= -->
<section class="page" id="p-set">
  <div class="top"><h1 class="title">Settings</h1></div>

  <div class="head">Wi-Fi</div>
  <div class="group">
    <div class="row"><div class="grow">Network</div><span class="val" id="wifiNow">—</span></div>
    <div class="row"><div class="grow">Dokira's own Wi-Fi<div class="s" id="directInfo">Dokira, password dokira123</div></div><span class="val">192.168.4.1</span></div>
    <div id="nets"></div>
    <div class="row link" onclick="scan()"><div class="grow" id="scanLbl">Find networks</div></div>
    <div class="sub" style="padding-top:12px">
      <span class="lbl" style="margin-top:0">Network name</span><input class="field" id="ssid" autocapitalize="off" autocorrect="off" spellcheck="false">
      <span class="lbl">Password</span><input class="field" id="pass" type="password">
      <button class="btn" style="margin-top:16px" onclick="saveWifi()">Join and restart Dokira</button>
    </div>
  </div>
  <div class="foot">Join Dokira's own Wi-Fi to control it anywhere, no router needed. Calendars sync only while Dokira is on a network with internet.</div>

  <div class="head">Motion</div>
  <div class="group">
    <div class="row"><div class="grow">Look where I tilt<div class="s">Dokira's eyes follow when you tilt it</div></div>
      <label class="tg"><input type="checkbox" id="tilt" onchange="act('tilt')"><span></span></label></div>
  </div>

  <div class="head">Clock</div>
  <div class="group">
    <div class="row"><div class="grow">24-hour time</div>
      <label class="tg"><input type="checkbox" id="clock24"><span></span></label></div>
  </div>
  <div class="foot">Dokira takes the time from your phone each time you open this app.</div>

  <div class="head">This Dokira</div>
  <div class="group" id="device"></div>

  <div class="head">Keep Dokira on your home screen</div>
  <div class="group">
    <div class="row"><div class="grow">iPhone<div class="s">In Safari, tap Share, then Add to Home Screen</div></div></div>
    <div class="row"><div class="grow">Android<div class="s">In Chrome, open the menu, then Add to Home screen</div></div></div>
  </div>
  <div class="foot">If dokira.local doesn't open on Android, use the IP address above.</div>
</section>

<div class="tabs"><nav>
  <button class="on" data-t="home" aria-label="Dokira"><svg width="26" height="26" viewBox="0 0 26 26" fill="none" stroke="currentColor" stroke-width="1.7"><circle cx="13" cy="13" r="10.5"/><rect x="7.6" y="9.6" width="3.6" height="5" rx="1.6" fill="currentColor" stroke="none"/><rect x="14.8" y="9.6" width="3.6" height="5" rx="1.6" fill="currentColor" stroke="none"/></svg>Dokira</button>
  <button data-t="gif" aria-label="GIFs"><svg width="26" height="26" viewBox="0 0 26 26" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linejoin="round"><rect x="3" y="5" width="20" height="16" rx="4"/><path d="M11 10.2v5.6l4.6-2.8z" fill="currentColor"/></svg>GIFs</button>
  <button data-t="rem" aria-label="Reminders"><svg width="26" height="26" viewBox="0 0 26 26" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M7 17.5V12a6 6 0 0 1 12 0v5.5l1.6 2H5.4z"/><path d="M11 21.8a2.2 2.2 0 0 0 4 0"/></svg>Reminders</button>
  <button data-t="set" aria-label="Settings"><svg width="26" height="26" viewBox="0 0 26 26" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"><path d="M4.5 8h10M19 8h2.5M4.5 18H7M11.5 18h10"/><circle cx="16.8" cy="8" r="2.3"/><circle cx="9.2" cy="18" r="2.3"/></svg>Settings</button>
</nav></div>
<div class="toast" id="toast" role="status"></div>

<script>
const $ = id => document.getElementById(id);
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const ascii = s => s.normalize('NFKD').replace(/[‘’]/g,"'").replace(/[“”]/g,'"').replace(/[^\x20-\x7E]/g,'').trim();
const COLORS = ['#3FB8C9','#E2669E','#E0A83A','#4FB477','#8A7CE0','#E07A5F'];
const DAY_LETTERS = ['S','M','T','W','T','F','S'];
const DAY_NAMES = ['Sun','Mon','Tue','Wed','Thu','Fri','Sat'];
const MODES = ['Normal','Music','Love','Motivation','Clock'];
let S = {}, CFG = null, calColor = COLORS[0], manDays = [1,2,3,4,5], editing = false, upFile = null, mirrorKey = '';

function toast(t){ const e=$('toast'); e.textContent=t; e.classList.add('show'); clearTimeout(e._t); e._t=setTimeout(()=>e.classList.remove('show'),2200); }

async function api(path, method='GET', body=null, params=null){
  const url = params ? path + '?' + new URLSearchParams(params) : path;
  const opt = { method };
  if (body !== null){ opt.headers = {'Content-Type':'application/json'}; opt.body = JSON.stringify(body); }
  const r = await fetch(url, opt);
  const j = await r.json().catch(()=>({}));
  if (!r.ok) throw new Error(j.err || ('Dokira replied ' + r.status));
  return j;
}

function tab(t){
  document.querySelectorAll('.tabs button').forEach(b=>b.classList.toggle('on', b.dataset.t===t));
  document.querySelectorAll('.page').forEach(p=>p.classList.toggle('on', p.id==='p-'+t));
  if (t==='gif') loadGifs();
  if (t==='rem') loadUpcoming();
  window.scrollTo(0,0);
}
document.querySelectorAll('.tabs button').forEach(b=>b.onclick=()=>tab(b.dataset.t));

// ================= the mirror: Dokira's face as it is right now =================
const CY='#8CFFFF', PUPIL='#008CFF', SHINE='#C8FFFF';
function eye(cx, open, opts={}){
  const y = opts.y ?? 108, h = Math.max(4, 92*open), col = opts.col || CY;
  let s = `<rect x="${cx-42}" y="${y-h/2}" width="84" height="${h}" rx="${Math.min(38,h/2)}" fill="${col}"/>`;
  if (open > .15) s += `<ellipse cx="${cx}" cy="${y-h/5}" rx="28" ry="${h/7}" fill="${SHINE}" opacity=".8"/>`;
  if (open > .3){
    const py = y + 8;
    if (opts.heart) s += `<path transform="translate(${cx} ${py}) scale(1.05)" d="M0 12C-14 2-14-9-7-11c3-1 6 1 7 4 1-3 4-5 7-4 7 2 7 13-7 23z" fill="#FF4F95"/>`;
    else if (opts.dizzy) s += `<circle cx="${cx}" cy="${py}" r="14" fill="${PUPIL}"/><circle cx="${cx}" cy="${py}" r="9" fill="none" stroke="#fff" stroke-width="1.6"/><circle cx="${cx}" cy="${py}" r="4" fill="none" stroke="#fff" stroke-width="1.6"/>`;
    else s += `<ellipse cx="${cx}" cy="${py}" rx="13" ry="16" fill="${PUPIL}"/><circle cx="${cx+4}" cy="${py-4}" r="3" fill="#fff"/>`;
  }
  return s;
}
function happyEye(cx, y=112){ return `<path d="M${cx-30} ${y+13}L${cx} ${y-15}L${cx+30} ${y+13}" fill="none" stroke="${CY}" stroke-width="10" stroke-linecap="round" stroke-linejoin="round"/>`; }
function closedEyes(y=122){ return `<path d="M42 ${y} L105 ${y+4} M135 ${y+4} L198 ${y}" stroke="#82FFFF" stroke-width="6" stroke-linecap="round"/>`; }
function mouth(kind){
  if (kind==='frown') return `<path d="M98 172 Q120 160 142 172" fill="none" stroke="#FF6E5A" stroke-width="5" stroke-linecap="round"/>`;
  if (kind==='love')  return `<path d="M102 162 Q120 176 138 162" fill="none" stroke="#FF96C8" stroke-width="4" stroke-linecap="round"/>`;
  if (kind==='o')     return `<circle cx="120" cy="166" r="7" fill="none" stroke="#AAA" stroke-width="3.5"/>`;
  if (kind==='flat')  return `<path d="M104 166 H136" stroke="#555" stroke-width="4" stroke-linecap="round"/>`;
  return `<path d="M102 166 Q120 158 138 166" fill="none" stroke="#565656" stroke-width="4" stroke-linecap="round"/>`;
}
function wrapWords(text, max){
  const out=[]; let cur='';
  for (const w of text.split(/\s+/)){ const c = cur ? cur+' '+w : w; if (c.length>max && cur){ out.push(cur); cur=w; } else cur=c; }
  if (cur) out.push(cur);
  return out.slice(0,3);
}
function drawMirror(){
  const key = [S.mode,S.phase,S.overlay,S.gif,S.text,S.rem, S.mode===4 ? Math.floor(Date.now()/60000) : 0].join('|');
  if (key === mirrorKey) return;
  mirrorKey = key;
  let svg = '<defs><clipPath id="c"><circle cx="120" cy="120" r="120"/></clipPath></defs><g clip-path="url(#c)">';
  let cap = MODES[S.mode] ?? 'Dokira', sub = 'Blinking and looking around', btn = '';

  if (S.overlay===2){
    svg += `<image href="/api/gif/raw?name=${encodeURIComponent(S.gif)}&builtin=${S.gifBuiltin?1:0}" x="0" y="0" width="240" height="240" preserveAspectRatio="xMidYMid slice"/>`;
    cap = S.gif.replace('.gif','').replace(/_/g,' '); sub = 'Playing a GIF'; btn = 'Stop GIF';
  } else if (S.overlay===1 || S.overlay===3){
    svg += `<g class="blink">${eye(74,.58,{y:70})}${eye(166,.58,{y:70})}</g>`;
    const lines = wrapWords(S.overlay===1 ? S.text : S.rem, 15);
    const y0 = 150 - (lines.length-1)*12;
    svg += lines.map((l,i)=>`<text x="120" y="${y0+i*24}" text-anchor="middle" font-family="ui-rounded,system-ui" font-size="20" font-weight="700" fill="${S.overlay===1?CY:'#fff'}">${esc(l)}</text>`).join('');
    if (S.overlay===3){ svg += `<circle cx="120" cy="120" r="116" fill="none" stroke="#FF7AB6" stroke-width="5"/>`; cap='Reminder'; sub=S.rem; btn='Dismiss'; }
    else { cap='Message'; sub='"'+S.text+'"'; btn='Clear message'; }
  } else {
    const p = S.phase;
    if (p===0){ svg += `<g class="bob">${eye(74,.55,{col:'#FFA08C'})}${eye(166,.55,{col:'#FFA08C'})}${mouth('frown')}</g>`; sub='Angry. Give it a moment'; }
    else if (p===1){ svg += eye(74,.65,{dizzy:1,col:'#C8FFDC'}) + eye(166,.65,{dizzy:1,col:'#C8FFDC'}) + mouth('o'); sub='Dizzy from all that spinning'; }
    else if (p===5 || p===6){ svg += closedEyes() + mouth('o'); if (p===6) svg += `<text x="172" y="78" font-family="ui-rounded,system-ui" font-size="22" font-weight="700" fill="#82FFFF">z</text><text x="188" y="58" font-family="ui-rounded,system-ui" font-size="16" font-weight="700" fill="#82FFFF" opacity=".7">z</text>`; sub = p===6 ? 'Asleep. Tap its button to wake it' : 'Getting sleepy'; }
    else if (p===7){ svg += `<g class="drift">${eye(74,1.1)}${eye(166,1.1)}</g>${mouth('o')}`; sub='Just woke up'; }
    else if (p===8){ svg += happyEye(74)+happyEye(166)+mouth('love'); sub='Happy'; }
    else if (S.mode===2){ svg += `<g class="blink">${eye(74,1,{heart:1})}${eye(166,1,{heart:1})}</g>${mouth('love')}`; sub='Heart eyes, a little shy'; }
    else if (S.mode===1){
      // equaliser around the rim + notes floating up
      const lens=[6,11,4,14,8,12,5,10,13,6,9,15,7,11,4,12,9,14,6,10,8,13,5,11];
      svg += '<g class="eq">' + lens.map((l,i)=>{ const a=-Math.PI/2+i*Math.PI/12, r0=102, c=['#8CFFFF','#B48CFF','#FF8CC8'][i%3];
        return `<line x1="${120+Math.cos(a)*r0}" y1="${120+Math.sin(a)*r0}" x2="${120+Math.cos(a)*(r0+l)}" y2="${120+Math.sin(a)*(r0+l)}" stroke="${c}" stroke-width="4" stroke-linecap="round"/>`; }).join('') + '</g>';
      const note=(x,y,c,d,s=1)=>`<g class="note" style="animation-delay:${d}s"><g transform="translate(${x} ${y}) scale(${s})"><ellipse cx="0" cy="0" rx="6.5" ry="5" transform="rotate(-20)" fill="${c}"/><rect x="5" y="-22" width="2.6" height="22" rx="1.2" fill="${c}"/><path d="M7.6-22c6 2 9 6 7 12-1-4-4-6-7-6z" fill="${c}"/></g></g>`;
      const pair=(x,y,c,d)=>`<g class="note" style="animation-delay:${d}s"><g transform="translate(${x} ${y})" fill="${c}"><ellipse cx="0" cy="0" rx="6" ry="4.6" transform="rotate(-20)"/><ellipse cx="18" cy="-4" rx="6" ry="4.6" transform="rotate(-20 18 -4)"/><rect x="4.6" y="-22" width="2.4" height="22"/><rect x="22.6" y="-26" width="2.4" height="22"/><path d="M4.6-22l20.4-4v5l-20.4 4z"/></g></g>`;
      svg += note(38,152,'#8CFFFF',0) + pair(160,176,'#FF8CC8',1.2) + note(200,146,'#B48CFF',2.3,.8) + note(86,204,'#FFD27A',1.8,.8);
      svg += `<g class="bob">${eye(74,.78)}${eye(166,.78)}</g><circle cx="120" cy="166" r="7" fill="none" stroke="#8CFFFF" stroke-width="3.5"/>`;
      sub='Bouncing to the beat'; }
    else if (S.mode===4){
      const d = new Date(), sec = d.getSeconds();
      svg += `<g class="blink">${eye(74,.4,{y:80})}${eye(166,.4,{y:80})}</g>`;
      for (let i=0;i<60;i++){ const a=-Math.PI/2+i*Math.PI/30, r0 = i%5===0?105:108;
        svg += `<line x1="${120+Math.cos(a)*r0}" y1="${120+Math.sin(a)*r0}" x2="${120+Math.cos(a)*115}" y2="${120+Math.sin(a)*115}" stroke="${i<sec?'#288CAA':'#1A232D'}" stroke-width="3" stroke-linecap="round"/>`; }
      const t = d.toLocaleTimeString([], {hour:'numeric', minute:'2-digit', hour12: !(CFG && CFG.clock24)}).replace(/\s?[AP]M$/i,'');
      svg += `<text x="120" y="164" text-anchor="middle" font-family="ui-rounded,system-ui" font-size="48" font-weight="700" fill="${CY}">${esc(t)}</text>`;
      svg += `<text x="120" y="194" text-anchor="middle" font-family="ui-rounded,system-ui" font-size="15" fill="#78909A">${esc(d.toLocaleDateString([], {weekday:'short', day:'numeric', month:'short'}))}</text>`;
      sub = 'Showing the time'; }
    else if (S.mode===3){ svg += `<g class="blink">${eye(74,.72)}${eye(166,.72)}</g>${mouth('flat')}`;
      for (let i=0;i<60;i++){ const a=-Math.PI/2+i*Math.PI/30; svg += `<line x1="${120+Math.cos(a)*108}" y1="${120+Math.sin(a)*108}" x2="${120+Math.cos(a)*115}" y2="${120+Math.sin(a)*115}" stroke="${i<22?'#46D2FF':'#1A232D'}" stroke-width="3" stroke-linecap="round"/>`; }
      sub='Focus timer running'; }
    else { svg += `<g class="blink"><g class="drift">${eye(74,1)}${eye(166,1)}</g></g>${mouth()}`; }
    if (p===0||p===1||p===5||p===6||p===7||p===8) cap = 'Dokira';
  }
  svg += '</g>';
  $('mirror').innerHTML = svg;
  $('caption').innerHTML = esc(cap) + `<small>${esc(sub)}</small>`;
  $('capBtn').style.display = btn ? '' : 'none'; $('capBtn').textContent = btn;
}

// ================= status =================
async function refresh(){
  try{ S = await api('/api/status'); $('offline').classList.remove('show'); }
  catch(e){ $('offline').classList.add('show'); $('conn').className='conn'; $('conn').lastChild.textContent='Offline'; return; }
  $('conn').className = 'conn on'; $('conn').lastChild.textContent = S.ap ? 'Setup mode' : 'Connected';
  if (S.direct) $('directInfo').textContent = `${S.direct}, password ${S.directPass}`;
  $('setupCard').style.display = S.ap ? '' : 'none';
  document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on', +b.dataset.m===S.mode));
  drawMirror();
  $('tilt').checked = !!S.tilt;
  $('wifiNow').textContent = S.online ? S.ssid : 'Not connected';
  $('syncLine').textContent = !S.online ? 'Calendars sync when Dokira is on Wi-Fi with internet. Your own reminders work anywhere.' : S.sync + (S.lastSync ? '. Last checked ' + new Date(S.lastSync*1000).toLocaleTimeString([], {hour:'numeric',minute:'2-digit'}) + '.' : '');
  const used=S.fsUsed||0, tot=S.fsTotal||1;
  $('storage').textContent = `${(used/1048576).toFixed(1)} MB of ${(tot/1048576).toFixed(1)} MB used`;
  $('storeBar').style.width = Math.min(100, used/tot*100) + '%';
  $('device').innerHTML = [
    ['Address', S.online ? `${esc(S.ip)}<div class="s" style="text-align:right">or 192.168.4.1 on Dokira's Wi-Fi</div>` : '192.168.4.1'],
    ['Time', S.timeOk ? new Date(S.time*1000).toLocaleTimeString([], {hour:'numeric',minute:'2-digit'}) : 'Not set yet'],
    ['Motion sensor', S.mpu ? 'Working' : 'Not found'],
    ['Free memory', Math.round(S.heap/1024) + ' KB'],
  ].map(([k,v])=>`<div class="row"><div class="grow">${k}</div><span class="val">${v}</span></div>`).join('');
  document.querySelectorAll('.tile').forEach(t=>t.classList.toggle('playing', S.overlay===2 && t.dataset.n===S.gif));
}

async function stopNow(){
  try{
    if (S.overlay===3) await api('/api/remind/dismiss','POST');
    else if (S.overlay===2) await api('/api/gif/stop','POST');
    else await api('/api/text','POST',{text:''});
  }catch(e){ toast(e.message); }
  refresh();
}

// ================= home =================
document.querySelectorAll('#modes button').forEach(b=>b.onclick=async()=>{
  document.querySelectorAll('#modes button').forEach(x=>x.classList.toggle('on', x===b));
  try{ await api('/api/mode','POST',null,{m:b.dataset.m}); refresh(); }catch(e){ toast(e.message); }
});
async function act(a){ try{ await api('/api/action','POST',null,{a}); setTimeout(refresh,250); }catch(e){ toast(e.message); } }

const PRESETS = ['studying mode','leave me alone','good vibes only','brb','do not disturb','in a meeting'];
$('presets').innerHTML = PRESETS.map(p=>`<button type="button">${p}</button>`).join('');
$('presets').querySelectorAll('button').forEach(c=>c.onclick=()=>{ $('msg').value=c.textContent; });
async function sendMsg(){
  const t = ascii($('msg').value);
  if (!t){ toast('Write a message first'); return; }
  try{ await api('/api/text','POST',{text:t, secs:+$('msgSecs').value}); toast(t !== $('msg').value.trim() ? 'Shown without emoji' : 'Shown on Dokira'); refresh(); }
  catch(e){ toast(e.message); }
}

// ================= gifs =================
async function loadGifs(){
  let list; try{ list = await api('/api/gifs'); }catch(e){ return; }
  const lib = $('lib');
  lib.innerHTML = list.map(g=>{
    const src = `/api/gif/raw?name=${encodeURIComponent(g.name)}&builtin=${g.builtin?1:0}`;
    return `<div class="tile" data-n="${esc(g.name)}" data-b="${g.builtin?1:0}">
      <button class="disc" aria-label="Play ${esc(g.name)}"><img loading="lazy" src="${src}" alt=""></button>
      <span class="nm">${esc(g.name.replace('.gif','').replace(/_/g,' '))}</span>
      ${g.builtin?'':'<button class="del" aria-label="Delete">−</button>'}</div>`;
  }).join('') || '<div class="empty">No GIFs yet</div>';
  lib.querySelectorAll('.tile').forEach(t=>{
    t.querySelector('.disc').onclick = async()=>{
      if (editing) return;
      try{ await api('/api/gif/play','POST',null,{name:t.dataset.n, builtin:t.dataset.b}); refresh(); }catch(e){ toast(e.message); }
    };
    const d = t.querySelector('.del');
    if (d) d.onclick = async()=>{
      if (!confirm('Delete "' + t.dataset.n.replace('.gif','') + '" from Dokira?')) return;
      try{ await api('/api/gif/delete','POST',null,{name:t.dataset.n}); toast('Deleted'); loadGifs(); refresh(); }catch(e){ toast(e.message); }
    };
  });
  refresh();
}
function toggleEdit(){ editing=!editing; $('lib').classList.toggle('editing',editing); $('editBtn').textContent = editing?'Done':'Edit'; }

$('file').onchange = async e => {
  upFile = e.target.files[0]; $('gifWarn').textContent=''; if (!upFile) return;
  const head = new Uint8Array(await upFile.slice(0,10).arrayBuffer());
  if (String.fromCharCode(...head.slice(0,4)) !== 'GIF8'){ toast('That file isn\'t a GIF'); upFile=null; return; }
  const w = head[6] | head[7]<<8, h = head[8] | head[9]<<8, free = (S.fsTotal||0)-(S.fsUsed||0);
  $('pick').style.display='flex'; $('preview').src = URL.createObjectURL(upFile);
  $('pickInfo').textContent = `${w} × ${h}, ${(upFile.size/1024).toFixed(0)} KB`;
  $('gifName').value = upFile.name.replace(/\.gif$/i,'').toLowerCase().replace(/[^a-z0-9_-]+/g,'_').slice(0,24);
  const warns=[];
  if (w>240 || h>240) warns.push(`This GIF is ${w} × ${h}, so Dokira will show only the middle. Resizing it to 240 × 240 first (ezgif.com/resize) shows all of it.`);
  if (upFile.size > free - 8192) warns.push('Dokira is out of space. Delete a GIF first.');
  $('gifWarn').textContent = warns.join(' ');
  $('upBtn').disabled = upFile.size > free - 8192;
};
function resetPick(){ upFile=null; $('file').value=''; $('pick').style.display='none'; $('gifWarn').textContent=''; $('upBar').style.display='none'; }
function upload(){
  if (!upFile) return;
  const name = ($('gifName').value || 'my_gif').replace(/[^a-zA-Z0-9_-]+/g,'_').slice(0,24) + '.gif';
  const fd = new FormData(); fd.append('file', upFile, name);
  const x = new XMLHttpRequest();
  $('upBar').style.display='block'; $('upBtn').disabled=true; $('upBtn').textContent='Uploading';
  x.upload.onprogress = e => { if (e.lengthComputable) $('upProg').style.width = (e.loaded/e.total*100)+'%'; };
  x.onload = async () => {
    let j={}; try{ j=JSON.parse(x.responseText); }catch(e){}
    $('upBtn').textContent='Upload to Dokira'; $('upBtn').disabled=false; $('upProg').style.width='0';
    if (x.status===200 && j.ok){
      resetPick(); toast('Uploaded and playing'); await loadGifs();
      api('/api/gif/play','POST',null,{name:j.name, builtin:0}).then(refresh).catch(()=>{});
    } else { $('upBar').style.display='none'; toast('Upload failed: ' + (j.err || 'Dokira didn\'t answer')); }
  };
  x.onerror = () => { $('upBar').style.display='none'; $('upBtn').disabled=false; $('upBtn').textContent='Upload to Dokira'; toast('Upload failed. Check the Wi-Fi connection.'); };
  x.open('POST','/upload'); x.send(fd);
}

// ================= reminders =================
const fmtTime = d => d.toLocaleTimeString([], {hour:'numeric', minute:'2-digit'});
function dayLabel(d){
  const t=new Date(); t.setHours(0,0,0,0); const x=new Date(d); x.setHours(0,0,0,0);
  const n=Math.round((x-t)/86400000);
  return n===0?'Today':n===1?'Tomorrow':x.toLocaleDateString([], {weekday:'long', day:'numeric', month:'short'});
}
function relTime(sec){
  const m = Math.round(sec/60);
  if (m<1) return 'Starting now'; if (m<60) return `In ${m} minute${m===1?'':'s'}`;
  const h = Math.floor(m/60), r = m%60; return `In ${h} hour${h===1?'':'s'}${r?` ${r} min`:''}`;
}
async function loadUpcoming(){
  let list; try{ list = await api('/api/upcoming'); }catch(e){ return; }
  const now = Date.now()/1000, nxt = list.find(e=>!e.allDay && e.t > now - 300);
  if (nxt){
    $('next').style.display='flex';
    $('next').innerHTML = `<div class="stripe" style="background:${esc(nxt.color)}"></div>
      <div class="when">${fmtTime(new Date(nxt.t*1000))}</div>
      <div style="min-width:0"><div class="what">${esc(nxt.title)}</div><div class="rel">${relTime(nxt.t-now)}</div></div>`;
  } else $('next').style.display='none';
  if (!list.length){ $('upcoming').innerHTML = '<div class="empty">Nothing coming up. Add a calendar or a reminder below.</div>'; return; }
  let html='', last='';
  for (const e of list){
    const d=new Date(e.t*1000), lab=dayLabel(d);
    if (lab!==last){ html += `<div class="dayname">${lab}</div>`; last=lab; }
    html += `<div class="row ev"><span class="tm">${e.allDay?'All day':fmtTime(d)}</span>
      <div class="grow"><div>${esc(e.title)}</div><div class="s">${esc(e.cal)}</div></div><span class="dotc" style="background:${esc(e.color)}"></span></div>`;
  }
  $('upcoming').innerHTML = html;
}
async function syncNow(){ await api('/api/sync','POST').catch(()=>{}); toast('Checking calendars'); setTimeout(()=>{refresh();loadUpcoming();},6000); }
async function testRem(){ try{ await api('/api/remind/test','POST'); toast('Check Dokira'); setTimeout(refresh,600); }catch(e){ toast(e.message); } }

async function loadConfig(){
  try{ CFG = await api('/api/config'); }catch(e){ return; }
  $('lead').value = CFG.lead; $('remSecs').value = CFG.remindSecs; $('clock24').checked = !!CFG.clock24;
  renderCals(); renderMans();
}
async function saveConfig(msg){
  try{ await api('/api/config','POST',CFG); if (msg) toast(msg); setTimeout(loadUpcoming,1500); setTimeout(()=>{refresh();loadUpcoming();},7000); }
  catch(e){ toast('Couldn\'t save: '+e.message); }
}
$('lead').onchange = ()=>{ CFG.lead=+$('lead').value; saveConfig('Saved'); };
$('remSecs').onchange = ()=>{ CFG.remindSecs=+$('remSecs').value; saveConfig('Saved'); };
$('clock24').onchange = ()=>{ if (!CFG) return; CFG.clock24=$('clock24').checked; mirrorKey=''; saveConfig('Saved'); refresh(); };

function toggleListEdit(k){
  const box = $(k+'List'), on = !box.classList.contains('editing');
  box.classList.toggle('editing', on); $(k+'Edit').textContent = on ? 'Done' : 'Edit';
}
function openForm(k){ $(k+'Form').style.display='block'; $(k+'AddRow').style.display='none'; }
function closeForm(k){ $(k+'Form').style.display='none'; $(k+'AddRow').style.display=''; }

function renderCals(){
  $('calList').innerHTML = CFG.calendars.map((c,i)=>`<div class="row cal">
    <button class="minus" data-cd="${i}" aria-label="Remove ${esc(c.name)}">−</button>
    <span class="dotc" style="background:${esc(c.color)}"></span>
    <div class="grow"><div>${esc(c.name)}</div><div class="s">${esc(c.url.replace(/^(https?|webcal):\/\//,''))}</div></div>
    <label class="tg"><input type="checkbox" data-ct="${i}" ${c.on?'checked':''}><span></span></label></div>`).join('');
  $('calList').querySelectorAll('[data-ct]').forEach(x=>x.onchange=()=>{ CFG.calendars[x.dataset.ct].on=x.checked; saveConfig(x.checked?'Calendar on':'Calendar off'); });
  $('calList').querySelectorAll('[data-cd]').forEach(x=>x.onclick=()=>{ if(!confirm('Remove this calendar from Dokira?'))return; CFG.calendars.splice(x.dataset.cd,1); renderCals(); saveConfig('Calendar removed'); });
}
$('calColors').innerHTML = COLORS.map((c,i)=>`<button type="button" class="${i?'':'on'}" style="background:${c}" data-c="${c}" aria-label="Colour ${i+1}"></button>`).join('');
$('calColors').querySelectorAll('button').forEach(s=>s.onclick=()=>{ calColor=s.dataset.c; $('calColors').querySelectorAll('button').forEach(x=>x.classList.toggle('on',x===s)); });
function addCal(){
  const name = ascii($('calName').value) || 'Calendar', url = $('calUrl').value.trim();
  if (!/^(https?|webcal):\/\//i.test(url)){ toast('Paste the full link, starting with https:// or webcal://'); return; }
  if (CFG.calendars.length >= 5){ toast('Dokira can follow up to 5 calendars'); return; }
  CFG.calendars.push({name, url, color:calColor, on:true});
  $('calName').value=''; $('calUrl').value=''; closeForm('cal');
  renderCals(); saveConfig('Calendar added. Syncing now.');
}

function describeDays(r){
  if (!r.days || !r.days.length) return new Date(r.date+'T00:00').toLocaleDateString([], {weekday:'short', day:'numeric', month:'short'});
  if (r.days.length===7) return 'Every day';
  if (r.days.length===5 && !r.days.includes(0) && !r.days.includes(6)) return 'Weekdays';
  if (r.days.length===2 && r.days.includes(0) && r.days.includes(6)) return 'Weekends';
  return r.days.map(d=>DAY_NAMES[d]).join(', ');
}
function renderMans(){
  $('manList').innerHTML = CFG.reminders.map((r,i)=>`<div class="row">
    <button class="minus" data-md="${i}" aria-label="Remove ${esc(r.title)}">−</button>
    <span class="tm" style="width:64px;font-variant-numeric:tabular-nums;color:var(--ink2);font-size:15px">${esc(r.time)}</span>
    <div class="grow"><div>${esc(r.title)}</div><div class="s">${esc(describeDays(r))}</div></div>
    <label class="tg"><input type="checkbox" data-mt="${i}" ${r.on?'checked':''}><span></span></label></div>`).join('');
  $('manList').querySelectorAll('[data-mt]').forEach(x=>x.onchange=()=>{ CFG.reminders[x.dataset.mt].on=x.checked; saveConfig('Saved'); });
  $('manList').querySelectorAll('[data-md]').forEach(x=>x.onclick=()=>{ CFG.reminders.splice(x.dataset.md,1); renderMans(); saveConfig('Reminder removed'); });
}
function renderDays(){
  $('manDays').innerHTML = DAY_LETTERS.map((d,i)=>`<button type="button" class="${manDays.includes(i)?'on':''}" data-d="${i}" aria-label="${DAY_NAMES[i]}">${d}</button>`).join('');
  $('manDays').querySelectorAll('button').forEach(c=>c.onclick=()=>{ const d=+c.dataset.d; manDays = manDays.includes(d)?manDays.filter(x=>x!==d):[...manDays,d].sort(); renderDays(); });
}
renderDays();
$('manRep').onchange = ()=>{ const w=$('manRep').value==='w'; $('manDaysWrap').style.display=w?'':'none'; $('manDateWrap').style.display=w?'none':''; };
$('manDate').valueAsDate = new Date();
function addMan(){
  const title = ascii($('manTitle').value), weekly = $('manRep').value==='w';
  if (!title){ toast('Name the reminder first'); return; }
  if (weekly && !manDays.length){ toast('Pick at least one day'); return; }
  if (CFG.reminders.length >= 24){ toast('Dokira can hold up to 24 reminders'); return; }
  CFG.reminders.push({title, time:$('manTime').value||'09:00', days: weekly?manDays.slice():[], date: weekly?'':$('manDate').value, on:true});
  $('manTitle').value=''; closeForm('man'); renderMans(); saveConfig('Reminder added');
}

// ================= wi-fi =================
const bars = r => r>-60 ? 'Strong' : r>-72 ? 'Good' : 'Weak';
async function scan(){
  $('scanLbl').textContent='Searching';
  try{
    const n = await api('/api/wifi/scan'), seen = new Set();
    $('nets').innerHTML = n.filter(x=>x.ssid && !seen.has(x.ssid) && seen.add(x.ssid)).sort((a,b)=>b.rssi-a.rssi)
      .map(x=>`<div class="row link" data-s="${esc(x.ssid)}" style="color:var(--ink)"><div class="grow">${esc(x.ssid)}</div><span class="val">${bars(x.rssi)}</span></div>`).join('')
      || '<div class="empty">No networks found</div>';
    $('nets').querySelectorAll('[data-s]').forEach(i=>i.onclick=()=>{ $('ssid').value=i.dataset.s; $('pass').focus(); });
  }catch(e){ toast('Couldn\'t search for networks'); }
  $('scanLbl').textContent='Find networks';
}
async function saveWifi(){
  const ssid=$('ssid').value.trim(); if(!ssid){ toast('Enter the network name'); return; }
  try{ await api('/api/wifi','POST',null,{ssid, pass:$('pass').value}); }catch(e){}
  toast('Dokira is restarting');
  setTimeout(()=>alert('Dokira is joining "' + ssid + '".\n\nConnect your phone to the same network, then open dokira.local (or the address on Dokira\'s screen).'), 900);
}

// ================= start =================
(async ()=>{
  api('/api/time','POST',null,{epoch:Math.floor(Date.now()/1000), tz:-new Date().getTimezoneOffset()}).catch(()=>{});
  await refresh();
  loadConfig();
  setInterval(()=>{ if (!document.hidden) refresh(); }, 3000);
  setInterval(()=>{ if (!document.hidden && $('p-rem').classList.contains('on')) loadUpcoming(); }, 60000);
  if (S.ap) tab('set');
})();
</script>
</body>
</html>
)rawliteral";
