# AC-Box WiFi Manager

> Sistem kontrol kunci pintu otomatis berbasis ESP32 dengan enkripsi AES-256 CBC, WiFi Manager, dan REST API

## 📋 Daftar Isi

- [Tentang Proyek](#-tentang-proyek)
- [Fitur Utama](#-fitur-utama)
- [Spesifikasi Teknis](#-spesifikasi-teknis)
- [Komponen yang Dibutuhkan](#-komponen-yang-dibutuhkan)
- [Library yang Dibutuhkan](#-library-yang-dibutuhkan)
- [Instalasi](#-instalasi)
- [Konfigurasi](#-konfigurasi)
- [Cara Penggunaan](#-cara-penggunaan)
- [API Endpoints](#-api-endpoints)
- [Arsitektur Keamanan](#-arsitektur-keamanan)
- [Troubleshooting](#-troubleshooting)
- [Kontributor](#-kontributor)

---

## 🎯 Tentang Proyek

**AC-Box WiFi Manager** adalah sistem kontrol pintu otomatis yang dibangun menggunakan mikrokontroler ESP32. Sistem ini memungkinkan pengguna untuk membuka kunci pintu melalui perangkat mobile atau web dengan komunikasi terenkripsi menggunakan AES-256 CBC. Proyek ini dirancang untuk keamanan tinggi dengan fitur timestamp verification, nonce protection, dan penyimpanan riwayat akses.

### Kasus Penggunaan
- Sistem kontrol akses untuk kantor atau gedung
- Smart lock untuk rumah pintar
- Sistem keamanan dengan logging dan audit trail
- Integrasi dengan aplikasi mobile Flutter (AC-Box)

---

## ✨ Fitur Utama

### 🔐 Keamanan
- **Enkripsi AES-256 CBC** dengan PKCS7 padding untuk semua komunikasi
- **Timestamp verification** untuk mencegah replay attacks
- **Nonce protection** untuk validasi permintaan unik
- **Shared key** dan **IV** yang di-hardcode untuk keamanan maksimal
- **Base64 encoding** untuk transmisi data yang aman

### 📡 Konektivitas
- **WiFi Manager** dengan captive portal untuk setup mudah
- **mDNS support** - akses menggunakan nama domain `ac-box.local`
- **Auto-reconnect** WiFi otomatis
- **NTP synchronization** untuk timestamp yang akurat (UTC+7 WIB)
- **REST API** berbasis AsyncWebServer

### 🚪 Kontrol Kunci
- **Pembukaan otomatis** dengan durasi yang dapat dikonfigurasi (default: 5 detik)
- **Auto-lock** setelah durasi tertentu
- **Manual lock/unlock** melalui API
- **Relay control** untuk solenoid lock

### 📊 Logging & Monitoring
- **Persistent storage** menggunakan Preferences (Flash memory)
- **Access history** dengan menyimpan hingga 50 entri terakhir
- **Unique access ID** untuk setiap pembukaan pintu
- **Clear history** endpoint untuk menghapus riwayat
- **Serial monitor** logging untuk debugging

### 🔄 WiFi Management
- **Easy WiFi setup** melalui captive portal
- **WiFi credential storage** di NVS (Non-Volatile Storage)
- **Reset WiFi** endpoint untuk menghapus kredensial dan setup ulang
- **Force setup mode** untuk konfigurasi ulang

---

## 🔧 Spesifikasi Teknis

### Hardware Requirements
- **Mikrokontroler**: ESP32 (semua varian)
- **Relay**: 5V Relay Module (untuk kontrol solenoid)
- **Solenoid Lock**: 12V DC Solenoid Lock
- **Power Supply**: 5V untuk ESP32, 12V untuk Solenoid
- **Pin Configuration**: GPIO 23 untuk relay (dapat dikonfigurasi)

### Software Requirements
- **Arduino IDE** versi 1.8.x atau lebih tinggi, atau **PlatformIO**
- **ESP32 Board Support** versi 2.0.x atau lebih tinggi
- **Library Dependencies** (lihat bagian Library)

### Spesifikasi Enkripsi
- **Algoritma**: AES-256-CBC
- **Padding**: PKCS#7
- **Key Size**: 32 bytes (256 bits)
- **IV Size**: 16 bytes
- **Block Size**: 16 bytes
- **Encoding**: Base64 untuk transmisi

### Network Specifications
- **Protocol**: HTTP (REST API)
- **Port**: 80 (HTTP)
- **mDNS Name**: `ac-box.local`
- **WiFi Mode**: Station (STA)
- **IP Assignment**: DHCP

---

## 🛠️ Komponen yang Dibutuhkan

### Komponen Elektronik

| Komponen | Spesifikasi | Jumlah | Keterangan |
|----------|-------------|--------|------------|
| ESP32 Development Board | ESP32-WROOM-32 atau sejenisnya | 1 | Mikrokontroler utama |
| Relay Module | 5V 1-Channel Relay | 1 | Untuk kontrol solenoid |
| Solenoid Lock | 12V DC Solenoid Lock | 1 | Mekanisme kunci |
| Power Supply | 5V 2A untuk ESP32 | 1 | Catu daya ESP32 |
| Power Supply | 12V 1A untuk Solenoid | 1 | Catu daya Solenoid |
| Resistor | 10kΩ (opsional) | 1 | Pull-down untuk relay |
| Kabel Jumper | Male-to-Female, Male-to-Male | Secukupnya | Koneksi antar komponen |
| Breadboard | - | 1 | Prototipe (opsional) |

### Skema Koneksi

```
ESP32 (GPIO 23) ----> Relay IN
ESP32 (GND) ---------> Relay GND
ESP32 (5V) ----------> Relay VCC

Relay COM -----------> Solenoid (+)
Relay NO ------------> 12V Power Supply (+)
Solenoid (-) --------> 12V Power Supply (-)
```

> **⚠️ PENTING**: Pastikan ground (GND) ESP32 dan power supply 12V terhubung bersama untuk referensi yang sama!

---

## 📚 Library yang Dibutuhkan

Berikut adalah daftar library yang harus diinstal di Arduino IDE:

### Core Libraries (Built-in ESP32)
- `WiFi.h` - WiFi connectivity
- `ESPmDNS.h` - mDNS responder
- `Preferences.h` - Flash storage
- `time.h` - Time management

### External Libraries (Harus Diinstal)

#### 1. WiFiManager
- **Versi**: 2.0.16-rc.2 atau lebih tinggi
- **Repository**: https://github.com/tzapu/WiFiManager
- **Instalasi Arduino IDE**:
  1. Buka `Sketch` → `Include Library` → `Manage Libraries`
  2. Cari "WiFiManager"
  3. Instal versi oleh **tzapu**

#### 2. ESPAsyncWebServer
- **Repository**: https://github.com/me-no-dev/ESPAsyncWebServer
- **Instalasi Manual**:
  1. Download ZIP dari GitHub
  2. Extract ke folder `libraries` Arduino
  3. Restart Arduino IDE

#### 3. AsyncTCP
- **Repository**: https://github.com/me-no-dev/AsyncTCP
- **Instalasi Manual** (diperlukan oleh ESPAsyncWebServer):
  1. Download ZIP dari GitHub
  2. Extract ke folder `libraries` Arduino
  3. Restart Arduino IDE

#### 4. ArduinoJson
- **Versi**: 6.x.x (PENTING: Gunakan versi 6, bukan 7)
- **Repository**: https://github.com/bblanchon/ArduinoJson
- **Instalasi Arduino IDE**:
  1. Buka `Sketch` → `Include Library` → `Manage Libraries`
  2. Cari "ArduinoJson"
  3. Instal versi 6.x oleh **Benoit Blanchon**

#### 5. NTPClient
- **Versi**: 3.2.1 atau lebih tinggi
- **Repository**: https://github.com/arduino-libraries/NTPClient
- **Instalasi Arduino IDE**:
  1. Buka `Sketch` → `Include Library` → `Manage Libraries`
  2. Cari "NTPClient"
  3. Instal versi oleh **Fabrice Weinberg**

### Crypto Libraries (Built-in ESP32)
- `mbedtls/aes.h` - AES encryption/decryption
- `mbedtls/base64.h` - Base64 encoding/decoding

> **💡 TIP**: Verifikasi semua library sudah terinstal dengan benar dengan memeriksa `Sketch` → `Include Library` di Arduino IDE.

---

## 📥 Instalasi

### 1. Persiapan Arduino IDE

#### a. Install ESP32 Board Support
1. Buka `File` → `Preferences`
2. Di bagian "Additional Board Manager URLs", tambahkan:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Buka `Tools` → `Board` → `Boards Manager`
4. Cari "esp32" dan install **esp32 by Espressif Systems**

#### b. Install Semua Library
Ikuti petunjuk instalasi di bagian [Library yang Dibutuhkan](#-library-yang-dibutuhkan)

### 2. Upload Program ke ESP32

#### a. Konfigurasi Board
1. Pilih board: `Tools` → `Board` → `ESP32 Arduino` → `ESP32 Dev Module`
2. Pilih port: `Tools` → `Port` → Pilih port COM yang sesuai
3. Konfigurasi lainnya (gunakan default):
   - Upload Speed: `921600`
   - CPU Frequency: `240MHz`
   - Flash Frequency: `80MHz`
   - Flash Mode: `QIO`
   - Flash Size: `4MB (32Mb)`
   - Partition Scheme: `Default 4MB with spiffs`

#### b. Upload Sketch
1. Buka file `WifiManager.ino`
2. Klik tombol **Upload** (→)
3. Tunggu hingga proses upload selesai
4. Buka **Serial Monitor** (`Tools` → `Serial Monitor`) dengan baud rate **115200**

### 3. First Time Setup

Setelah upload berhasil, ESP32 akan otomatis masuk ke mode setup:

1. **ESP32 akan membuat Access Point** dengan nama `AC-Box_Setup`
2. **Koneksi ke WiFi**:
   - Dari smartphone/laptop, cari dan hubungkan ke WiFi `AC-Box_Setup`
   - Captive portal akan muncul otomatis (jika tidak, buka browser dan akses `192.168.4.1`)
3. **Konfigurasi WiFi**:
   - Pilih jaringan WiFi yang ingin digunakan
   - Masukkan password WiFi
   - Klik **Save**
4. **ESP32 akan restart** dan terhubung ke WiFi yang dipilih
5. **Cek Serial Monitor** untuk melihat IP address yang diberikan

Contoh output Serial Monitor:
```
Terhubung ke WiFi: MyHomeWiFi dalam 3245 ms.
mDNS aktif, nama perangkat: ac-box
NTP Client dimulai.
Server Web berjalan di 192.168.1.100
```

---

## ⚙️ Konfigurasi

### 1. Konfigurasi Pin Relay

Ubah pin GPIO yang digunakan untuk relay di bagian atas kode:

```cpp
#define RELAY_PIN 23 // Ganti sesuai pin GPIO yang Anda gunakan
```

**Pin GPIO yang tersedia**:
- GPIO 2, 4, 5, 12-19, 21-23, 25-27, 32-33

**Pin yang TIDAK BOLEH digunakan**:
- GPIO 0, 1, 3 (digunakan untuk Serial)
- GPIO 6-11 (digunakan untuk Flash)
- GPIO 34-39 (input only, tidak bisa untuk output)

### 2. Konfigurasi Durasi Kunci Terbuka

Ubah durasi kunci terbuka (dalam milidetik):

```cpp
const int DOOR_OPEN_DURATION_MS = 5000; // 5 detik (default)
```

Contoh untuk durasi lain:
- 3 detik: `3000`
- 10 detik: `10000`
- 30 detik: `30000`

### 3. Konfigurasi Maksimal Riwayat

Ubah jumlah maksimal entri riwayat yang disimpan:

```cpp
const int MAX_HISTORY_ENTRIES = 50; // Maksimal 50 entri (default)
```

### 4. Konfigurasi Shared Key dan IV

> **🔒 SANGAT PENTING**: Ganti key dan IV dengan nilai random Anda sendiri!

```cpp
static const char* SHARED_KEY = "A1B2C3D4E5F67890GHIJKLMNOPQRSTUV"; // 32 karakter
static const char* SHARED_IV = "WXYZ1234567890AB"; // 16 karakter
```

**Cara membuat key yang aman**:
1. **SHARED_KEY**: Harus **32 karakter** (untuk AES-256)
2. **SHARED_IV**: Harus **16 karakter** (untuk AES block size)
3. Gunakan kombinasi huruf besar, kecil, angka, dan simbol
4. **JANGAN** gunakan kata yang mudah ditebak
5. Key dan IV ini **HARUS SAMA** dengan yang digunakan di aplikasi Flutter

**Contoh generator key online** (gunakan dengan hati-hati):
- https://www.allkeysgenerator.com/Random/Security-Encryption-Key-Generator.aspx

### 5. Konfigurasi NTP (Time Zone)

Ubah offset waktu sesuai zona waktu Anda:

```cpp
timeClient.setTimeOffset(25200); // Untuk WIB (UTC+7)
```

Zona waktu Indonesia:
- **WIB** (UTC+7): `25200` (Jakarta, Bandung, Medan)
- **WITA** (UTC+8): `28800` (Bali, Makassar, Balikpapan)
- **WIT** (UTC+9): `32400` (Jayapura, Ambon)

### 6. Konfigurasi Nama Device (mDNS)

Ubah nama device untuk mDNS:

```cpp
const char* DEVICE_NAME = "ac-box"; // Nama default
```

Setelah diubah, device dapat diakses melalui:
- `http://[nama-device].local/`
- Contoh: `http://my-door.local/`

---

## 🚀 Cara Penggunaan

### 1. Akses Melalui Browser

Setelah ESP32 terhubung ke WiFi, Anda dapat mengakses melalui:

**Opsi 1: Menggunakan IP Address**
```
http://192.168.1.100/
```
(Ganti dengan IP address yang muncul di Serial Monitor)

**Opsi 2: Menggunakan mDNS**
```
http://ac-box.local/
```

### 2. Integrasi dengan Aplikasi Flutter

Aplikasi Flutter AC-Box akan:

1. **Membuat payload JSON** dengan command, timestamp, dan nonce:
   ```json
   {
     "command": "buka",
     "timestamp": 1702473600,
     "nonce": 123456789
   }
   ```

2. **Enkripsi dengan AES-256-CBC** menggunakan shared key dan IV
3. **Encode dengan Base64** untuk transmisi
4. **Kirim ke ESP32** melalui endpoint `/buka?code=[encrypted_code]`
5. **Terima response** berupa access ID

### 3. Test Menggunakan Postman/cURL

> **⚠️ CATATAN**: Untuk testing, Anda perlu mengenkripsi payload terlebih dahulu menggunakan tools eksternal atau aplikasi Flutter.

**Contoh request** (setelah enkripsi):
```bash
curl "http://ac-box.local/buka?code=SGVsbG9Xb3JsZA=="
```

**Response sukses**:
```
12345
```
(Access ID yang unik)

---

## 🔌 API Endpoints

### 1. **Root Endpoint**
Endpoint untuk testing koneksi.

**Request:**
```
GET /
```

**Response:**
```
200 OK
Content-Type: text/plain

Selamat datang di AC-Box!
```

---

### 2. **Buka Kunci (Encrypted)**
Endpoint utama untuk membuka kunci pintu dengan enkripsi.

**Request:**
```
GET /buka?code=[encrypted_base64_code]
```

**Parameter:**
- `code` (required): Encrypted JSON payload dalam format Base64 URL-encoded

**Payload JSON (sebelum enkripsi):**
```json
{
  "command": "buka",
  "timestamp": 1702473600,
  "nonce": 123456789
}
```

**Proses Enkripsi:**
1. Convert JSON ke string
2. Encrypt dengan AES-256-CBC PKCS7 (menggunakan SHARED_KEY dan SHARED_IV)
3. Encode hasil enkripsi dengan Base64
4. URL-encode Base64 string

**Response Sukses:**
```
200 OK
Content-Type: text/plain

12345
```
(12345 adalah access ID unik)

**Response Error:**
```
400 Bad Request - Parameter 'code' hilang
400 Bad Request - Kode enkripsi tidak valid (decode base64 gagal)
400 Bad Request - Format data tidak valid
400 Bad Request - Perintah tidak valid
400 Bad Request - Kode kedaluwarsa (jika timestamp verification aktif)
500 Internal Server Error - Gagal mendekripsi kode
```

**Catatan Keamanan:**
- Endpoint ini memverifikasi timestamp untuk mencegah replay attacks
- Nonce digunakan untuk memastikan setiap request unik
- Kunci terbuka otomatis akan tertutup setelah durasi yang ditentukan

---

### 3. **Tutup Kunci Manual**
Endpoint untuk menutup kunci secara manual sebelum timer auto-close habis.

**Request:**
```
GET /tutup
```

**Response:**
```
200 OK
Content-Type: text/plain

Pintu ditutup secara manual
```

**Use Case:**
- Menutup pintu lebih cepat dari durasi auto-lock
- Emergency lock

---

### 4. **Ambil Riwayat Akses**
Endpoint untuk mengambil history access ID dari ESP32.

**Request:**
```
GET /riwayat
```

**Response:**
```json
200 OK
Content-Type: application/json

[12345, 12346, 12347, 12348, 12349]
```

**Keterangan:**
- Array berisi access ID dalam urutan kronologis
- Maksimal 50 entri terakhir disimpan
- Data disimpan di flash memory (persistent)

**Use Case:**
- Sinkronisasi riwayat dengan server backend
- Audit trail akses pintu
- Monitoring penggunaan

---

### 5. **Hapus Riwayat**
Endpoint untuk menghapus semua riwayat akses di ESP32.

**Request:**
```
GET /hapus_riwayat
```

**Response:**
```
200 OK
Content-Type: text/plain

Riwayat di ESP32 telah dihapus
```

**Catatan:**
- Menghapus semua data riwayat dari flash memory
- Reset counter log_count ke 0
- Operasi ini **tidak dapat dibatalkan**

---

### 6. **Reset WiFi (Factory Reset)**
Endpoint untuk menghapus kredensial WiFi dan memaksa ESP32 masuk ke setup mode.

**Request:**
```
GET /disconnect_wifi
```

**Response:**
```
200 OK
Content-Type: text/plain

WiFi credentials dihapus dan setup ulang ditandai. ESP32 akan reboot dalam beberapa detik...
```

**Proses:**
1. ESP32 akan memutus koneksi WiFi saat ini
2. Menghapus kredensial WiFi dari NVS (Non-Volatile Storage)
3. Set flag untuk force setup mode
4. Restart ESP32
5. ESP32 akan masuk ke captive portal mode (`AC-Box_Setup`)

**Use Case:**
- Pindah ke jaringan WiFi baru
- Troubleshooting koneksi
- Factory reset device

**Catatan:**
- Setelah endpoint dipanggil, ESP32 akan restart dalam 2 detik
- Riwayat akses **TIDAK** akan terhapus (hanya kredensial WiFi)
- Setelah restart, hubungkan ke WiFi `AC-Box_Setup` untuk setup ulang

---

### Status Codes Summary

| Code | Meaning | Keterangan |
|------|---------|------------|
| 200 | OK | Request berhasil |
| 400 | Bad Request | Parameter tidak valid atau hilang |
| 500 | Internal Server Error | Kesalahan server (enkripsi/dekripsi gagal) |

---

### Testing dengan cURL

**Contoh 1: Test root endpoint**
```bash
curl http://ac-box.local/
```

**Contoh 2: Tutup pintu manual**
```bash
curl http://ac-box.local/tutup
```

**Contoh 3: Ambil riwayat**
```bash
curl http://ac-box.local/riwayat
```

**Contoh 4: Hapus riwayat**
```bash
curl http://ac-box.local/hapus_riwayat
```

**Contoh 5: Reset WiFi**
```bash
curl http://ac-box.local/disconnect_wifi
```

**Contoh 6: Buka pintu (encrypted)** - Gunakan aplikasi Flutter untuk enkripsi
```bash
curl "http://ac-box.local/buka?code=YOUR_ENCRYPTED_BASE64_CODE"
```

---

## 🔒 Arsitektur Keamanan

### 1. Enkripsi AES-256-CBC

**Algoritma**: Advanced Encryption Standard dengan mode Cipher Block Chaining

**Spesifikasi**:
- **Key Size**: 256 bits (32 bytes) - Keamanan tinggi
- **Block Size**: 128 bits (16 bytes)
- **Mode**: CBC (Cipher Block Chaining)
- **Padding**: PKCS#7
- **IV**: 16 bytes (Initialization Vector)

**Mengapa AES-256-CBC?**
- ✅ Standar enkripsi yang direkomendasikan oleh NIST
- ✅ Resistant terhadap brute force attacks
- ✅ CBC mode mencegah pattern recognition
- ✅ PKCS#7 padding memastikan data length selalu kelipatan block size

### 2. Flow Enkripsi & Dekripsi

```mermaid
graph TD
    A[Flutter App] -->|1. Create JSON| B{JSON Payload}
    B -->|2. Encrypt AES-256-CBC| C[Encrypted Bytes]
    C -->|3. Base64 Encode| D[Base64 String]
    D -->|4. URL Encode| E[URL-Safe String]
    E -->|5. HTTP GET Request| F[ESP32]
    F -->|6. URL Decode| G[Base64 String]
    G -->|7. Base64 Decode| H[Encrypted Bytes]
    H -->|8. Decrypt AES-256-CBC| I[JSON Payload]
    I -->|9. Verify| J{Valid?}
    J -->|Yes| K[Open Door]
    J -->|No| L[Reject Request]
```

**Langkah Enkripsi (Flutter/Client)**:
1. Buat JSON payload dengan `command`, `timestamp`, dan `nonce`
2. Convert JSON ke string
3. Encrypt menggunakan AES-256-CBC dengan SHARED_KEY dan SHARED_IV
4. Apply PKCS#7 padding
5. Encode hasil enkripsi dengan Base64
6. URL-encode untuk transmisi HTTP

**Langkah Dekripsi (ESP32)**:
1. Terima parameter `code` dari HTTP GET
2. URL-decode Base64 string
3. Decode Base64 ke bytes
4. Decrypt menggunakan AES-256-CBC dengan SHARED_KEY dan SHARED_IV
5. Remove PKCS#7 padding
6. Parse JSON dan verify payload

### 3. Timestamp Verification

**Purpose**: Mencegah replay attacks

**Implementasi** (saat ini dinonaktifkan untuk testing):
```cpp
unsigned long currentTime = time(nullptr);
if (abs((long)(currentTime - receivedTimestamp)) > 600) { // 10 menit
    // Reject request
}
```

**Cara Kerja**:
- ESP32 sinkronisasi waktu dengan NTP server (`pool.ntp.org`)
- Client mengirim timestamp Unix saat request dibuat
- ESP32 membandingkan timestamp request dengan waktu server
- Jika selisih > 10 menit, request ditolak

**Untuk Mengaktifkan**:
Uncomment baris 363-373 di `WifiManager.ino`:
```cpp
if (currentTime == 0) {
    Serial.println("Waktu NTP belum sinkron, tidak bisa verifikasi timestamp.");
} else if (abs((long)(currentTime - receivedTimestamp)) > 600) {
    Serial.println("Timestamp terlalu lama: " + String(receivedTimestamp));
    request->send(400, "text/plain", "Kode kedaluwarsa");
    return;
}
```

### 4. Nonce Protection

**Purpose**: Memastikan setiap request unik (mencegah replay attacks)

**Implementasi** (saat ini dinonaktifkan untuk testing):
```cpp
unsigned long lastNonce = preferences.getULong("last_nonce", 0);
if (receivedNonce <= lastNonce) {
    // Reject request - possible replay attack
}
preferences.putULong("last_nonce", receivedNonce);
```

**Cara Kerja**:
- Client generate nonce acak untuk setiap request
- ESP32 menyimpan nonce terakhir yang valid
- Jika nonce baru ≤ nonce sebelumnya, request ditolak
- Mencegah penggunaan ulang request yang sama

**Untuk Mengaktifkan**:
Uncomment baris 378-384 di `WifiManager.ino`

### 5. Layer Keamanan

```mermaid
graph TB
    subgraph "Security Layers"
        A[1. HTTPS - Transport Layer] -.->|Opsional| B[2. AES-256 Encryption]
        B --> C[3. Timestamp Verification]
        C --> D[4. Nonce Validation]
        D --> E[5. Command Validation]
        E --> F[6. Access Control]
    end
    F --> G[Execute Command]
```

**Layer 1: Transport Security** (Opsional)
- Implementasi HTTPS untuk enkripsi transport layer
- Saat ini menggunakan HTTP (untuk simplicity)

**Layer 2: Payload Encryption** ✅
- AES-256-CBC untuk enkripsi end-to-end
- Bahkan jika traffic diintercept, payload tetap aman

**Layer 3: Timestamp Verification** (Dapat diaktifkan)
- Mencegah replay attacks dengan time-based validation
- Window 10 menit untuk toleransi clock skew

**Layer 4: Nonce Protection** (Dapat diaktifkan)
- Setiap request memiliki nonce unik
- Mencegah penggunaan ulang request yang sama

**Layer 5: Command Validation** ✅
- Hanya command "buka" yang valid
- Reject semua command lain

**Layer 6: Access Logging** ✅
- Setiap akses dicatat dengan unique ID
- Audit trail untuk investigasi

### 6. Best Practices

**✅ DO:**
- Ganti SHARED_KEY dan SHARED_IV dengan nilai random
- Gunakan key yang panjang dan kompleks (32 karakter)
- Aktifkan timestamp verification untuk produksi
- Aktifkan nonce protection untuk produksi
- Simpan shared key dengan aman (jangan commit ke Git)
- Gunakan HTTPS jika memungkinkan
- Rotate key secara berkala

**❌ DON'T:**
- Jangan gunakan key default yang disediakan
- Jangan share key melalui channel yang tidak aman
- Jangan disable enkripsi
- Jangan hardcode key di aplikasi mobile (gunakan secure storage)
- Jangan mengabaikan error dekripsi

---

## 🔍 Troubleshooting

### 1. ESP32 Tidak Bisa Upload

**Gejala**: Error "Failed to connect to ESP32" atau "espcomm_upload_mem failed"

**Solusi**:
1. **Tekan dan tahan tombol BOOT** saat proses upload
2. Pastikan driver USB-to-Serial sudah terinstal:
   - CP210x: https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers
   - CH340: http://www.wch.cn/downloads/CH341SER_ZIP.html
3. Coba upload speed yang lebih rendah: `Tools` → `Upload Speed` → `115200`
4. Cek kabel USB - gunakan kabel data, bukan kabel charging only
5. Coba port USB yang berbeda

---

### 2. Captive Portal Tidak Muncul

**Gejala**: Setelah connect ke WiFi `AC-Box_Setup`, captive portal tidak muncul

**Solusi**:
1. **Buka browser manual** dan akses: `http://192.168.4.1`
2. Disable mobile data (Android) atau cellular data (iOS)
3. Pastikan ESP32 dalam mode setup:
   - Cek Serial Monitor untuk output "Memulai WiFiManager..."
4. Restart ESP32 dan coba lagi
5. Untuk force setup mode, panggil endpoint `/disconnect_wifi` terlebih dahulu

---

### 3. ESP32 Tidak Terhubung ke WiFi

**Gejala**: ESP32 restart terus-menerus atau tidak dapat koneksi

**Solusi**:
1. **Cek password WiFi** - pastikan benar (case-sensitive)
2. **Cek keamanan WiFi** - WPA2 Personal didukung, WPA2 Enterprise tidak
3. **Cek channel WiFi** - ESP32 hanya mendukung 2.4GHz (bukan 5GHz)
4. **Cek jarak** - pastikan ESP32 dalam jangkauan router
5. **Reset kredensial**:
   ```cpp
   WiFi.disconnect(true);  // Hapus kredensial lama
   ESP.restart();
   ```
6. Pastikan WiFi router menggunakan channel 1-11 (bukan 12-14)

---

### 4. mDNS Tidak Berfungsi

**Gejala**: `ac-box.local` tidak bisa diakses

**Solusi**:
1. **Cek Serial Monitor** - pastikan muncul "mDNS aktif"
2. **Windows**: Install Bonjour Print Services
   - Download: https://support.apple.com/kb/DL999
3. **Linux**: Install Avahi
   ```bash
   sudo apt-get install avahi-daemon
   ```
4. **Gunakan IP address** sebagai alternatif (cek di Serial Monitor)
5. Pastikan device dan smartphone/laptop dalam satu subnet
6. Beberapa router tidak mendukung mDNS - gunakan IP langsung

---

### 5. Relay Tidak Berfungsi

**Gejala**: Relay tidak klik atau solenoid tidak aktif

**Solusi**:
1. **Cek koneksi**:
   - ESP32 GPIO → Relay IN
   - ESP32 5V → Relay VCC
   - ESP32 GND → Relay GND
2. **Cek pin GPIO** - pastikan sesuai dengan `RELAY_PIN` di kode
3. **Test relay manual**:
   ```cpp
   digitalWrite(RELAY_PIN, HIGH);  // Relay ON
   delay(2000);
   digitalWrite(RELAY_PIN, LOW);   // Relay OFF
   ```
4. **Cek tegangan**:
   - GPIO output ESP32: 3.3V
   - Relay trigger: < 2V untuk ON (biasanya cukup)
   - Jika relay membutuhkan 5V trigger, gunakan level shifter
5. **Cek polaritas** - beberapa relay active LOW, beberapa active HIGH
6. **Cek power supply**:
   - Solenoid 12V membutuhkan power supply terpisah
   - Jangan power solenoid dari pin ESP32!

---

### 6. Enkripsi/Dekripsi Gagal

**Gejala**: Error "Gagal decode base64" atau "Gagal mendekripsi AES CBC PKCS7"

**Solusi**:
1. **Pastikan SHARED_KEY dan IV sama**:
   - ESP32 dan Flutter app harus menggunakan key yang sama
   - Key: 32 karakter
   - IV: 16 karakter
2. **Cek Base64 encoding**:
   - Pastikan menggunakan standard Base64 (bukan Base64URL)
   - Flutter: `base64.encode()`
   - ESP32: `mbedtls_base64_decode()`
3. **Cek URL encoding**:
   - Base64 string harus di-URL encode sebelum dikirim
   - Karakter `+` harus menjadi `%2B`
   - Karakter `/` harus menjadi `%2F`
4. **Debug payload**:
   ```cpp
   Serial.println("Kode enkripsi (URL Encoded) diterima: " + encodedCode);
   Serial.println("Kode enkripsi (Base64) setelah URL decode: " + encryptedCode);
   Serial.println("Data terdekripsi: " + decryptedJson);
   ```
5. **Cek padding**:
   - Pastikan menggunakan PKCS#7 padding
   - Flutter: `Padding.PKCS7`
6. **Cek mode enkripsi**:
   - Mode: CBC (bukan ECB atau CTR)
   - Flutter: `aes.encryptCBC()` atau `Encrypter(AES(key, mode: AESMode.cbc))`

---

### 7. NTP Synchronization Gagal

**Gejala**: Timestamp verification selalu error atau waktu tidak akurat

**Solusi**:
1. **Cek koneksi internet** - ESP32 perlu akses ke NTP server
2. **Cek firewall** - pastikan UDP port 123 tidak diblokir
3. **Ganti NTP server**:
   ```cpp
   NTPClient timeClient(ntpUDP, "time.google.com", 0, 60000);
   // atau
   NTPClient timeClient(ntpUDP, "id.pool.ntp.org", 0, 60000);  // Indonesia
   ```
4. **Cek time offset**:
   ```cpp
   timeClient.setTimeOffset(25200);  // WIB = UTC+7
   ```
5. **Manual update**:
   ```cpp
   timeClient.forceUpdate();
   ```
6. **Disable timestamp verification** untuk testing (tidak direkomendasikan untuk produksi)

---

### 8. Riwayat Tidak Tersimpan

**Gejala**: Endpoint `/riwayat` mengembalikan array kosong atau data hilang setelah restart

**Solusi**:
1. **Cek Preferences initialization**:
   ```cpp
   preferences.begin(PREFERENCES_NAMESPACE, false);
   ```
2. **Cek free flash space**:
   ```cpp
   Serial.println("Free heap: " + String(ESP.getFreeHeap()));
   ```
3. **Test manual**:
   ```cpp
   preferences.putUInt("test", 12345);
   Serial.println(preferences.getUInt("test", 0));  // Should print 12345
   ```
4. **Clear dan reset**:
   ```cpp
   preferences.clear();
   preferences.putUInt("log_count", 0);
   ```
5. **Cek namespace** - pastikan konsisten di semua fungsi

---

### 9. Auto-Lock Tidak Berfungsi

**Gejala**: Pintu tidak tertutup otomatis setelah durasi yang ditentukan

**Solusi**:
1. **Cek loop()**:
   - Pastikan tidak ada `delay()` yang panjang di `loop()`
   - Function `loop()` harus berjalan cepat dan kontinu
2. **Cek timer**:
   ```cpp
   if (isDoorOpen) {
       Serial.println("Door open time: " + String(millis() - doorOpenStartTime));
   }
   ```
3. **Cek DOOR_OPEN_DURATION_MS**:
   ```cpp
   const int DOOR_OPEN_DURATION_MS = 5000;  // 5 detik
   ```
4. **Test manual close**:
   ```cpp
   closeDoor();  // Panggil langsung di loop untuk test
   ```

---

### 10. Serial Monitor Tidak Menampilkan Output

**Gejala**: Serial Monitor kosong atau menampilkan karakter aneh

**Solusi**:
1. **Cek baud rate** - pastikan Serial Monitor di-set ke **115200**
2. **Cek line ending** - pilih "Both NL & CR" atau "Newline"
3. **Reset ESP32** - tekan tombol EN/RST
4. **Cek driver USB** - pastikan driver terinstal dengan benar
5. **Coba close & reopen Serial Monitor**
6. **Tambahkan delay** di `setup()`:
   ```cpp
   void setup() {
       Serial.begin(115200);
       delay(1000);  // Tunggu Serial ready
       Serial.println("ESP32 Started!");
   }
   ```

---

### Common Error Messages

| Error Message | Penyebab | Solusi |
|---------------|----------|---------|
| `Parameter 'code' hilang` | Request tidak ada parameter code | Tambahkan `?code=...` di URL |
| `Gagal decode base64` | Base64 string tidak valid | Cek encoding & URL encoding |
| `Gagal mendekripsi AES CBC` | Key/IV tidak cocok atau data corrupt | Cek key, IV, dan proses enkripsi |
| `Format data tidak valid` | JSON tidak valid setelah dekripsi | Cek struktur JSON sebelum enkripsi |
| `Perintah tidak valid` | Field "command" bukan "buka" | Pastikan command = "buka" |
| `Kode kedaluwarsa` | Timestamp terlalu lama | Sinkronkan waktu atau disable verification |
| `Waktu NTP belum sinkron` | ESP32 belum connect ke NTP server | Tunggu beberapa saat atau cek koneksi |

---

### Debug Checklist

Jika masalah masih berlanjut, ikuti checklist ini:

- [ ] Serial Monitor baud rate = 115200
- [ ] WiFi terhubung (cek Serial Monitor untuk IP address)
- [ ] Semua library terinstal dengan benar
- [ ] Pin relay sesuai dengan definisi di kode
- [ ] SHARED_KEY dan SHARED_IV sama di ESP32 dan Flutter
- [ ] Power supply mencukupi (5V 2A untuk ESP32)
- [ ] Ground ESP32 dan power supply terhubung
- [ ] Relay dan solenoid wiring benar
- [ ] Firewall tidak memblokir port 80
- [ ] mDNS atau IP address dapat di-ping
- [ ] NTP server dapat diakses (untuk timestamp verification)

---

## 👥 Kontributor

Proyek ini dikembangkan untuk sistem AC-Box dengan integrasi Flutter mobile app.

### Developer
- **Mada Jabbar** - ESP32 WiFi Manager & AC-Box System

### Related Projects
- **Flutter AC-Box** - Mobile application untuk kontrol akses pintu
- **ESP32 AC-Box** - Hardware implementation

---

## 📄 Lisensi

Proyek ini dikembangkan untuk keperluan pribadi/internal. Silakan hubungi developer untuk informasi lisensi.

---

## 📞 Support & Contact

Jika Anda menemukan bugs atau memiliki pertanyaan:

1. **Cek Troubleshooting Guide** di atas
2. **Cek Serial Monitor** untuk error messages
3. **Enable debug output** di WiFiManager:
   ```cpp
   wm.setDebugOutput(true);
   ```
4. **Report issue** dengan informasi:
   - ESP32 board type
   - Arduino IDE version
   - Library versions
   - Serial Monitor output
   - Error messages

---

## 🔄 Changelog

### Version 1.0.0 (Current)
- ✅ WiFi Manager dengan captive portal
- ✅ AES-256-CBC encryption/decryption
- ✅ REST API endpoints
- ✅ Access history logging (50 entries)
- ✅ NTP time synchronization
- ✅ Auto-lock mechanism
- ✅ mDNS support
- ✅ Persistent storage dengan Preferences
- ✅ WiFi reset endpoint
- ⏸️ Timestamp verification (optional)
- ⏸️ Nonce protection (optional)

### Future Improvements
- [ ] HTTPS support untuk transport security
- [ ] OTA (Over-The-Air) firmware update
- [ ] Web dashboard untuk monitoring
- [ ] Multiple user management
- [ ] Access control dengan PIN/password
- [ ] Integration dengan smart home systems (Home Assistant, Google Home)
- [ ] Battery/power monitoring
- [ ] Door sensor integration
- [ ] Notification system (email/push notification)

---

## 🙏 Acknowledgments

**Libraries & Tools:**
- [WiFiManager](https://github.com/tzapu/WiFiManager) by tzapu
- [ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer) by me-no-dev
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson) by Benoit Blanchon
- [NTPClient](https://github.com/arduino-libraries/NTPClient) by Fabrice Weinberg
- [Arduino ESP32](https://github.com/espressif/arduino-esp32) by Espressif Systems
- [mbedTLS](https://github.com/ARMmbed/mbedtls) for cryptography

---

**⭐ Jika proyek ini bermanfaat, jangan lupa beri star!**

---

*README ini dibuat dengan sangat detail untuk memudahkan setup, konfigurasi, dan troubleshooting sistem AC-Box WiFi Manager.*
