import { CONFIG, loadAll } from './data.js';
import { T } from './i18n.js';
import { xonalarHolati } from './xonalar.js';

const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const TABS = ['umumiy', 'talim', 'ilmiy', 'hamkorlik', 'bino3d'];
const S = { lang: 'uz', tab: 'umumiy', auto: false, sel: null, xona: null, ly: { kam: true, ariza: true, band: false } };
let D = {};
try { const l = localStorage.getItem('cb-lang'); if (T[l]) S.lang = l; } catch (e) { }

const t = k => T[S.lang][k] ?? T.uz[k] ?? k;
const fmt = n => Number(n).toLocaleString(S.lang === 'en' ? 'en-US' : 'ru-RU').replace(/\u00a0/g, '\u2009');
const pct = (a, b) => Math.round(a / b * 100);
const bName = (b, short) => (short ? b.qisqa : b.nomi)[S.lang] || (short ? b.qisqa : b.nomi).uz;
const byId = id => D.binolar.binolar.find(b => b.id === id);

// ---------- Kartochka qobig'i ----------
// Kartochka sarlavhasidagi belgilar (chiziqli SVG, 24x24)
const IC = {
  kampus: 'M3 21h18M5 21V8l7-4 7 4v13M9 21v-5h6v5M9 11h.01M15 11h.01',
  fakultetlar: 'M4 19V9l8-5 8 5v10M4 19h16M8 19v-6M12 19v-6M16 19v-6',
  xodimlar: 'M16 20v-1a4 4 0 0 0-4-4H7a4 4 0 0 0-4 4v1M9.5 11a3.5 3.5 0 1 0 0-7 3.5 3.5 0 0 0 0 7M21 20v-1a4 4 0 0 0-3-3.9M16 4.1a3.5 3.5 0 0 1 0 6.8',
  talabalar: 'M2 9l10-5 10 5-10 5zM6 11v5c3 2.5 9 2.5 12 0v-5M22 9v6',
  hududlar: 'M12 21s-7-6.2-7-11.5A7 7 0 0 1 19 9.5C19 14.8 12 21 12 21zM12 12a2.5 2.5 0 1 0 0-5 2.5 2.5 0 0 0 0 5',
  arizalar: 'M14.7 6.3a4 4 0 0 0-5.4 5.4L3 18l3 3 6.3-6.3a4 4 0 0 0 5.4-5.4l-2.6 2.6-2.4-.6-.6-2.4z',
  davomat: 'M9 11l3 3 8-8M20 12v7a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h9',
  past: 'M3 17l6-6 4 4 8-8M14 7h7v7',
  ozl: 'M4 20V10M10 20V4M16 20v-7M22 20H2',
  qabul: 'M12 3l2.6 5.3 5.9.9-4.3 4.1 1 5.8L12 16.4 6.8 19.1l1-5.8L3.5 9.2l5.9-.9z',
  nashr: 'M4 19.5A2.5 2.5 0 0 1 6.5 17H20V3H6.5A2.5 2.5 0 0 0 4 5.5zM4 19.5A2.5 2.5 0 0 0 6.5 22H20v-5',
  loyiha: 'M3 7h18v13H3zM8 7V4h8v3M3 12h18',
  kadr: 'M12 15a6 6 0 1 0 0-12 6 6 0 0 0 0 12M8.2 13.9L7 22l5-3 5 3-1.2-8.1',
  hamkor: 'M8 12l2 2 4-4M3 12a9 9 0 1 0 18 0 9 9 0 0 0-18 0',
  dkesim: 'M3 12h18M12 3c2.5 2.7 2.5 15.3 0 18M12 3c-2.5 2.7-2.5 15.3 0 18M3 12a9 9 0 1 0 18 0 9 9 0 0 0-18 0',
  almash: 'M7 7h13l-4-4M17 17H4l4 4',
  qoshma: 'M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01',
  xroy: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
  xhoz: 'M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18M12 7v5l3 2',
  xtan: 'M12 2l9 5v10l-9 5-9-5V7zM12 12l9-5M12 12v10M12 12L3 7'
};
const icon = k => `<span class="ic" aria-hidden="true"><svg class="i" viewBox="0 0 24 24"><path d="${IC[k] || IC.xroy}"/></svg></span>`;
function card(key, title, body, meta, detail) {
  const when = meta?.yangilangan ? meta.yangilangan.slice(11, 16) : '';
  const old = meta?._eski;
  return `<article class="card" data-k="${key}">
    <header>${icon(key)}<h2>${esc(title)}</h2>${detail ? `<button class="more" data-d="${key}">${t('batafsil')} <svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="M9 6l6 6-6 6"/></svg></button>` : ''}</header>
    <div class="body">${body}</div>
    <footer class="${old ? 'old' : ''}">${t('manba')}: ${esc(meta?.manba ?? '')} · ${old ? t('eski') : t('yangilangan') + ' ' + esc(when)}</footer>
  </article>`;
}
const stat = (v, label, unit = '', cls = '') => `<div class="stat"><span class="num ${cls}">${v}${unit ? `<small>${unit}</small>` : ''}</span><span>${esc(label)}</span></div>`;
function seg(parts) { // parts: [[label, value], ...]
  const tot = parts.reduce((s, p) => s + p[1], 0);
  return `<div class="seg"><div class="bar">${parts.map((p, i) => `<i class="c${i}" style="width:${p[1] / tot * 100}%"></i>`).join('')}</div>
    <div class="leg">${parts.map((p, i) => `<span><i class="c${i}" style="display:inline-block;width:.55rem;height:.55rem;border-radius:2px;margin-right:.3rem"></i>${esc(p[0])} <b>${fmt(p[1])}</b></span>`).join('')}</div></div>`;
}
function donut(parts, center) {
  const tot = parts.reduce((s, p) => s + p[1], 0), r = 40, C = 2 * Math.PI * r, cols = ['var(--cyan)', 'var(--blue)', 'var(--yellow)', '#7b88b8'];
  let off = 0;
  const arcs = parts.map((p, i) => { const len = p[1] / tot * C; const a = `<circle cx="50" cy="50" r="${r}" fill="none" stroke="${cols[i]}" stroke-width="11" stroke-linecap="round" stroke-dasharray="${Math.max(len - 4, .5)} ${C - Math.max(len - 4, .5)}" stroke-dashoffset="${-off}" transform="rotate(-90 50 50)"/>`; off += len; return a; }).join('');
  return `<div class="donut"><svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="40" fill="none" stroke="rgba(255,255,255,.05)" stroke-width="11"/>${arcs}<text x="50" y="49" text-anchor="middle" fill="var(--ink)" font-family="Red Hat Display" font-weight="800" font-size="17">${center}</text><text x="50" y="64" text-anchor="middle" fill="var(--mute)" font-size="10">${esc(t('jami'))}</text></svg>
    <div class="rows">${parts.map((p, i) => `<div><span><i style="background:${cols[i]}"></i>${esc(t(p[0]))}</span><b>${fmt(p[1])} · ${pct(p[1], tot)}%</b></div>`).join('')}</div></div>`;
}
const hbars = (rows, max, fmtv = fmt, colorFn) => `<div class="hbars">${rows.map(r => `<div><em style="font-style:normal">${esc(r[0])}</em><span style="width:${r[1] / max * 100}%;${colorFn ? 'background:' + colorFn(r[1]) : ''}"></span><b>${fmtv(r[1])}</b></div>`).join('')}</div>`;
const later = () => `<p class="light">${t('keyin')}</p>`;
const davColor = v => v < CONFIG.chegaralar.davomat_qizil ? 'var(--red)' : v < CONFIG.chegaralar.davomat_sariq ? 'var(--orange)' : 'linear-gradient(90deg,var(--blue),var(--cyan))';

