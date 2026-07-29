 # ☀️ Akıllı Güneş Takip ve Enerji Optimizasyon Sistemi

<p align="center">
  <img src="https://img.shields.io/badge/MCU-STM32%20Cortex--M-03234B?style=flat-square&logo=stmicroelectronics&logoColor=white" alt="STM32">
  <img src="https://img.shields.io/badge/Dil-C-00599C?style=flat-square&logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/HAL-STM32CubeIDE-1E88E5?style=flat-square" alt="CubeIDE">
  <img src="https://img.shields.io/badge/UART-115200%20baud-4CAF50?style=flat-square" alt="UART">
  <img src="https://img.shields.io/badge/Lisans-MIT-yellow?style=flat-square" alt="Lisans">
</p>

İki eksenli (Pan-Tilt) otonom bir güneş takip sistemi. STM32 üzerinde geliştirilen yazılım, 4 adet LDR sensöründen gelen verileri ADC-DMA ile CPU'yu meşgul etmeden okur, dijital filtreden geçirir ve servo motorları ışık kaynağına yönlendirir. Panelin ürettiği anlık gerilim, UART üzerinden bilgisayara aktarılarak bir telemetri istasyonu oluşturulur.

Sabit açıyla yerleştirilen güneş panelleri gün içindeki güneş hareketi nedeniyle ciddi verim kaybı yaşar. Bu proje, endüstriyel solar tracker sistemlerinin mikro ölçekli bir simülasyonu olarak gömülü sistem ve kontrol teorisi prensiplerini gerçek bir probleme uygular.

> **Ders:** Mikroişlemci Sistemleri — Dönem Projesi

---

## 🎥 Demo

https://github.com/user-attachments/assets/1bb49956-10bf-4de9-9f85-03bf6f878897

---

## 🚀 Öne Çıkan Özellikler

| Özellik | Açıklama |
| :--- | :--- |
| **Gökyüzü Taraması (Sky-Scanning)** | Sistem ilk enerjilendiğinde veya reset atıldığında Pan/Tilt eksenlerini 20'şer birimlik adımlarla tarar, her adımda panel voltajını ölçer ve **global maksimumu** bulup o noktaya kilitlenir. Böylece lokal minimum (karanlık bölge) tuzağına düşmez. |
| **ADC + DMA Mimarisi** | 5 analog kanal (4 LDR + 1 panel) CPU müdahalesi olmadan doğrudan RAM'e aktarılır. Ana döngü serbest kalır. |
| **Hareketli Ortalama Filtresi** | Her sensör için son **10 ölçüm** bir dizide tutulur ve ortalaması alınır. Düşük geçiren filtre (LPF) mantığıyla elektriksel gürültü ve anlık parlamalar bastırılarak motor titremesi (jitter) engellenir. |
| **Histerezis (Tölerans Eşiği)** | Zıt yönler arası ışık farkı eşik değerini (**~150**) aşmadıkça motorlar konumunu korur. Kontrol sistemlerindeki "sürekli salınım" problemi ve gereksiz güç tüketimi önlenir. |
| **Sanal Açı Sınırları** | PWM sinyallerine yazılımsal alt/üst limitler tanımlanarak servo motorların fiziksel gövdeyi zorlaması ve dişli atlaması engellenir. |
| **5 Çalışma Modu (EXTI)** | Harici donanımsal kesme + **300 ms yazılımsal debounce** filtresi ile mod değişimi. |
| **Canlı Telemetri** | Gerilim bölücü ile güvenli seviyeye çekilen panel çıkışı mV cinsine çevrilir, `sprintf` ile paketlenip **her 500 ms'de bir** UART üzerinden gönderilir. |

### Çalışma Modları

| Mod | Ad | Davranış |
| :---: | :--- | :--- |
| `0` | Normal | Orta hızda, dengeli iki eksenli takip |
| `1` | Agresif | Hızlı tepki süresi, dinamik hedefler için |
| `2` | Sadece Yatay | Tilt ekseni kilitli, yalnızca Pan hareketi |
| `3` | Sadece Dikey | Pan ekseni kilitli, yalnızca Tilt hareketi |
| `4` | Eko | Düşük hız ve minimum hareket, maksimum enerji tasarrufu |

---

## 🛠️ Donanım Bileşenleri

