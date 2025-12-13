// --- Library yang Dibutuhkan ---
#include <WiFi.h>
#include <WiFiManager.h> // https://github.com/tzapu/WiFiManager
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h> // https://github.com/bblanchon/ArduinoJson
#include <Preferences.h> // Untuk menyimpan riwayat secara persisten
#include <NTPClient.h>   // Tambahkan library ini
#include <WiFiUdp.h>     // Dibutuhkan oleh NTPClient
#include <time.h>        // Untuk fungsi formatting waktu (opsional, jika ingin menyimpan waktu lokal di ESP32 untuk keperluan lain)
#include "mbedtls/aes.h" // Tambahkan library mbedTLS AES
#include "mbedtls/base64.h" // Tambahkan library base64 mbedTLS

// --- Konfigurasi Pin dan Relay ---
#define RELAY_PIN 23 // Ganti sesuai pin GPIO yang Anda gunakan

// --- Konstanta ---
const char* DEVICE_NAME = "ac-box";
const char* PREFERENCES_NAMESPACE = "acbox_config"; // Gunakan namespace yang konsisten
const char* PREFERENCES_DISCONNECT_FLAG = "needs_setup"; // Key baru untuk flag
const int MAX_HISTORY_ENTRIES = 50; // Maksimal jumlah entri riwayat disimpan
const int DOOR_OPEN_DURATION_MS = 5000; // Durasi kunci terbuka dalam milidetik (5 detik)

// --- Variabel Global ---
AsyncWebServer server(80); // Server web berjalan di port 80
Preferences preferences; // Untuk menyimpan data riwayat di flash

// Variabel untuk status kunci
bool isDoorOpen = false; // Status kunci saat ini
unsigned long doorOpenStartTime = 0; // Waktu kunci mulai dibuka

// Variabel untuk NTP
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60000); // Server NTP dan interval update (60 detik)
unsigned long lastNTPUpdate = 0;

// Variabel untuk ID akses
unsigned long accessIdCounter = 0; // Counter untuk ID akses unik

// --- Hardcode SHARED_KEY dan IV ---
// Pastikan panjangnya sesuai (32 byte untuk AES-256, 16 byte untuk IV)
static const char* SHARED_KEY = "A1B2C3D4E5F67890GHIJKLMNOPQRSTUV"; // 32 karakter acak
static const char* SHARED_IV = "WXYZ1234567890AB"; // 16 karakter acak
const size_t KEY_SIZE = 32; // Untuk AES-256
const size_t IV_SIZE = 16; // Untuk AES
const size_t AES_BLOCK_SIZE = 16; // Ukuran blok AES

// Buffer sementara untuk dekripsi
static byte tempBuffer[256]; // Sesuaikan ukuran jika payload bisa lebih besar

// --- Fungsi URL Decode untuk Base64 ---
String urlDecodeBase64(String input) {
    String output = input;
    // Ganti spasi dengan '+' karena server ESP mungkin telah mengganti '+' menjadi spasi
    output.replace(' ', '+');
    // Decode karakter '%' seperti biasa
    String finalOutput = "";
    char ch;
    for (size_t i = 0; i < output.length(); i++) {
        if (output[i] == '%' && i + 2 < output.length()) {
            // Decode %XX
            sscanf(output.substring(i + 1, i + 3).c_str(), "%x", (unsigned int*)&ch);
            finalOutput += ch;
            i += 2;
        } else {
            // Karakter '+' sekarang adalah karakter '+' asli dari Base64, simpan
            finalOutput += output[i];
        }
    }
    return finalOutput;
}