// ---------- Umumiy yorlig'i: 8 modul ----------
function camTotals() { const b = D.binolar.binolar; return { tot: b.reduce((s, x) => s + x.kam, 0), on: b.reduce((s, x) => s + x.kam_on, 0) }; }
const overdueBlds = () => new Set(D.arizalar.royxat.filter(a => a.kun > CONFIG.chegaralar.ariza_kun).map(a => a.bino));

function umumiy() {
  const k = D.kampus, b = D.binolar.binolar, tl = D.talabalar, x = D.xodimlar, f = D.fakultetlar, a = D.arizalar, h = D.hududlar;
  const aud = b.reduce((s, y) => s + y.aud, 0), lab = b.reduce((s, y) => s + y.lab, 0);
  const left = [
    card('kampus', t('kampus'), `<div class="grid3">${stat(fmt(k.yer_maydoni_ga), t('yer'), t('ga'))}${stat(b.length, t('binolar'))}${stat(fmt(k.umumiy_maydon_m2), t('maydon'), t('m2'))}${stat(aud, t('aud'))}${stat(lab, t('lab'))}${stat(fmt(k.yotoqxona_orinlari), t('yotoq'))}</div>`, k.meta, true),
    card('fakultetlar', t('fakultetlar'), `<div class="grid2">${stat(f.fakultetlar, t('fak'))}${stat(f.kafedralar, t('kaf'))}${stat(f.bakalavr_yonalishlari, t('bak_yon'))}${stat(f.magistratura_mutaxassisliklari, t('mag_mut'))}</div>`, f.meta, true),
    card('xodimlar', t('xodimlar'), donut(x.ilmiy_daraja, fmt(x.jami)) + seg(x.lavozim.map(p => [t(p[0]), p[1]])), x.meta, true)
  ];
  // MVP: hududlar reyting ro'yxati. 2-bosqichda viloyatlar GeoJSON xaritasi (choropleth) bilan almashtiriladi.
  const mx = Math.max(...h.hududlar.map(r => r.soni));
  const regRows = [...h.hududlar].sort((p, q) => q.soni - p.soni).map(r => [r.nomi, r.soni, r.soni / mx])
    .concat([[t('xorijiy'), h.xorijiy, h.xorijiy / mx]]);
  const tiles = `<div class="reg">${regRows.map(r => `<div><span>${esc(r[0])}</span><b>${fmt(r[1])}</b><i style="width:${Math.max(r[2] * 100, 2)}%;opacity:${.45 + r[2] * .55}"></i></div>`).join('')}</div>`;
  const od = a.royxat.filter(r => r.kun > CONFIG.chegaralar.ariza_kun);
  const list = [...a.royxat].sort((p, q) => q.kun - p.kun).slice(0, 4);
  const right = [
    card('talabalar', t('talabalar'), `<div class="num big">${fmt(tl.jami)}</div>
      ${seg([[t('bakalavr'), tl.daraja.bakalavr], [t('magistr'), tl.daraja.magistr], [t('doktorantura'), tl.daraja.doktorantura]])}
      ${seg([[t('kunduzgi'), tl.talim_shakli.kunduzgi], [t('sirtqi'), tl.talim_shakli.sirtqi], [t('kechki'), tl.talim_shakli.kechki]])}
      ${seg([[t('grant'), tl.tolov.grant], [t('kontrakt'), tl.tolov.kontrakt]])}`, tl.meta, true),
    card('hududlar', t('kelib'), tiles, h.meta, true),
    card('arizalar', t('xojalik'), `<div class="grid3" style="grid-template-columns:repeat(4,minmax(0,1fr))">${stat(a.bugun_yangi, t('yangi'))}${stat(a.jarayonda, t('jarayonda'))}${stat(a.bugun_bajarildi, t('bajarildi'), '', 'ok')}${stat(od.length, t('otgan'), '', od.length ? 'hot' : '')}</div>
      <p class="light">${t('ortacha')}: <b style="color:var(--ink)">${fmt(a.ortacha_kun)} ${t('kun')}</b></p>
      <div class="list">${list.map(r => `<div><b>${esc(r.raqam)}</b><span>${esc(bName(byId(r.bino), true))} · <em>${esc(t(r.turi))}</em></span><span class="${r.kun > CONFIG.chegaralar.ariza_kun ? 'hot' : ''}">${r.kun} ${t('kun_oldin')}</span></div>`).join('')}</div>`, a.meta, true)
  ];
  return [left, right];
}