- **Mikrodenetleyici:** STM32 ARM Cortex-M geliştirme kartı
- **Aktüatörler:** 2x Servo Motor (SG90 / MG996R) — Pan ve Tilt eksenleri
- **Sensörler:** 4x LDR, 10 kΩ pull-down direnç ile gerilim bölücü olarak konfigüre edilmiş
- **Enerji Üretimi:** 2x 60x60 mm mini güneş paneli — akım kapasitesini artırmak için **paralel** bağlı
- **Koruma Devresi:** 2x 470 Ω direnç ile kurulan gerilim bölücü. Panel voltajını yarıya düşürerek ADC pinlerini (maks. 3.3 V) korur
- **Haberleşme:** USB-TTL seri dönüştürücü
- **Kullanıcı Arayüzü:** 2x push buton (mod değişimi + donanımsal reset)

---

## 🔌 Pin Bağlantı Şeması

| Modül | STM32 Pini | Açıklama |
| :--- | :--- | :--- |
| **Pan Motor** | `PA0` (TIM2_CH1) | Yatay eksen PWM (50 Hz) |
| **Tilt Motor** | `PA1` (TIM2_CH2) | Dikey eksen PWM (50 Hz) |
| **LDR Grubu** | `PA2, PA3, PA4, PA5` | ADC In (DMA aktif) |
| **Güneş Paneli** | `PA7` | ADC In (voltaj ölçümü, gerilim bölücü sonrası) |
| **Mod Butonu** | `PA6` | EXTI dış kesme |
| **Reset Butonu** | `NRST` | Donanımsal reset (aktif düşük) — Sky-Scanning'i tetikler |
| **UART TX** | `PA9` | Telemetri gönderimi (115200 baud) |

> ⚠️ **Uyarı:** Panel çıkışını doğrudan ADC pinine bağlamayın. STM32 ADC girişleri maksimum 3.3 V'a dayanıklıdır; 2x 470 Ω gerilim bölücü zorunludur.

---

## ⚙️ Kurulum ve Çalıştırma

1. Depoyu klonlayın:
   ```bash
   git clone https://github.com/<kullanici-adi>/<repo-adi>.git
   ```
2. Projeyi **STM32CubeIDE** ile açın (`File > Open Projects from File System`).
3. Şemaya göre donanım bağlantılarını yapın.
4. Derleyip karta yükleyin (`Run > Debug`).
5. Bilgisayarda bir seri terminal açın (PuTTY, Tera Term veya `screen`):
   ```bash
   # Linux / macOS
   screen /dev/ttyUSB0 115200
   ```
6. Karta enerji verin veya NRST'ye basın — sistem gökyüzü taramasını başlatacaktır.

---

## 💻 Telemetri Çıktısı

```text
Mod: 0 | Pan: 1540 | Tilt: 1600 | LDR: 2100, 2150 | Panel: 4250 mV
Mod: 0 | Pan: 1542 | Tilt: 1600 | LDR: 2120, 2145 | Panel: 4280 mV
Mod: 1 | Pan: 1560 | Tilt: 1585 | LDR: 2340, 2330 | Panel: 4610 mV
```

---

## 🐛 Karşılaşılan Problemler ve Çözümler

| Problem | Çözüm |
| :--- | :--- |
| **Çapraz kablolama / ters tepki** — Sensör yönleri ters çalışıyordu | Donanım sökülmeden, yazılımdaki LDR okuma matrisinin index değerleri değiştirilerek çözüldü |
| **İşlemci kilitlenmesi** — ADC-DMA'nın aşırı hızlı örneklemesi `while(1)` döngüsünü bloke ediyordu | ADC sampling time maksimuma çekildi; mod butonu için polling yerine EXTI kesme mimarisine geçildi |
| **USB port kilitlenmesi** — Debug sırasında "Device connect error" | IDE üzerinden **"Connect under reset"** ayarı etkinleştirildi |
| **Mekanik sıkışma (dişli atlama)** — Motorlar uç noktalarda zorlanıyordu | PWM sinyallerine mekanik yapıya uygun yazılımsal alt/üst sınırlar tanımlandı |
| **Aşım (Overshoot)** — Yüksek hızlı takipte hedef ıskalanıp sistem titriyordu | Adım büyüklükleri kalibre edildi |

---

## 🎯 Sonuç

Proje kapsamında analog sensör okuma, dijital sinyal filtreleme, kesme (interrupt) yönetimi, PWM motor kontrolü ve seri haberleşme gibi kritik gömülü sistem konseptleri başarıyla uygulanmıştır. Geliştirilen Gökyüzü Taraması algoritması, sistemi basit bir ışık takipçisi olmaktan çıkarıp kendi kendini optimize edebilen akıllı bir enerji istasyonuna dönüştürmüştür.