// --- Fungsi Dekripsi AES CBC PKCS7 ---
bool decryptAES_CBC_PKCS7(const byte* encryptedData, size_t encryptedLength, byte* decryptedData, size_t* decryptedLength) {
    mbedtls_aes_context aes_ctx;
    mbedtls_aes_init(&aes_ctx);

    // Inisialisasi AES untuk dekripsi
    if( mbedtls_aes_setkey_dec( &aes_ctx, (const unsigned char*)SHARED_KEY, KEY_SIZE * 8 ) != 0 ) {
        Serial.println("Gagal inisialisasi AES key untuk dekripsi CBC");
        mbedtls_aes_free(&aes_ctx);
        return false;
    }

    // Pastikan panjang data adalah kelipatan dari block size (16 byte untuk AES)
    if (encryptedLength % AES_BLOCK_SIZE != 0) {
        Serial.println("Panjang data enkripsi bukan kelipatan 16 (untuk CBC)");
        mbedtls_aes_free(&aes_ctx);
        return false;
    }

    // Buffer sementara untuk IV (ambil dari nilai yang di-hardcode)
    byte iv_buffer[AES_BLOCK_SIZE];
    memcpy(iv_buffer, SHARED_IV, IV_SIZE);

    // Lakukan dekripsi CBC block per block
    for(size_t i = 0; i < encryptedLength; i += AES_BLOCK_SIZE) {
        if( mbedtls_aes_crypt_cbc( &aes_ctx, MBEDTLS_AES_DECRYPT, AES_BLOCK_SIZE, iv_buffer, &encryptedData[i], &decryptedData[i] ) != 0 ) {
            Serial.println("Gagal dekripsi blok AES CBC");
            mbedtls_aes_free(&aes_ctx);
            return false;
        }
        // Untuk CBC, output blok sebelumnya digunakan sebagai IV untuk blok berikutnya
        // Kita gunakan buffer sementara yang diupdate setiap iterasi
        memcpy(iv_buffer, &encryptedData[i], AES_BLOCK_SIZE);
    }

    // Hitung panjang padding dan hapus padding PKCS7
    byte paddingLength = decryptedData[encryptedLength - 1];
    if (paddingLength == 0 || paddingLength > AES_BLOCK_SIZE) {
        Serial.println("Panjang padding tidak valid: " + String(paddingLength));
        mbedtls_aes_free(&aes_ctx);
        return false;
    }

    // Verifikasi padding (opsional tapi dianjurkan)
    for (int i = 0; i < paddingLength; i++) {
        if (decryptedData[encryptedLength - 1 - i] != paddingLength) {
            Serial.println("Verifikasi padding PKCS7 gagal.");
            mbedtls_aes_free(&aes_ctx);
            return false;
        }
    }

    *decryptedLength = encryptedLength - paddingLength;
    decryptedData[*decryptedLength] = '\0'; // Null-terminate

    mbedtls_aes_free(&aes_ctx);
    return true;
}

// --- Fungsi Buka Kunci (Dengan Penjadwalan Tutup Otomatis) ---
void openDoor() {
  if (!isDoorOpen) { // Jika kunci saat ini tertutup
    digitalWrite(RELAY_PIN, HIGH); // Aktifkan relay -> Solenoid mati -> Kunci terbuka
    isDoorOpen = true;
    doorOpenStartTime = millis(); // Catat waktu mulai
    Serial.println("Kunci DIBUKA. Akan otomatis TERTUTUP dalam " + String(DOOR_OPEN_DURATION_MS / 1000.0) + " detik.");
  } else {
    Serial.println("Kunci sudah dalam keadaan TERBUKA.");
  }
}

// Fungsi untuk menutup kunci secara manual atau otomatis
void closeDoor() {
  if (isDoorOpen) { // Jika kunci saat ini terbuka
    digitalWrite(RELAY_PIN, LOW);  // Matikan relay -> Solenoid aktif -> Kunci tertutup
    isDoorOpen = false;
    Serial.println("Kunci ditutup (manual atau otomatis).");
  } else {
    Serial.println("Kunci sudah dalam keadaan TERTUTUP.");
  }
}

// --- Fungsi Simpan ID Akses (Hanya menyimpan counter ID) ---
void saveAccessId(unsigned long id) {
  // Membaca jumlah entri saat ini
  int count = preferences.getUInt("log_count", 0);

  // Jika sudah mencapai batas maksimum, geser entri (hapus yang paling lama)
  if (count >= MAX_HISTORY_ENTRIES) {
    // Geser semua entri ke belakang satu posisi
    for (int i = 1; i < MAX_HISTORY_ENTRIES; i++) {
      String key = "log_id_" + String(i); // Gunakan key baru untuk ID akses
      unsigned long ts = preferences.getULong(key.c_str(), 0); // Ambil ID akses
      String new_key = "log_id_" + String(i - 1);
      preferences.putULong(new_key.c_str(), ts); // Simpan ID akses ke posisi baru
    }
    // Timpa entri terakhir dengan ID akses baru
    String last_key = "log_id_" + String(MAX_HISTORY_ENTRIES - 1);
    preferences.putULong(last_key.c_str(), id);
  } else {
    // Jika belum penuh, tambahkan di posisi akhir
    String key = "log_id_" + String(count);
    preferences.putULong(key.c_str(), id); // Simpan ID akses
    preferences.putUInt("log_count", count + 1);
  }
  Serial.println("ID Akses disimpan: " + String(id));
}