// ---------- Boshqa yorliqlar: yengil versiya ----------
function talim() {
  const e = D.talim, m = e.meta;
  return [[
    card('davomat', t('davomat'), `<div class="num big">${fmt(e.davomat_foiz)}%</div><p class="light">${t('fak_davomat')}</p>${hbars(e.fakultet_davomati, 100, v => v + '%', davColor)}${later()}`, m),
    card('past', t('past5'), hbars(e.past_guruhlar, 100, v => v + '%', davColor), m)
  ], [
    card('ozl', t('ozl'), `<div class="grid2">${stat(fmt(e.ortacha_ball), t('ball'))}${stat(fmt(e.qarzdorlar), t('qarzdor'), '', 'warn')}${stat(e.hozirgi_darslar, t('hozir_dars'))}${stat(e.auditoriya_bandligi + '%', t('aud_band'))}</div>`, m),
    card('qabul', t('qabul'), `<div class="num big">${pct(e.qabul.bajarildi, e.qabul.reja)}%</div><div class="prog"><i style="width:${pct(e.qabul.bajarildi, e.qabul.reja)}%"></i></div><div class="grid2">${stat(fmt(e.qabul.reja), t('reja'))}${stat(fmt(e.qabul.bajarildi), t('bajarilgan'))}</div>`, m)
  ]];
}
function ilmiy() {
  const r = D.ilmiy, mx = Math.max(...r.nashrlar.map(n => n[1]));
  return [[
    card('nashr', t('nashr'), `<div class="vbars">${r.nashrlar.map(n => `<div><b>${n[1]}</b><i style="height:${n[1] / mx * 75}%"></i>${n[0]}</div>`).join('')}</div>${later()}`, r.meta)
  ], [
    card('loyiha', t('loyihalar'), `<div class="grid2">${stat(r.grant_loyihalar, t('loyiha'))}${stat(r.xojalik_shartnomalari, t('shartnoma'))}</div>`, r.meta),
    card('kadr', t('kadrlar'), `<div class="grid3">${stat(r.doktorantlar, t('doktorant'))}${stat(r.himoyalar_2026, t('himoya'))}${stat(r.tadbirlar_2026, t('tadbir'))}</div>`, r.meta)
  ]];
}
function hamkorlik() {
  const p = D.hamkorlik, ex = p.almashinuv, mx = Math.max(...p.davlatlar_kesimida.map(d => d[1]));
  return [[
    card('hamkor', t('hamkor'), `<div class="grid3">${stat(p.hamkor_universitetlar, t('hamkor'))}${stat(p.davlatlar, t('davlat'))}${stat(p.memorandumlar, t('memo'))}</div>`, p.meta),
    card('dkesim', t('davlat_kesim'), hbars(p.davlatlar_kesimida, mx) + later(), p.meta)
  ], [
    card('almash', t('almashinuv'), `<div class="grid2">${stat(ex.ketgan_talaba, t('ketgan_t'))}${stat(ex.kelgan_talaba, t('kelgan_t'))}${stat(ex.ketgan_oqituvchi, t('ketgan_o'))}${stat(ex.kelgan_oqituvchi, t('kelgan_o'))}</div>`, p.meta),
    card('qoshma', t('qoshma'), `<div class="grid2">${stat(p.qoshma_dasturlar, t('qoshma'))}${stat(p.xorijiy_oqituvchilar, t('xor_oq'))}</div>`, p.meta)
  ]];
}

