# Analisis Kelayakan — 5 L on-board

Semua angka = estimasi sampai mobil ditimbang/diukur. Tandai **ESTIMASI**.

## 1. Anggaran berat

| Komponen | Massa (kg) |
|---|---|
| Air 5 L | 5.0 |
| Tangki HDPE 5 L + fitting | 0.6 |
| Rangka hollow 20×20 + plat 2–3 mm | 2.5 |
| Tower 2 pilar + guide + belt + pulley | 1.8 |
| Carriage + nozzle + selang | 0.8 |
| Pompa diaphragm 12V | 0.9 |
| Baterai 12V 5Ah | 1.5 |
| Box elektronik + ESP32 + driver | 0.7 |
| Bracket + baut M5/M6 | 0.6 |
| **Payload total** | **± 14.4** |
| Mobil RC | < 5 |
| **Total berjalan** | **± 19.4** |

**Rasio payload : mobil ≈ 4 : 1.** Sangat berat untuk mobil RC di bawah 5 kg. Wajib uji bertahap; kalau gagal, perkecil tangki atau pakai mobil skala lebih besar.

### Rekomendasi pengurangan berat
- Rangka aluminium 20×20 (bukan besi) → hemat ± 1,2 kg.
- Baterai 12V 5Ah, bukan 7Ah → hemat 0.6 kg.
- Geared stepper 5V 1:16, bukan NEMA 23 → hemat ± 0.9 kg (lihat §4).
- Tangki 3 L untuk prototipe → hemat 2 kg.
Target realistis prototipe: **± 12 kg payload, total ± 17 kg**.

## 2. Beban roda

Asumsi 4 roda, distribusi rata (kasus terburuk):
```
Statis  : 19.6 / 4 = 4.9 kg/roda
Dinamis : 3g → 14.7 kg/roda
```
- Cek rating suspensi/spring: jangan sampai mentok.
- Cek motor drive: arus naik saat beban berat, ESC bisa cut-off.
- Naikkan preload shock atau ganti spring lebih keras.

## 3. Risiko terguling

Tower 1,5 m + tangki belakang menaikkan pusat gravitasi (CoG).

```
Batas terguling: a_tip = g × (track/2) / h_cog
Contoh: track 0,30 m, h_cog 0,45 m
a_tip = 9.81 × 0.15 / 0.45 = 3.27 m/s² ≈ 0.33g
```
Grip ban di tanah/rumput ± 0.5g → **mobil bisa terguling sebelum selip** saat belok tajam.

Mitigasi wajib:
- Tangki serendah mungkin, di atas chassis — bukan di puncak tower.
- Track diperlebar (spacer roda) bila memungkinkan.
- Mode transport: tower diturunkan.
- Saat menyemprot: kecepatan rendah, hindari belok tajam.
- Tambah outrigger/paha lipat kecil di belakang bila perlu.

## 4. Torsi pengangkat

Carriage seimbang, jadi motor hanya melawan gesekan + ketidakseimbangan.
Asumsi gaya perlu 5–10 N, pulley GT2 20T radius 6.4 mm:
```
T = 10 × 0.0064 = 0.064 Nm
```
| Motor | Torsi tahan | Gaya di pulley | Verdict |
|---|---|---|---|
| Geared 5V 1:16 | ± 0.04–0.08 Nm | 6–12 N | cukup **hanya jika** carriage seimbang |
| NEMA 17 48mm | ± 0.55 Nm | ± 86 N | cadangan besar (butuh A4988) |
| NEMA 23 | 1.2–3 Nm | ± 190 N | berlebihan, berat |

Rekomendasi: mulai dengan geared 5V (murah, ringan). Kalau slip saat uji,
ganti NEMA 17 + A4988 tanpa mengubah mekanik.

## 5. Kekuatan rangka (cek cepat)

Besi hollow 20×20×1.2 mm, bentang 400 mm, beban total 150 N terbagi:
```
M = P·L/8 = 150 × 0.4 / 8 = 7.5 Nm
I = (20⁴ − 17.6⁴)/12 = 5.337 × 10³ mm⁴
σ = M·c/I = 7.5 × 0.01 / 5.337e-9 = 14 MPa
SF = 235 / 14 ≈ 16 (statis)
```
Dengan 3g: σ ≈ 42 MPa, SF ≈ 5.6. **Rangka aman.**

Titik lemah bukan rangka, tapi:
- Bracket ke chassis/bodi plastik.
- Baut M5 ke plastik → wajib pakai plat distribusi beban + baut tembus ke chassis logam.
- Jangan menggantung beban ke bodi plastik.

## 6. Daya

| Beban | Arus 12V |
|---|---|
| Pompa | 2–3 A |
| Stepper 5V (lewat buck) | 0.15 A |
| Solenoid | 0.8 A |
| ESP32 + sensor | 0.3 A |
| **Peak** | **± 4.3 A** |

- Tanpa fuse (keputusan pengguna); risiko korsleting ditanggung — pasang fuse blade 10 A bila memungkinkan.
- Baterai 12V 5Ah → ± 45–70 menit pemakaian campur (teori 70–100 menit).
- Pompa start butuh arus lonjakan: tambah kapasitor 1000 µF di rail 12V.
- Buck 5V terpisah untuk ESP32.

## 7. Verdict

| Aspek | Status |
|---|---|
| Rangka 5 L | ✅ layak |
| Beban chassis | ⚠️ uji bertahap, reinforcement mounting |
| Terguling | ⚠️ risiko nyata, wajib mode transport + jalan pelan |
| Torsi | ⚠️ cukup jika carriage seimbang, margin tipis |
| Daya | ✅ cukup |
| 30 L | ❌ tidak layak on-board |

**Kesimpulan:** 5 L on-board bisa, dengan syarat:
1. Rangka aluminium, bukan besi.
2. Mounting ke chassis logam + plat distribusi, bukan bodi plastik.
3. Tower bisa diturunkan saat transport.
4. Uji 2 L dulu, naik bertahap ke 5 L.
5. Kecepatan dibatasi saat tower naik.
