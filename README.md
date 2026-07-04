# ☀️ Akıllı Güneş Takip ve Enerji Optimizasyon Sistemi (STM32)

Bu proje, güneş panellerinin enerji üretim verimliliğini maksimize etmek amacıyla geliştirilmiş iki eksenli (Pan-Tilt) otonom bir mekatronik sistemdir. STM32 mikrodenetleyicisi üzerinde geliştirilen yazılım, LDR sensörlerinden gelen verileri dijital filtreden geçirerek motorları yönlendirir ve üretilen enerjiyi telemetri istasyonu olarak bilgisayara aktarır.

## 🚀 Projenin Öne Çıkan Özellikleri
* **Otonom Gökyüzü Taraması (Sky-Scanning):** Sistem ilk açıldığında gökyüzünü 20'şer derecelik adımlarla tarayarak lokal minimum tuzaklarından kurtulur ve en verimli ışık kaynağına kilitlenir.
* **ADC-DMA Mimarisi:** 5 farklı analog sensör verisi, işlemciyi (CPU) meşgul etmeden arka planda eşzamanlı olarak okunur.
* **Dijital Sinyal İşleme (DSP):** Sensörlerden gelen gürültülü veriler, Hareketli Ortalama (Moving Average) düşük geçiren filtresi ile pürüzsüzleştirilir.
* **5 Farklı Çalışma Modu:** Harici donanımsal kesme (EXTI) ve yazılımsal *Debounce* filtresi ile yönetilen modlar (Normal, Agresif, Sadece Yatay, Sadece Dikey, Eko).
* **Canlı Telemetri:** Üretilen enerji gerilim bölücü ile güvenli seviyeye çekilir, milivolt (mV) cinsine çevrilir ve UART üzerinden anlık olarak aktarılır.

## 🛠️ Kullanılan Donanımlar
- STM32 ARM Cortex-M Geliştirme Kartı
- 2x SG90 / MG996R Servo Motor
- 4x LDR (10k Pull-down dirençli)
- 2x 60x60mm Mini Güneş Paneli (Paralel bağlı)
- USB-TTL Seri Dönüştürücü
- 2x Push Buton (Mod Değişimi ve Donanımsal Reset)

## 🔌 Pin Bağlantı Şeması (Pinout)
| Modül | STM32 Pini | Açıklama |
| :--- | :--- | :--- |
| **Pan Motor** | `PA0` (TIM2_CH1) | Yatay Eksen PWM (50Hz) |
| **Tilt Motor** | `PA1` (TIM2_CH2) | Dikey Eksen PWM (50Hz) |
| **LDR Grubu** | `PA2, PA3, PA4, PA5` | ADC In (DMA aktif) |
| **Güneş Paneli** | `PA7` | ADC In (Voltaj Ölçümü) |
| **Mod Butonu** | `PA6` | EXTI Dış Kesme |
| **Reset Butonu**| `NRST` | Donanımsal Reset (Aktif Düşük) |
| **UART TX** | `PA9` | Telemetri Gönderimi (115200 Baud) |

## 💻 Telemetri Çıktı Örneği
Sistem bilgisayara bağlandığında (115200 baud rate) terminalde aşağıdaki gibi bir akış oluşturur:
```text
Mod: 0 | Pan: 1540 | Tilt: 1600 | LDR: 2100, 2150 | Panel: 4250 mV
Mod: 0 | Pan: 1542 | Tilt: 1600 | LDR: 2120, 2145 | Panel: 4280 mV