// ---------- 3D bino: xonalar holati va Pixel Streaming ----------
const darsM = d => d ? `${d.fan}, ${d.guruh} (${d.boshlanish}–${d.tugash})` : '';
const bandColor = v => v >= 85 ? 'var(--red)' : v >= 70 ? 'var(--orange)' : 'linear-gradient(90deg,var(--blue),var(--cyan))';
function xonalar() { return D.xonalar ? xonalarHolati(D.xonalar) : []; }
function bino3d() {
  const X = xonalar(), m = D.xonalar?.meta && { ...D.xonalar.meta, _eski: D.xonalar._eski };
  const dx = X.filter(x => x.band >= 0), band = dx.filter(x => x.hozir_band);
  const ort = dx.length ? Math.round(dx.reduce((s, x) => s + x.band, 0) / dx.length) : 0;
  const qavatlar = [...new Set(X.map(x => x.qavat))].sort((a, b) => a - b);
  const qator = x => `<button class="xrow${S.xona === x.raqam ? ' sel' : ''}" data-x="${esc(x.raqam)}">
      <b>${esc(x.raqam)}</b><span>${esc(x.nomi)}</span>
      <em class="${x.band < 0 ? 'light' : x.hozir_band ? 'hot' : 'ok'}">${x.band < 0 ? '–' : x.hozir_band ? esc(x.joriy_dars?.fan ?? t('hozir')) : t('bosh')}</em></button>`;
  const royxat = qavatlar.map(q => `<h3 class="xq">${q}${t('qavat_n')}</h3>${X.filter(x => x.qavat === q).map(qator).join('')}`).join('');
  const s = X.find(x => x.raqam === S.xona);
  const tanl = s ? `<div class="grid2">${stat(s.qavat, t('qavat'))}${stat(s.sigim ?? '–', t('sigim'))}${stat(s.band < 0 ? '–' : s.band + '%', t('band'), '', '')}</div>
      <p class="light" style="margin-top:.5rem">${t('hozir')}: <b style="color:${s.hozir_band ? 'var(--pink)' : 'var(--teal)'}">${s.band < 0 ? '–' : s.hozir_band ? esc(darsM(s.joriy_dars)) : t('bosh')}</b></p>
      <p class="light">${t('keyingi')}: ${s.band < 0 ? '–' : s.keyingi_dars ? esc(darsM(s.keyingi_dars)) : t('bugun_yoq')}</p>`
    : `<p class="light">${t('tanlang')}</p>`;
  return [[
    card('xroy', t('x_royxat'), `${CONFIG.manba === 'json' ? `<p class="light">${t('api_izoh')}</p>` : ''}<div class="xlist">${royxat}</div>`, m)
  ], [
    card('xhoz', t('x_hozir'), `<div class="grid2">${stat(dx.length, t('dars_xona'))}${stat(band.length, t('hozir_band'), '', 'hot')}${stat(dx.length - band.length, t('bosh_xona'), '', 'ok')}${stat(ort + '%', t('ort_band'))}</div>${hbars(dx.map(x => [x.raqam, x.band]), 100, v => v + '%', bandColor)}`, m),
    card('xtan', s ? `${t('tanlangan')}: ${s.raqam} ${s.nomi}` : t('tanlangan'), tanl, m)
  ]];
}
// Markazdagi panel: Pixel Streaming oqimi (iframe) yoki u ulanmaguncha sxematik rasm
function draw3d() {
  const el = $('v3d'), on = S.tab === 'bino3d';
  document.querySelectorAll('.mapwrap > .maphead, #map, #info, .mapwrap > .note').forEach(e => e.hidden = on);
  el.hidden = !on;
  if (!on) return;
  const url = CONFIG.pixel_streaming;
  if (url) {
    if (!el.querySelector('iframe')) el.innerHTML = `<iframe src="${esc(url)}" title="${esc(t('t_bino3d'))}" allow="autoplay; fullscreen" allowfullscreen></iframe>`;
    return;
  }
  const X = xonalar(), qn = Math.max(1, ...X.map(x => x.qavat)), sq = S.xona && X.find(x => x.raqam === S.xona);
  // Qavatlar izometrik plitalar bo'lib ustma-ust turadi; tanlangan xonaning qavati sariq yonadi
  const yq = q => 450 - (q - 1) * (300 / Math.max(qn, 2));
  const pol = q => {
    const y = yq(q), on = sq && sq.qavat === q;
    return `<g class="${on ? 'on' : ''}"><path class="fls" d="M190 ${y} L500 ${y + 95} L810 ${y} L810 ${y + 16} L500 ${y + 111} L190 ${y + 16} Z"/>
      <path class="fl" d="M190 ${y} L500 ${y - 95} L810 ${y} L500 ${y + 95} Z"/>
      <path d="M345 ${y - 47} L655 ${y + 47} M345 ${y + 47} L655 ${y - 47}" stroke="rgba(154,227,230,.12)"/>
      <text x="840" y="${y + 7}">${q}${esc(t('qavat_n'))}</text></g>`;
  };
  const pin = sq ? `<g class="pin"><circle class="ring" cx="500" cy="${yq(sq.qavat)}" r="22"/><circle cx="500" cy="${yq(sq.qavat)}" r="22"/>
      <text x="500" y="${yq(sq.qavat) + 9}" text-anchor="middle" class="xl">${esc(sq.raqam)}</text></g>` : '';
  el.innerHTML = `<svg viewBox="0 0 1000 640" role="img" aria-label="${esc(t('ps_yoq'))}"><defs>
      <linearGradient id="flg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="rgba(79,193,198,.28)"/><stop offset="1" stop-color="rgba(59,79,216,.22)"/></linearGradient>
      <linearGradient id="flo" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="rgba(247,228,99,.45)"/><stop offset="1" stop-color="rgba(243,154,61,.25)"/></linearGradient></defs>
    ${Array.from({ length: qn }, (_, i) => pol(i + 1)).join('')}${pin}</svg>
    <div class="psmsg"><svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2l9 5v10l-9 5-9-5V7zM12 12l9-5M12 12v10M12 12L3 7"/></svg><div><b>${esc(t('ps_yoq'))}</b><span>${esc(t('ps_izoh'))}</span></div></div>`;
}
// Keyingi bosqich: tanlangan xonani 3D oqimga yuborish (Pixel Streaming sahifasi shu xabarni Unreal'ga uzatadi)
function xonaYubor(raqam) {
  const f = $('v3d').querySelector('iframe');
  if (f && CONFIG.pixel_streaming) f.contentWindow?.postMessage({ tur: 'xona', raqam }, new URL(CONFIG.pixel_streaming, location.href).origin);
}

