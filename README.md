# 🔥 Techo Smart - IoT Electric Kettle Control & Monitoring Dashboard

**Kelompok 5** - Sistem IoT Teko Elektrik Pintar dengan Auto Cut-Off dan Kendali Jarak Jauh

---

## 📋 Deskripsi Proyek

**Techo Smart** adalah purwarupa sistem IoT untuk mengendalikan dan memantau teko elektrik secara real-time melalui dashboard web. Sistem ini menggunakan ESP32 sebagai mikrokontroler utama, sensor suhu DS18B20, modul relay untuk auto cut-off, dan protokol MQTT untuk komunikasi dua arah antara perangkat keras dan antarmuka web.

### 🎯 Fitur Utama:

✅ **Pemantauan Suhu Real-Time** - Data langsung dari sensor DS18B20  
✅ **Kontrol Jarak Jauh** - Atur target suhu & ON/OFF relay via web  
✅ **Auto Cut-Off Protection** - Relay otomatis diputus saat target tercapai  
✅ **Visualisasi Interaktif** - Animasi SVG teko, grafik Chart.js, gauge melingkar  
✅ **Mode Preset Cepat** - Suhu ideal untuk Susu (70°C), Teh Hijau (80°C), Kopi (90°C), Mendidih (100°C)  
✅ **Alarm Virtual** - Buzzer web audio berbunyi saat target tercapai  
✅ **Mode LIVE / Simulasi** - Dapat terhubung ke ESP32 fisik atau simulasi internal  

---

## 🔌 Arsitektur Sistem

```
┌─────────────────────────────────────────────────────────────────┐
│                     ESP32 Wokwi Simulator                       │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐     │
│  │  DS18B20     │───▶│  Read Temp   │───▶│   Publish    │     │
│  │  Sensor      │    │  Real-Time   │    │  via MQTT    │     │
│  └──────────────┘    └──────────────┘    └──────┬───────┘     │
│                                                   │             │
│  ┌──────────────┐    ┌──────────────┐           │             │
│  │  Relay 220V  │◄───│  GPIO 23     │◄──────────┘             │
│  └──────────────┘    └──────────────┘  Subscribe Control      │
└─────────────────────────────────────────────────────────────────┘
                                ▲
                                │  MQTT over WSS
                                │  broker.hivemq.com
                                ▼
┌─────────────────────────────────────────────────────────────────┐
│                   Web Dashboard (GitHub Pages)                  │
│  ┌────────────────────────────────────────────────────────────┐ │
│  │  • Circular Gauge Suhu                                     │ │
│  │  • Grafik Telemetri Real-Time (Chart.js)                  │ │
│  │  • Animasi Teko SVG (Gelembung, Uap, Warna Air)          │ │
│  │  • Slider Set-Point (40-100°C)                            │ │
│  │  • Tombol Power ON/OFF                                     │ │
│  │  • JSON Payload Inspector                                  │ │
│  └────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────┘
```

---

## 🛠️ Hardware Requirements

| Komponen | Spesifikasi | GPIO Pin |
|----------|-------------|----------|
| Mikrokontroler | ESP32 DevKit V1 | - |
| Sensor Suhu | DS18B20 Waterproof | GPIO 4 |
| Relay Module | 1 Channel 5V / 220V AC | GPIO 23 |
| Buzzer | Active 5V | GPIO 12 |
| LED Merah | Indikator Heating | GPIO 25 |
| LED Hijau | Indikator Ready | GPIO 26 |
| LCD Display | 16x2 I2C (Address 0x27) | SDA: GPIO 21, SCL: GPIO 22 |

---

## 🌐 MQTT Topics Configuration

### 📥 Subscribe (Dashboard ← ESP32)

| Topic | Payload Format | Fungsi |
|-------|----------------|--------|
| `techosmart/kelompok5/telemetri/suhu` | `{"temperature": 28.5, "setpoint": 90}` | Update suhu real-time |
| `techosmart/kelompok5/status/alat` | `{"status": "HEATING"}` | Sinkronisasi status perangkat |

### 📤 Publish (Dashboard → ESP32)

| Topic | Payload Format | Fungsi |
|-------|----------------|--------|
| `techosmart/kelompok5/kontrol/setpoint` | `"90"` | Kirim target suhu (40-100°C) |
| `techosmart/kelompok5/kontrol/power` | `"ON"` atau `"OFF"` | Kontrol relay pemanas |

---

## 🚀 Quick Start - Sinkronisasi dengan Wokwi

