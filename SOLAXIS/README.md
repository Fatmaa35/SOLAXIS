# Günebakan: Güneş Takip Sistemi (AT89C51)

Dört ışık sensörüyle güneşin yönünü bulan ve güneş panelini iki servo motorla güneşe çeviren sistem. Kod **Keil µVision (C51)** ile yazıldı, devre **Proteus 8** ile simüle edildi.

## Devre

![Proteus devresi](SOLAXIS/img/solaxis.png)

## Çalışma mantığı

Panel her zaman **daha aydınlık olan tarafa** döner.

```
   LDR1 (sol üst)  │  LDR2 (sağ üst)
  ─────────────────┼─────────────────
   LDR3 (sol alt)  │  LDR4 (sağ alt)
```

| Daha çok ışık alan | Hareket eden servo | Yön |
|---|---|---|
| LDR1 + LDR3 (sol) | Yatay | Sola (açı azalır) |
| LDR2 + LDR4 (sağ) | Yatay | Sağa (açı artar) |
| LDR1 + LDR2 (üst) | Dikey | Yukarı (açı artar) |
| LDR3 + LDR4 (alt) | Dikey | Aşağı (açı azalır) |

- **Ölü bölge:** Işık farkı küçükse (±12) servo hareket etmez; böylece titreme olmaz.
- **Gece modu:** Dört sensör de karanlıksa panel doğuya (Y = 0°, D = 20°) döner ve sabahı bekler.
- **Sınırlar:** Yatay servo 0–180°, dikey servo 0–90°.

LCD'de anlık açılar, ışık farkları ve mod görünür:
```
Y:090 D:045 GUN      ← yatay açı, dikey açı, mod
dY:+00 dD:+00        ← sol-sağ ve üst-alt ışık farkı
```

## Bileşenler

| Etiket | Bileşen | Değer |
|---|---|---|
| U1 | Mikrodenetleyici | AT89C51 |
| U2 | ADC | ADC0808 |
| LCD1 | LCD 16x2 | LM016L |
| LDR1–LDR4 | Işık sensörü | LDR |
| R2–R5 | Direnç (LDR bölücü) | 10 kΩ |
| RP1 | Direnç dizisi (P0 pull-up) | RESPACK-8 |
| — | Servo motor × 2 | MOTOR-PWMSERVO |
| — | ADC saati | DCLOCK, 500 kHz |
| X1, C1, C2 | Kristal, kondansatör | 12 MHz, 33 pF |
| C3, R1 | Reset | 10 µF, 10 kΩ |

## Bağlantılar

| Birim | Pin | Bağlantı |
|---|---|---|
| LDR1–LDR4 | +5V – LDR – orta nokta – 10 kΩ – GND | Orta noktalar → IN0, IN1, IN2, IN3 |
| ADC0808 | OUT8 … OUT1 | P1.0 … P1.7 (OUT8 = en düşük bit) |
| ADC0808 | ADD A, ADD B, ADD C | P3.0, P3.1, GND |
| ADC0808 | EOC | P3.2 |
| ADC0808 | ALE + START (birlikte) | P3.3 |
| ADC0808 | OE | P3.4 |
| ADC0808 | CLOCK | DCLOCK (500 kHz) |
| ADC0808 | VREF(+) / VREF(−) | +5V / GND |
| LCD1 | D0–D7 | P0.0–P0.7 (RP1 ile +5V'a pull-up) |
| LCD1 | RS, E | P3.5, P3.6 |
| LCD1 | VSS, RW / VDD | GND / +5V |
| Yatay servo | Sinyal | P2.0 |
| Dikey servo | Sinyal | P2.1 |
| U1 | EA | +5V |

## Servo sinyali

Servolar her 20 ms'de bir darbe alır; darbe süresi açıyı belirler:

| Açı | Darbe süresi |
|---|---|
| 0° | 1,0 ms |
| 90° | 1,5 ms |
| 180° | 2,0 ms |

İki servo tek bir Timer (Timer 0) ile sürülür: 20 ms'lik süre içinde önce yatay, sonra dikey servonun darbesi üretilir.

## Çalıştırma

1. **Keil:** `src/gunebakan.c` ile AT89C51 projesi oluşturun. **Xtal: 12 MHz**, **Create HEX File** işaretli, **F7** ile derleyin.
2. **Proteus:** `proteus/` klasöründeki projeyi açın ve ayarları yapın:
   - U1 → Program File: `.hex`, Clock Frequency: **12MHz**
   - Servolar → Minimum Angle: **0**, Maximum Angle: **180**, darbe süresi: **1 ms – 2 ms**
   - DCLOCK → Frequency: **500k**
3. Simülasyonu başlatın ve LDR'lerin ↑ ↓ düğmeleriyle ışığı değiştirin:
   - Dört LDR'nin ışığını eşit artırın → LCD **GUN** moduna geçer.
   - Sol LDR'lerin (1 ve 3) ışığını artırın → yatay servo sola döner.
   - Üst LDR'lerin (1 ve 2) ışığını artırın → dikey servo yukarı kalkar.
   - Dördünü de en aza indirin → **GECE** modu, panel doğuya döner.

Not: Simülasyonda LDR'ler panelle birlikte dönmediği için, ışık farkı devam ettiği sürece servo sınır açıya kadar gider. Gerçek devrede panel döndükçe sensörlerin ışığı eşitlenir ve panel kendiliğinden durur.