const VIEWS = { umumiy, talim, ilmiy, hamkorlik, bino3d };

// ---------- Batafsil oyna (F-6) ----------
function table(head, rows) {
  return `<div class="tscroll"><table><thead><tr>${head.map((h, i) => `<th class="${i ? 'r' : ''}">${esc(h)}</th>`).join('')}</tr></thead><tbody>${rows.map(r => `<tr>${r.map((c, i) => `<td class="${i ? 'r' : ''}">${esc(c)}</td>`).join('')}</tr>`).join('')}</tbody></table></div>`;
}
function detail(key) {
  const b = D.binolar.binolar;
  const m = {
    kampus: () => [t('binolar'), table([t('bino'), t('qavat'), t('aud'), t('lab')], b.map(x => [bName(x), x.qavat, x.aud, x.lab]))],
    fakultetlar: () => [t('talabalar'), table([t('fak'), t('talabalar'), t('ulush')], D.talabalar.fakultetlar_kesimida.map(f => [f[0], fmt(f[1]), pct(f[1], D.talabalar.jami) + '%']))],
    talabalar: () => [t('talabalar'), table([t('fak'), t('talabalar')], D.talabalar.fakultetlar_kesimida.map(f => [f[0], fmt(f[1])]))],
    xodimlar: () => [t('xodimlar'), table([t('lavozim'), t('soni'), t('ulush')], D.xodimlar.lavozim.map(p => [t(p[0]), p[1], pct(p[1], D.xodimlar.jami) + '%']))],
    hududlar: () => [t('kelib'), table(['', t('talabalar'), t('ulush')], [...D.hududlar.hududlar].sort((p, q) => q.soni - p.soni).map(r => [r.nomi, fmt(r.soni), (r.soni / D.talabalar.jami * 100).toFixed(1) + '%']).concat([[t('xorijiy'), fmt(D.hududlar.xorijiy), (D.hududlar.xorijiy / D.talabalar.jami * 100).toFixed(1) + '%']]))],
    arizalar: () => [t('xojalik'), table([t('raqam'), t('bino'), t('turi'), t('kun')], [...D.arizalar.royxat].sort((p, q) => q.kun - p.kun).map(r => [r.raqam, bName(byId(r.bino)), t(r.turi), r.kun]))]
  }[key];
  if (!m) return;
  const [title, html] = m();
  $('dlg-body').innerHTML = `<h3>${esc(title)}</h3>${html}<p class="light" style="margin-top:.8rem">${t('sinov')}</p>`;
  $('dlg').showModal();
}