// --- Fungsi Ambil Riwayat ID (Mengembalikan Array ID) ---
String getAccessHistoryJSON() {
  DynamicJsonDocument doc(4096); // Sesuaikan ukuran jika riwayat lebih panjang
  JsonArray historyArray = doc.to<JsonArray>();

  int count = preferences.getUInt("log_count", 0);
  for (int i = 0; i < count; i++) {
    String key = "log_id_" + String(i); // Gunakan key untuk ID akses
    unsigned long id = preferences.getULong(key.c_str(), 0); // Ambil ID akses
    if (id > 0) { // Pastikan ID valid (tidak nol)
      historyArray.add(id); // Tambahkan ID langsung ke array
    }
  }

  String jsonString;
  serializeJson(doc, jsonString);
  return jsonString;
}

// --- Fungsi Hapus Riwayat ---
void clearAccessHistory() {
  preferences.clear(); // Hapus semua data di namespace "acbox_log"
  preferences.putUInt("log_count", 0); // Reset counter
  Serial.println("Riwayat akses di ESP32 telah dihapus.");
}

// --- Fungsi Setup WiFiManager ---
void setupWiFiManager(bool forceSetup) {
  WiFiManager wm;

  Serial.println("Memulai WiFiManager...");
  // wm.setDebugOutput(true); // Hidupkan jika perlu debug

  if (forceSetup) {
    Serial.println("Mode Setup Paksa: Mengabaikan kredensial lama dan langsung ke captive portal.");
    // Atur agar tidak mencoba koneksi otomatis
    wm.setBreakAfterConfig(true); // Hentikan setelah konfigurasi
    // Atau, atur agar *tidak* mencoba autoConnect, langsung ke portal
    // Cara lain: Gunakan wm.startConfigPortal() secara manual
    // Tapi, kombinasi setBreakAfterConfig dan autoConnect juga bisa bekerja
    // dengan menunggu timeout yang sangat cepat jika tidak ada koneksi sebelumnya.
    // wm.setConnectTimeout(1); // Coba koneksi hanya 1 detik, lalu ke portal
    // wm.setConfigPortalTimeout(180); // Atur timeout portal jika diperlukan

    // Pendekatan paling kuat: Gunakan startConfigPortal secara manual
    // Ini akan *langsung* memulai portal konfigurasi, mengabaikan koneksi otomatis.
    // wm.startConfigPortal("AC-Box_Setup"); // Ini akan blokir eksekusi sampai konfigurasi selesai
    // return; // Keluar dari fungsi jika menggunakan startConfigPortal

    // Pendekatan kombinasi: Gunakan autoConnect, tapi dengan setup yang memaksa portal
    // Karena setBreakAfterConfig diaktifkan, jika tidak ada koneksi baru yang dimasukkan,
    // atau jika koneksi lama gagal sangat cepat, portal harus muncul.
    // Namun, sepertinya ESP32 masih bisa "ingat" cukup untuk mencoba reconnect cepat.

    // Solusi terbaik: Gunakan startConfigPortal secara manual jika forceSetup
    // Kita akan gunakan pendekatan ini.
    Serial.println("Memulai captive portal secara manual...");
    if(wm.startConfigPortal("AC-Box_Setup")) { // Nama AP saat setup paksa
        Serial.println("Captive portal selesai. Terhubung ke: " + WiFi.SSID());
    } else {
        Serial.println("Gagal di captive portal atau timeout.");
        // Bisa di-reboot lagi jika gagal
        delay(3000);
        ESP.restart();
    }
  } else {
    // Mode normal: Coba autoConnect seperti biasa
    Serial.println("Mencoba terhubung ke jaringan Wi-Fi...");
    unsigned long startTime = millis();
    bool connectionResult = wm.autoConnect("AC-Box_Setup");
    unsigned long endTime = millis();
    unsigned long connectionTime = endTime - startTime;

    if (!connectionResult) {
        Serial.println("Gagal terhubung atau timeout konfigurasi dalam " + String(connectionTime) + " ms. Me-reboot...");
        delay(3000);
        ESP.restart();
    } else {
        Serial.println("Terhubung ke WiFi: " + WiFi.SSID() + " dalam " + String(connectionTime) + " ms.");
    }
  }
}