### **1. Buka Dashboard Web**
Akses: **[https://[username].github.io/techo-smart-iot/](https://[username].github.io/techo-smart-iot/)**

Dashboard akan otomatis mencoba terhubung ke MQTT broker HiveMQ.

### **2. Setup Simulasi Wokwi**

1. **Buka Wokwi Simulator**: https://wokwi.com/projects/new/esp32
2. **Upload Firmware**:
   - Copy file `wokwi/sketch.ino` ke Wokwi editor
   - Copy file `wokwi/diagram.json` ke Wokwi project
   - Buat file `libraries.txt` dengan isi:
     ```
     PubSubClient
     ArduinoJson
     OneWire
     DallasTemperature
     LiquidCrystal I2C
     ```
3. **Start Simulation** (klik tombol Play ▶️)
4. **Cek Serial Monitor** - Pastikan muncul:
   ```
   WiFi connected!
   MQTT connected!
   Subscribed to control topics
   Published telemetry: {"temperature":28.0,"setpoint":90}
   ```

### **3. Verifikasi Koneksi LIVE**

✅ **Status dashboard berubah hijau**: "MQTT: LIVE WOKWI ✓"  
✅ **Banner hijau muncul**: "MODE LIVE WOKWI: Terhubung real-time..."  
✅ **Suhu ter-update otomatis** setiap 2 detik dari sensor DS18B20

---

## 🧪 Testing Scenario

### **Test 1: Pemantauan Suhu Real-Time**
1. Di Wokwi, klik sensor **DS18B20**
2. Edit properties → Temperature: `50`
3. ✅ Dashboard update instant ke 50.0°C
4. ✅ Gauge berubah warna biru → oranye
5. ✅ Grafik Chart.js menambah titik data

### **Test 2: Kontrol Set-Point dari Web**
1. Di dashboard, geser slider set-point ke **80°C**
2. ✅ Wokwi Serial Monitor: `Set-Point updated to: 80`
3. ✅ LCD Wokwi menampilkan: `Set:80C`

### **Test 3: Kontrol Power ON/OFF**
1. Klik tombol **"MULAI MEMANASKAN (ON)"**
2. ✅ Relay module di Wokwi menyala (hijau)
3. ✅ LED Merah di Wokwi menyala
4. ✅ Serial Monitor: `Relay ON - Heating started`

### **Test 4: Auto Cut-Off Protection**
1. Set target suhu: **90°C**
2. Tekan tombol Power ON
3. Ubah suhu sensor DS18B20 ke **90°C**
4. ✅ Relay otomatis OFF
5. ✅ Buzzer Wokwi beep 3x
6. ✅ LED Hijau Wokwi menyala
7. ✅ Dashboard menampilkan banner "TARGET SUHU TERCAPAI!"
8. ✅ Buzzer virtual web berbunyi

---

## 📂 Struktur File Project

```
IOT/
├── index.html                                    # Dashboard utama (GitHub Pages)
├── techo_smart_iot_electric_kettle_control_monitoring_dashboard.html  # Backup
├── README.md                                     # Dokumentasi
├── wokwi/
│   ├── sketch.ino                               # Firmware ESP32 dengan MQTT
│   ├── diagram.json                             # Wiring diagram Wokwi
│   └── libraries.txt                            # Library dependencies
├── LAPORAN REFRENSI.pdf                          # Referensi proyek
├── Perancangan_Techo_Smart_Lengkap.docx         # Dokumentasi lengkap
└── Screenshot_4.png                              # Screenshot UI
```

---

## 🔧 Teknologi yang Digunakan

### **Frontend (Dashboard)**
- HTML5, CSS3 (Tailwind CSS)
- JavaScript (Vanilla)
- MQTT.js (WebSocket client)
- Chart.js (Grafik real-time)
- Lucide Icons
- Web Audio API (Buzzer virtual)

### **Backend (ESP32)**
- Arduino Framework
- PubSubClient (MQTT)
- ArduinoJson
- OneWire + DallasTemperature (DS18B20)
- LiquidCrystal I2C

### **Communication**
- MQTT Protocol over WebSocket Secure (WSS)
- Broker: HiveMQ Public (broker.hivemq.com:8884)

---

## 📊 Performance Metrics

| Metrik | Target | Actual |
|--------|--------|--------|
| MQTT Connection Time | < 5s | ✅ ~2s |
| Telemetry Update Rate | 2s | ✅ 2s |
| Dashboard Latency | < 500ms | ✅ ~300ms |
| Auto Cut-Off Response | < 1s | ✅ ~500ms |

---

## 🐛 Troubleshooting

### ❌ Dashboard stuck "MQTT: Menghubungkan..."
**Solusi:**
- Cek koneksi internet browser
- Reload page (Ctrl + Shift + R)
- Pastikan Wokwi simulation sudah running

### ❌ Suhu tidak update di dashboard
**Solusi:**
- Cek Serial Monitor Wokwi → Pastikan publish telemetry setiap 2s
- Buka Browser Console (F12) → Cek error MQTT
- Pastikan topik MQTT identik: `techosmart/kelompok5/telemetri/suhu`

### ❌ Relay tidak menyala saat tekan tombol ON
**Solusi:**
- Cek Serial Monitor → Harus muncul `Message arrived [techosmart/kelompok5/kontrol/power] ON`
- Jika tidak muncul → ESP32 belum subscribe, restart Wokwi
- Jika muncul tapi relay tidak menyala → Cek wiring GPIO 23

---

## 👥 Tim Pengembang

**Kelompok 5** - Program Studi Teknik Informatika

---

## 📄 Lisensi

Project ini dibuat untuk keperluan edukasi dan presentasi tugas akhir mata kuliah IoT.

---

## 🔗 Links

- **Live Demo**: [GitHub Pages URL]
- **Wokwi Project**: [Link simulasi Wokwi]
- **MQTT Broker**: wss://broker.hivemq.com:8884/mqtt

---

**Made with ❤️ by Kelompok 5 - Techo Smart Team**