// ---------- Kampus xaritasi (sxematik 2D) ----------
const occColor = v => v >= 85 ? 'var(--red)' : v >= 70 ? 'var(--yellow)' : v >= 50 ? 'var(--cyan)' : '#6f82ff';
function trees(blds) {
  const pts = [], clear = (x, y) => !blds.some(b => x > b.x - 16 && x < b.x + b.w + 22 && y > b.y - 16 && y < b.y + b.h + 24) && !(x > 765 && x < 960 && y > 85 && y < 405) && Math.abs(x - 505) > 22;
  for (let x = 128; x < 965; x += 26) for (const y of [64, 636]) if (clear(x, y)) pts.push([x, y]);
  for (let y = 90; y < 620; y += 26) for (const x of [124, 962]) if (clear(x, y)) pts.push([x, y]);
  [[300, 150], [330, 175], [570, 470], [600, 520], [650, 570], [380, 560], [420, 600], [700, 470], [560, 200], [270, 600]].forEach(p => clear(...p) && pts.push(p));
  return pts.map(([x, y], i) => `<circle cx="${x + 3}" cy="${y + 4}" r="9" fill="rgba(0,0,0,.3)"/><circle cx="${x}" cy="${y}" r="${7 + (i % 3)}" fill="#17406b" stroke="rgba(79,193,198,.35)" stroke-width="1"/><circle cx="${x - 2}" cy="${y - 3}" r="3" fill="#2a6f9a"/>`).join('');
}
function drawMap() {
  const blds = D.binolar.binolar, od = overdueBlds(), sel = S.sel;
  const ground = `<defs><pattern id="gr" width="25" height="25" patternUnits="userSpaceOnUse"><path d="M25 0H0V25" fill="none" stroke="rgba(150,175,255,.07)"/></pattern>
      <radialGradient id="lw" cx="50%" cy="45%" r="65%"><stop offset="0" stop-color="#13286a"/><stop offset="1" stop-color="var(--lawn)"/></radialGradient></defs>
    <rect width="1000" height="680" fill="url(#gr)"/>
    <rect x="104" y="44" width="874" height="612" rx="30" fill="url(#lw)" stroke="rgba(79,193,198,.35)" stroke-width="1.5"/>
    <rect x="104" y="44" width="874" height="612" rx="30" fill="url(#gr)"/>
    <g fill="none" stroke="var(--path)" stroke-linecap="round">
      <path d="M505 656V170" stroke-width="16"/>
      <path d="M128 215H965" stroke-width="10"/><path d="M128 328H760" stroke-width="10"/><path d="M268 492H760" stroke-width="10"/>
      <path d="M270 92V600" stroke-width="8"/><path d="M752 92V650" stroke-width="8"/>
    </g>
    <circle cx="505" cy="215" r="30" fill="#18306f" stroke="rgba(79,193,198,.4)"/><circle cx="505" cy="215" r="14" fill="#2a6f9a"/>
    <rect x="776" y="92" width="182" height="306" rx="91" fill="#3b2a5e" opacity=".85"/><rect x="796" y="112" width="142" height="266" rx="71" fill="var(--lawn2)" stroke="rgba(255,255,255,.12)"/>
    <path d="M820 245H914" stroke="rgba(255,255,255,.18)" stroke-width="2"/><circle cx="867" cy="245" r="20" fill="none" stroke="rgba(255,255,255,.18)" stroke-width="2"/>
    <rect x="488" y="650" width="34" height="12" rx="3" fill="var(--cyan)"/>
    ${trees(blds)}`;
  const bl = blds.map(b => {
    const roof = S.ly.band ? occColor(b.band) : 'var(--roof)';
    const cx = b.x + b.w / 2, cy = b.y + b.h / 2;
    let extra = '';
    if (S.ly.kam) {
      const off = b.kam - b.kam_on;
      extra += `<g transform="translate(${b.x + b.w - 4},${b.y - 6})"><rect x="-26" y="-12" width="${off ? 52 : 34}" height="22" rx="11" fill="${off ? 'var(--red)' : '#0f1d4d'}" stroke="var(--cyan)" stroke-width="${off ? 0 : 1.5}"/><circle cx="-15" cy="-1" r="4" fill="${off ? '#fff' : 'var(--teal)'}" class="${off ? 'pulse' : ''}"/><text x="${off ? -6 : -7}" y="4" font-size="13" font-weight="600" fill="${off ? '#fff' : 'var(--ink)'}">${off ? b.kam_on + '/' + b.kam : b.kam}</text></g>`;
    }
    if (S.ly.ariza && b.ariza > 0) {
      const late = od.has(b.id);
      extra += `<g transform="translate(${b.x + 2},${b.y - 6})"><circle r="13" fill="${late ? 'var(--red)' : 'var(--yellow)'}"/><text y="5" text-anchor="middle" font-size="14" font-weight="700" fill="${late ? '#fff' : '#1d1a05'}">${b.ariza}</text></g>`;
    }
    return `<g class="bld${sel === b.id ? ' sel' : ''}" data-b="${b.id}" tabindex="0" role="button" aria-label="${esc(bName(b))}">
      <rect x="${b.x + 8}" y="${b.y + 11}" width="${b.w}" height="${b.h}" rx="6" fill="rgba(0,0,0,.35)"/>
      <rect x="${b.x + 5}" y="${b.y + 7}" width="${b.w}" height="${b.h}" rx="6" fill="var(--side)"/>
      <rect class="roof" x="${b.x}" y="${b.y}" width="${b.w}" height="${b.h}" rx="6" fill="${roof}"/>
      <rect x="${b.x + 8}" y="${b.y + 8}" width="${b.w - 16}" height="${b.h - 16}" rx="3" fill="none" stroke="rgba(11,20,51,.16)" stroke-width="2"/>
      <path d="M${b.x + 5} ${b.y + 1.5}H${b.x + b.w - 5}" stroke="#fff" stroke-opacity=".7" stroke-width="2"/>
      <text x="${cx}" y="${cy + 5}" text-anchor="middle" font-size="14" font-weight="700" fill="#0b1433">${esc(bName(b, true))}</text>
      ${S.ly.band ? `<text x="${cx}" y="${cy + 23}" text-anchor="middle" font-size="13" font-weight="600" fill="#0b1433">${b.band}%</text>` : ''}
      ${extra}</g>`;
  }).join('');
  $('map').innerHTML = ground + bl;
  const c = camTotals();
  $('camsum').innerHTML = `<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="M15 10l5-3v10l-5-3zM3 6h12v12H3z"/></svg>${t('kam_holat')}: <b>${c.on}</b> ${t('ishlayapti')} · <b class="${c.tot - c.on ? 'hot' : ''}">${c.tot - c.on}</b> ${t('ochgan')}`;
  showInfo();
}
function showInfo() {
  const el = $('info'), b = S.sel && byId(S.sel);
  if (!b) { el.className = 'info'; el.innerHTML = ''; return; }
  const late = overdueBlds().has(b.id);
  el.className = 'info on';
  el.innerHTML = `<button class="x" id="info-x" aria-label="${t('yopish')}">×</button><h3>${esc(bName(b))}</h3>
    <div class="grid3">${stat(b.qavat, t('qavat'))}${stat(b.aud, t('aud'))}${stat(b.lab, t('lab'))}${stat(b.dars, t('dars'))}${stat(b.ariza, t('ochiq_ariza'), '', late ? 'hot' : '')}${stat(b.band + '%', t('band'))}</div>
    <p class="light" style="margin-top:.5rem">${t('kameralar')}: ${b.kam_on}/${b.kam} ${t('ishlayapti')}</p>`;
}