// --- Setup (Dieksekusi Sekali) ---
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  closeDoor();

  // Inisialisasi Preferences
  preferences.begin(PREFERENCES_NAMESPACE, false); // Gunakan namespace yang konsisten

  // Baca flag apakah perlu setup ulang
  bool needsSetup = preferences.getBool(PREFERENCES_DISCONNECT_FLAG, false);

  // Setup WiFi - Berikan parameter yang benar
  setupWiFiManager(needsSetup); // <-- Berikan nilai 'needsSetup' (true atau false)

  // Hapus flag setelah digunakan (jika ditemukan dan bernilai true)
  if (needsSetup) {
    preferences.putBool(PREFERENCES_DISCONNECT_FLAG, false);
  }
  // Baca counter ID dari preferences untuk persistensi (opsional, jika ingin ID terus meningkat setelah restart)
  accessIdCounter = preferences.getULong("access_id_counter", 0);
  Serial.println("Access ID Counter dimulai dari: " + String(accessIdCounter));

  // Setup mDNS
  if (MDNS.begin(DEVICE_NAME)) {
    Serial.println("mDNS aktif, nama perangkat: " + String(DEVICE_NAME));
  } else {
    Serial.println("Gagal memulai mDNS");
  }

  // Setup NTP Client
  timeClient.begin();
  timeClient.setTimeOffset(25200); // Offset untuk WIB (UTC+7)
  Serial.println("NTP Client dimulai.");

  // Setup Server Web
  // Ganti handler /buka untuk menangani kode enkripsi (menggunakan CBC)
  server.on("/buka", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Perintah 'buka' terenkripsi diterima.");

    if (!request->hasParam("code")) {
        Serial.println("Parameter 'code' hilang");
        request->send(400, "text/plain", "Parameter 'code' hilang");
        return;
    }

    String encodedCode = request->getParam("code")->value();
    Serial.println("Kode enkripsi (URL Encoded) diterima: " + encodedCode);

    // DECODE URL UNTUK BASE64
    String encryptedCode = urlDecodeBase64(encodedCode);
    Serial.println("Kode enkripsi (Base64) setelah URL decode: " + encryptedCode);

    // 1. Decode Base64
    size_t decodedLen;
    int ret = mbedtls_base64_decode(tempBuffer, sizeof(tempBuffer), &decodedLen, (const unsigned char*)encryptedCode.c_str(), encryptedCode.length());
    if( ret != 0 || decodedLen == 0 ) {
        Serial.println("Gagal decode base64 atau hasil kosong. Panjang string: " + String(encryptedCode.length()));
        Serial.println("String Base64: '" + encryptedCode + "'");
        request->send(400, "text/plain", "Kode enkripsi tidak valid (decode base64 gagal)");
        return;
    }
    Serial.println("Panjang data setelah decode: " + String(decodedLen));

    // 2. Dekripsi (CBC PKCS7)
    byte decryptedBuffer[decodedLen + 1]; // Buffer untuk hasil dekripsi
    size_t decryptedActualLength = 0;
    if (!decryptAES_CBC_PKCS7(tempBuffer, decodedLen, decryptedBuffer, &decryptedActualLength)) {
        Serial.println("Gagal mendekripsi AES CBC PKCS7");
        request->send(500, "text/plain", "Gagal mendekripsi kode");
        return;
    }

    String decryptedJson = String((char*)decryptedBuffer);
    Serial.println("Data terdekripsi: " + decryptedJson);

    // 3. Parse JSON
    DynamicJsonDocument doc(1024); // Sesuaikan ukuran
    DeserializationError error = deserializeJson(doc, decryptedJson);
    if (error) {
        Serial.println("Gagal parse JSON: " + String(error.c_str()));
        request->send(400, "text/plain", "Format data tidak valid");
        return;
    }

    String command = doc["command"];
    unsigned long receivedTimestamp = doc["timestamp"];
    unsigned long receivedNonce = doc["nonce"];

    // 4. Verifikasi
    if (command != "buka") {
        Serial.println("Perintah tidak valid: " + command);
        request->send(400, "text/plain", "Perintah tidak valid");
        return;
    }

    // Cek timestamp (misalnya, harus kurang dari 30 detik dari sekarang)
    unsigned long currentTime = time(nullptr);
    Serial.println("Timestamp esp: "+String(currentTime));
    // if (currentTime == 0) { // Cek jika NTP belum sinkron
    //     Serial.println("Waktu NTP belum sinkron, tidak bisa verifikasi timestamp.");
    //     // Untuk sementara, abaikan timestamp jika waktu belum sinkron
    //     // Di implementasi nyata, mungkin ingin menolak permintaan.
    // } else if (abs((long)(currentTime - receivedTimestamp)) > 600) { // 120 detik
    //     Serial.println("Timestamp terlalu lama: " + String(receivedTimestamp));
    //     request->send(400, "text/plain", "Kode kedaluwarsa");
    //     return;
    // }

    // Cek nonce (cek apakah sudah pernah digunakan)
    // (Implementasi menyimpan dan memeriksa nonce di Preferences)
    // Contoh sederhana (simpan nonce terakhir, tidak aman untuk nonce acak):
    // unsigned long lastNonce = preferences.getULong("last_nonce", 0);
    // if (receivedNonce <= lastNonce) {
    //     Serial.println("Nonce tidak valid: " + String(receivedNonce));
    //     request->send(400, "text/plain", "Nonce tidak valid (replay attack mungkin)");
    //     return;
    // }
    // preferences.putULong("last_nonce", receivedNonce);

    // 5. Jika semua verifikasi berhasil
    openDoor(); // Buka kunci
    accessIdCounter++; // Naikkan counter
    saveAccessId(accessIdCounter); // Simpan ID akses ke preferences
    preferences.putULong("access_id_counter", accessIdCounter); // Simpan counter ke preferences untuk persistensi

    Serial.println("Perintah 'buka' terverifikasi dan dieksekusi.");
    request->send(200, "text/plain", String(accessIdCounter).c_str()); // Kirim ID akses sebagai string
  });

  // Tambahkan endpoint untuk penutupan manual (opsional)
  server.on("/tutup", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Perintah 'tutup' diterima.");
    closeDoor(); // Tutup kunci
    request->send(200, "text/plain", "Pintu ditutup secara manual"); // Kirim respons
  });

  server.on("/riwayat", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Permintaan riwayat diterima.");
    String historyJSON = getAccessHistoryJSON();
    request->send(200, "application/json", historyJSON); // Kirim JSON riwayat ID
  });

  // Endpoint untuk menghapus riwayat di ESP32
  server.on("/hapus_riwayat", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Perintah 'hapus_riwayat' diterima.");
    request->send(200, "text/plain", "Riwayat di ESP32 telah dihapus"); // Kirim konfirmasi
    clearAccessHistory(); // Hapus riwayat di ESP32
  });

  // Server root page (opsional)
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "Selamat datang di AC-Box!");
  });
  // Di dalam setup(), tambahkan handler ini:
  server.on("/disconnect_wifi", HTTP_GET, [](AsyncWebServerRequest *request) {
    Serial.println("Perintah 'disconnect_wifi' diterima. Menghapus kredensial WiFi dan menandai untuk setup ulang...");

    // 1. Putuskan koneksi WiFi saat ini

    // 3. Kirim respons ke klien SEBELUM me-reboot
    request->send(200, "text/plain", "WiFi credentials dihapus dan setup ulang ditandai. ESP32 akan reboot dalam beberapa detik...");

    WiFi.disconnect(true); // Hapus kredensial dari NVS

    // 2. Setel flag di preferences bahwa setup ulang diperlukan
    preferences.putBool(PREFERENCES_DISCONNECT_FLAG, true); // Simpan flag
    // 4. Setelah mengirim respons, baru restart ESP32
    Serial.println("Kredensial WiFi dihapus dan flag setup ditandai. Me-reboot...");
    delay(2000); // Beri waktu lebih lama untuk mengirim respons sebelum reboot
    ESP.restart(); // Restart ESP32
  });
  server.begin();
  Serial.println("Server Web berjalan di " + WiFi.localIP().toString());
}

// --- Loop (Dieksekusi Berulang) ---
void loop() {
  // Update waktu NTP secara berkala (setiap 60 detik)
  if (millis() - lastNTPUpdate >= 60000) { // Setiap 60 detik
    timeClient.update();
    lastNTPUpdate = millis();
    Serial.println("Waktu NTP diperbarui: " + String(timeClient.getFormattedTime()));
  }

  // Cek apakah kunci sedang terbuka dan apakah waktunya sudah habis
  if (isDoorOpen) {
    if (millis() - doorOpenStartTime >= DOOR_OPEN_DURATION_MS) {
      closeDoor(); // Tutup kunci secara otomatis
      // Tidak perlu simpan ke riwayat di sini, karena pembukaan sudah dicatat saat /buka
    }
  }
  // ESP Async WebServer menangani permintaan secara asinkron
}