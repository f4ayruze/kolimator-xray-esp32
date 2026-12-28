# Prototipe Kolimator Pesawat X-Ray Berbasis ESP32 (Tutup Kardus Otomatis)

Proyek lengkap **Firmware ESP32 + Simulasi Wokwi + Website Kontrol & Visualisasi Real-Time + Integrasi VS Code & Wokwi MCP**.

## Spesifikasi Sistem & Mekanik
- **Mikrokontroler**: ESP32 DevKitC V4 (`board-esp32-devkit-c-v4`)
- **Penutup Kolimator**: 4 Daun Tutup Kardus Otomatis (Horizontal Kiri-Kanan & Vertikal Atas-Bawah)
- **Derajat Penutupan Kolimator**: **0° s.d. 90°** (`0°` = Buka Penuh `100 × 100 mm`, `90°` = Tutup Penuh `0 × 0 mm`)
- **Orientasi 4 Servo (Semuanya Mengarah ke Kanan `→`)**:
  - `Servo H1` (**GPIO 18** — Horizontal Kiri): **Sesuai Arah** (`0° → 90°`)
  - `Servo H2` (**GPIO 19** — Horizontal Kanan): **Dibalik** (`90° → 0°`, atau mode cermin `180° → 90°`)
  - `Servo V1` (**GPIO 21** — Vertikal Atas): **Sesuai Arah** (`0° → 90°`)
  - `Servo V2` (**GPIO 22** — Vertikal Bawah): **Dibalik** (`90° → 0°`, atau mode cermin `180° → 90°`)
- **Input Fisik & Indikator**:
  - `Potensiometer Horizontal`: **GPIO 34** (ADC1 — aman dipakai bersamaan dengan WiFi ESP32)
  - `Potensiometer Vertikal`: **GPIO 35** (ADC1 — aman dipakai bersamaan dengan WiFi ESP32)
  - `Tombol Tekan Uji LED Wokwi`: **GPIO 32** (`INPUT_PULLUP` ke `GND`)
  - `Lampu LED Kolimator`: **GPIO 26**

## Cara Menjalankan (Website + Simulasi Wokwi Sinkron Dua Arah)

### 1. Buka Website Dashboard
Buka di browser:
- **`http://localhost:8090`** (atau buka langsung file `web/index.html`)

### 2. Jalankan Simulasi ESP32 di Wokwi (Pilih Salah Satu)
- **Opsi A — Langsung di VS Code (Ekstensi Wokwi sudah terinstal & Firmware sudah ter-build):**
  1. Buka folder `C:\Users\Lenovo\.gemini\antigravity\scratch\kolimator-esp32-iot` di VS Code.
  2. Tekan `F1` (atau `Ctrl+Shift+P`) lalu pilih **`Wokwi: Start Simulator`**.
  3.(Jika pertama kali memakai Wokwi di VS Code, klik *Request a New License* gratis dengan akun Wokwi Anda).
- **Opsi B — Langsung di Wokwi Web (`https://wokwi.com/projects/new/esp32`):**
  1. Tempel isi `sketch.ino` ke tab `sketch.ino`.
  2. Tempel isi `diagram.json` ke tab `diagram.json`.
  3. Buat/isi tab `libraries.txt` dengan isi file `libraries.txt` (`ESP32Servo` dan `PubSubClient`).
  4. Klik tombol **Start Simulation (Play)**.

Begitu simulasi Wokwi berjalan, ESP32 otomatis terhubung ke `Wokwi-GUEST` + broker MQTT dan status di Website berubah menjadi **TERHUBUNG LIVE: ESP32 / WOKWI**!
- Putar **Potensiometer** atau tekan **Tombol Kuning LED** di Wokwi -> Tutup kardus, 4 servo, derajat `0°–90°`, dan cahaya LED di Website ikut bergerak real-time!
- Geser/putar **Potensiometer Website** atau klik **Tombol LED** di Website -> Keempat servo dan LED di Wokwi ikut bergerak real-time!

### 3. Wokwi CLI & MCP di VS Code
- Binary `wokwi-cli` v0.29.1 telah terinstal di `C:\Users\Lenovo\.wokwi\bin\wokwi-cli.exe` dan ditambahkan ke User `PATH`.
- Konfigurasi MCP server Wokwi tersedia di `.vscode/mcp.json` (cukup masukkan `WOKWI_CLI_TOKEN` dari https://wokwi.com/dashboard/ci saat diminta oleh VS Code).