// ---------- Yuqori panel: vaqt va ob-havo ----------
function tick() {
  const now = new Date(), z = { timeZone: 'Asia/Tashkent' };
  $('clock').textContent = new Intl.DateTimeFormat('en-GB', { ...z, hour: '2-digit', minute: '2-digit', second: '2-digit', hourCycle: 'h23' }).format(now);
  const p = Object.fromEntries(new Intl.DateTimeFormat('en-US', { ...z, year: 'numeric', month: 'numeric', day: 'numeric' }).formatToParts(now).map(x => [x.type, x.value]));
  const wd = new Date(Date.UTC(+p.year, p.month - 1, +p.day)).getUTCDay(), L = T[S.lang];
  const ds = S.lang === 'uz' ? `${p.day}-${L.oy[p.month - 1]}, ${p.year}` : S.lang === 'ru' ? `${p.day} ${L.oy[p.month - 1]} ${p.year}` : `${p.day} ${L.oy[p.month - 1]} ${p.year}`;
  $('date').innerHTML = `${esc(L.hafta[wd])}<br>${esc(ds)}`;
}
function weather() {
  const w = D.ob_havo;
  $('wx').innerHTML = `<svg viewBox="0 0 32 32" aria-hidden="true"><circle cx="12" cy="12" r="6" fill="var(--yellow)"/><path d="M9 25h15a5 5 0 0 0 0-10 7 7 0 0 0-13 2 4 4 0 0 0-2 8z" fill="#c9d4ff"/></svg><b>${w.harorat > 0 ? '+' : ''}${w.harorat}°</b><span>${esc(w.shahar)}, ${esc(t(w.holat))}<br><span class="light" style="font-size:.82rem">${t('namlik')} ${w.namlik}% · ${t('sinov').split(':')[0]}</span></span>`;
}

