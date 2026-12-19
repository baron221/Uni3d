// Ma'lumot qatlami. Dashboard faqat shu fayl orqali ma'lumot oladi.
// Hozir: data/*.json (sinov ma'lumotlari).
// Keyin: CONFIG.manba = 'api' qilib, CONFIG.api ga oraliq baza API manzili yoziladi.
// API har bir modul uchun xuddi shu JSON tuzilishini qaytarishi kerak.

export const CONFIG = {
  manba: 'json',          // 'json' yoki 'api'
  json: 'data/',          // sinov fayllari papkasi
  api: '/api/v1/',        // 2-bosqich: oraliq baza API (masalan FastAPI)
  yangilash_daqiqa: 5,    // kartochkalar sahifani qayta yuklamay yangilanadi
  aylanish_soniya: 20,    // avtomatik aylanish rejimida yorliq almashish vaqti
  chegaralar: { davomat_sariq: 80, davomat_qizil: 70, ariza_kun: 3 },
  // "3D bino" yorlig'i: Unreal Pixel Streaming sahifasining manzili, masalan 'http://192.168.1.20:80'.
  // Bo'sh bo'lsa, oqim o'rniga sxematik rasm va izoh chiqadi.
  pixel_streaming: ''
};

export const MODULLAR = ['kampus', 'talabalar', 'hududlar', 'xodimlar', 'fakultetlar',
  'arizalar', 'binolar', 'ob_havo', 'talim', 'ilmiy', 'hamkorlik', 'xonalar'];

async function one(nom) {
  const url = CONFIG.manba === 'api' ? CONFIG.api + nom : CONFIG.json + nom + '.json';
  const r = await fetch(url, { cache: 'no-store' });
  if (!r.ok) throw new Error(nom + ': ' + r.status);
  return r.json();
}

// Bir manba ishlamasa, oxirgi ma'lumot saqlanadi va "eski" belgisi qo'yiladi (ТЗ, 5.3).
const oxirgi = {};
export async function loadAll() {
  const res = await Promise.allSettled(MODULLAR.map(one));
  res.forEach((r, i) => {
    const k = MODULLAR[i];
    if (r.status === 'fulfilled') oxirgi[k] = { ...r.value, _eski: false };
    else if (oxirgi[k]) oxirgi[k]._eski = true;
  });
  return oxirgi;
}
