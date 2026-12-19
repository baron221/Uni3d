// Xonalar holati: bugungi bandlik, joriy va keyingi dars.
// API (server.py, GET /api/v1/xonalar) buni o'zi hisoblab beradi.
// JSON rejimida (data/xonalar.json, faqat jadval) xuddi shu hisob shu yerda qilinadi.

const daq = s => { const [h, m] = s.split(':'); return +h * 60 + +m; };
const dars = d => d ? { para: d.para, boshlanish: d.boshlanish, tugash: d.tugash, fan: d.fan, guruh: d.guruh } : null;

function toshkent(now) {
  const p = Object.fromEntries(new Intl.DateTimeFormat('en-US', { timeZone: 'Asia/Tashkent', weekday: 'short', hour: '2-digit', minute: '2-digit', hourCycle: 'h23' })
    .formatToParts(now).map(x => [x.type, x.value]));
  const kun = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'].indexOf(p.weekday) + 1; // 1 = dushanba
  return { kun, m: +p.hour * 60 + +p.minute };
}

export function xonalarHolati(X, now = new Date()) {
  if (!X?.xonalar) return [];
  if (X.xonalar.every(x => 'band' in x)) return X.xonalar; // API allaqachon hisoblagan
  const { kun, m } = toshkent(now);
  const kunParalari = Math.max(0, ...X.xonalar.flatMap(x => (x.jadval || []).filter(d => d.kun === kun).map(d => d.para || 0)));
  return X.xonalar.map(x => {
    const j = x.jadval || [];
    const bugun = j.filter(d => d.kun === kun).sort((a, b) => daq(a.boshlanish) - daq(b.boshlanish));
    const joriy = bugun.find(d => daq(d.boshlanish) <= m && m < daq(d.tugash));
    const keyingi = bugun.find(d => daq(d.boshlanish) > m);
    return {
      raqam: x.raqam, nomi: x.nomi, qavat: x.qavat, sigim: x.sigim,
      band: !j.length ? -1 : kunParalari ? Math.round(bugun.length / kunParalari * 100) : 0,
      hozir_band: !!joriy, joriy_dars: dars(joriy), keyingi_dars: dars(keyingi)
    };
  });
}