// ---------- Boshqaruv ----------
function render() {
  document.documentElement.lang = S.lang;
  document.querySelectorAll('[data-t]').forEach(e => e.textContent = t(e.dataset.t));
  ['uz', 'ru', 'en'].forEach(l => $('l-' + l).setAttribute('aria-pressed', l === S.lang));
  TABS.forEach(x => $('tab-' + x).setAttribute('aria-selected', x === S.tab));
  $('auto').setAttribute('aria-pressed', S.auto);
  Object.keys(S.ly).forEach(k => $('ly-' + k).setAttribute('aria-pressed', S.ly[k]));
  const [l, r] = VIEWS[S.tab]();
  $('left').innerHTML = l.join(''); $('right').innerHTML = r.join('');
  weather(); tick(); drawMap(); draw3d();
}
function setTab(x, fromHash) {
  if (!TABS.includes(x)) x = 'umumiy';
  S.tab = x; S.ly.band = x === 'talim'; // Ta'lim yorlig'ida bandlik qatlami o'zi yoqiladi
  if (!fromHash && location.hash !== '#' + x) history.replaceState(null, '', '#' + x);
  // Yorliq almashganda kartochkalar va grafiklar bir marta "kirib keladi"
  const w = document.querySelector('.wall'); w.classList.remove('enter'); void w.offsetWidth; w.classList.add('enter');
  clearTimeout(enterT); enterT = setTimeout(() => w.classList.remove('enter'), 1200);
  render();
}
let rot = null, enterT = null;
function setAuto(on) {
  S.auto = on; clearInterval(rot);
  if (on) rot = setInterval(() => setTab(TABS[(TABS.indexOf(S.tab) + 1) % TABS.length]), CONFIG.aylanish_soniya * 1000);
  render();
}

function bind() {
  TABS.forEach(x => $('tab-' + x).addEventListener('click', () => setTab(x)));
  ['uz', 'ru', 'en'].forEach(l => $('l-' + l).addEventListener('click', () => { S.lang = l; try { localStorage.setItem('cb-lang', l); } catch (e) { } render(); }));
  $('auto').addEventListener('click', () => setAuto(!S.auto));
  Object.keys(S.ly).forEach(k => $('ly-' + k).addEventListener('click', () => { S.ly[k] = !S.ly[k]; render(); }));
  const pick = e => { const g = e.target.closest('.bld'); if (g) { S.sel = S.sel === g.dataset.b ? null : g.dataset.b; drawMap(); } };
  $('map').addEventListener('click', pick);
  $('map').addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); pick(e); } });
  $('info').addEventListener('click', e => { if (e.target.id === 'info-x') { S.sel = null; drawMap(); } });
  document.querySelector('.wall').addEventListener('click', e => {
    const b = e.target.closest('[data-d]'); if (b) detail(b.dataset.d);
    const x = e.target.closest('[data-x]'); if (x) { S.xona = S.xona === x.dataset.x ? null : x.dataset.x; render(); if (S.xona) xonaYubor(S.xona); }
  });
  $('dlg-x').addEventListener('click', () => $('dlg').close());
  addEventListener('hashchange', () => setTab(location.hash.slice(1), true));
  addEventListener('keydown', e => { if (e.key === 'Escape' && S.sel) { S.sel = null; drawMap(); } });
}

async function start() {
  bind();
  D = await loadAll();
  setTab(location.hash.slice(1) || 'umumiy', true);
  setInterval(tick, 1000);
  // F-7: ma'lumot sahifani qayta yuklamasdan yangilanadi
  setInterval(async () => { D = await loadAll(); render(); }, CONFIG.yangilash_daqiqa * 60000);
}
start().catch(err => { $('left').innerHTML = `<article class="card"><h2>Xatolik</h2><p>${esc(err.message)}</p><p class="light">README.md: sahifani http server orqali oching.</p></article>`; });
