/*
  Pemantau Sinyal WiFi dengan ESP32 + OLED — ESP32
  =================================================
  Cara kerja:
  ESP32 memindai semua jaringan WiFi di sekitar (WiFi.scanNetworks),
  lalu mengambil jaringan dengan sinyal terkuat (RSSI tertinggi).
  Kekuatan sinyal itu ditampilkan di layar OLED SSD1306 128x64:
  nama jaringan (SSID), angka RSSI dalam dBm, kualitas sinyal dalam
  persen, dan bar sinyal 0-4. Pindai diulang tiap 5 detik, dan data
  yang sama dikirim juga ke Serial Monitor.

  Arti angka RSSI (dBm, makin dekat nol makin kuat):
    -30 dBm  : sangat kuat (di sebelah router)
    -50 dBm  : kuat (satu ruangan dengan router)
    -60 dBm  : bagus (masih lancar buat streaming)
    -70 dBm  : lemah (video mulai buffering)
    -80 dBm  : sangat lemah (hampir tak bisa dipakai)

  Rumus kualitas (dipakai banyak alat ukur WiFi):
    kualitas = 2 x (RSSI + 100), dibatasi 0-100 persen.
    Contoh: RSSI -50 dBm -> 100%, -70 dBm -> 60%, -90 dBm -> 20%.

  Video penjelasan (60 detik): https://youtube.com/shorts/C60sY3YeO-A
  Repo: https://github.com/oerban70-cloud/pemantau-sinyal-wifi-oled
*/

#include <Wire.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Konfigurasi pin ----------
const uint8_t PIN_SDA_OLED = 21;  // SDA bus I2C -> OLED SDA
const uint8_t PIN_SCL_OLED = 22;  // SCL bus I2C -> OLED SCL

// ---------- Konfigurasi OLED ----------
const uint8_t ALAMAT_OLED   = 0x3C;  // alamat I2C OLED SSD1306
const uint8_t LEBAR_OLED    = 128;   // piksel
const uint8_t TINGGI_OLED   = 64;    // piksel
const int8_t  PIN_RESET_OLED = -1;   // OLED tanpa pin reset terpisah

// ---------- Konfigurasi pindai ----------
const unsigned long PERIODE_PINDAI_MS = 5000;  // pindai ulang tiap 5 detik
const unsigned long BAUD_SERIAL       = 115200;

// ---------- Ambang RSSI (dBm) ----------
const int8_t RSSI_SANGAT_KUAT_DBM = -50;  // di atas ini: kualitas 100%
const int8_t RSSI_MIN_DBM         = -100; // di bawah ini: kualitas 0%
const int8_t RSSI_LEMAH_DBM       = -70;  // di bawah ini: sinyal lemah
const uint8_t KUALITAS_MAKS_PERSEN = 100;
const uint8_t JUMLAH_BAR_MAKS      = 4;   // bar sinyal 0-4

// ---------- Tata letak layar OLED (piksel) ----------
const uint8_t BARIS_JUDUL_Y   = 0;
const uint8_t BARIS_SSID_Y    = 10;
const uint8_t BARIS_RSSI_Y    = 22;
const uint8_t BARIS_BAR_Y     = 46;
const uint8_t BARIS_INFO_Y    = 56;
const uint8_t LEBAR_BAR       = 10;  // lebar tiap bar sinyal
const uint8_t JARAK_BAR       = 4;   // jarak antar bar sinyal
const uint8_t TINGGI_BAR_MIN  = 4;   // tinggi bar pertama
const uint8_t TINGGI_BAR_STEP = 4;   // tambah tinggi tiap bar berikut
const uint8_t MAKS_HURUF_SSID = 21;  // huruf yang muat di layar (ukuran 1)

// ---------- State ----------
String ssidTerkuat      = "";
int32_t rssiTerkuatDbm  = RSSI_MIN_DBM;
int32_t kanalTerkuat    = 0;
int jumlahJaringan      = 0;
unsigned long waktuPindaiTerakhirMs = 0;

Adafruit_SSD1306 oled(LEBAR_OLED, TINGGI_OLED, &Wire, PIN_RESET_OLED);

// Hitung kualitas sinyal 0-100% dari RSSI (dBm).
// Rumus: kualitas = 2 x (RSSI + 100), dibatasi 0-100.
uint8_t hitungKualitasPersen(int32_t rssiDbm) {
  if (rssiDbm >= RSSI_SANGAT_KUAT_DBM) {
    return KUALITAS_MAKS_PERSEN;
  }
  if (rssiDbm <= RSSI_MIN_DBM) {
    return 0;
  }
  return (uint8_t)(2 * (rssiDbm - RSSI_MIN_DBM));
}

// Ubah kualitas persen menjadi jumlah bar sinyal 0-4.
uint8_t jumlahBarSinyal(uint8_t kualitasPersen) {
  return (uint8_t)(kualitasPersen * JUMLAH_BAR_MAKS
                   / KUALITAS_MAKS_PERSEN);
}

// Pindai semua jaringan WiFi, simpan yang sinyalnya terkuat.
// Mengembalikan true bila ada minimal satu jaringan ditemukan.
bool pindaiJaringanTerkuat() {
  jumlahJaringan = WiFi.scanNetworks(false);
  if (jumlahJaringan <= 0) {
    return false;
  }
  int32_t rssiTerbaik = RSSI_MIN_DBM - 1;
  int indeksTerbaik = 0;
  for (int i = 0; i < jumlahJaringan; i++) {
    int32_t rssi = WiFi.RSSI(i);
    if (rssi > rssiTerbaik) {
      rssiTerbaik = rssi;
      indeksTerbaik = i;
    }
  }
  ssidTerkuat = WiFi.SSID(indeksTerbaik);
  rssiTerkuatDbm = rssiTerbaik;
  kanalTerkuat = WiFi.channel(indeksTerbaik);
  return true;
}

// Tampilkan jaringan terkuat di OLED: SSID, RSSI, persen, bar sinyal.
void tampilkanOled(bool jaringanDitemukan) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, BARIS_JUDUL_Y);
  oled.print("WiFi terkuat:");

  if (!jaringanDitemukan) {
    oled.setCursor(0, BARIS_SSID_Y);
    oled.print("Tidak ada jaringan");
    oled.setCursor(0, BARIS_RSSI_Y);
    oled.print("Pindah lebih dekat");
    oled.setCursor(0, BARIS_INFO_Y);
    oled.print("ke router, coba lagi");
    oled.display();
    return;
  }

  // SSID dipotong supaya muat satu baris (21 huruf).
  String ssidTampil = ssidTerkuat;
  if (ssidTampil.length() > MAKS_HURUF_SSID) {
    ssidTampil = ssidTampil.substring(0, MAKS_HURUF_SSID);
  }
  oled.setCursor(0, BARIS_SSID_Y);
  oled.print(ssidTampil);

  // Angka RSSI besar (ukuran 2) + persen kualitas.
  uint8_t kualitas = hitungKualitasPersen(rssiTerkuatDbm);
  oled.setTextSize(2);
  oled.setCursor(0, BARIS_RSSI_Y);
  oled.print(rssiTerkuatDbm);
  oled.print(" dBm");
  oled.setTextSize(1);
  oled.setCursor(96, BARIS_RSSI_Y + 4);
  oled.print(kualitas);
  oled.print("%");

  // Bar sinyal 0-4 di kiri bawah, label di kanan.
  uint8_t jumlahBar = jumlahBarSinyal(kualitas);
  for (uint8_t i = 0; i < JUMLAH_BAR_MAKS; i++) {
    uint8_t x = i * (LEBAR_BAR + JARAK_BAR);
    uint8_t tinggi = TINGGI_BAR_MIN + i * TINGGI_BAR_STEP;
    uint8_t y = BARIS_BAR_Y + (TINGGI_BAR_MIN
              + (JUMLAH_BAR_MAKS - 1) * TINGGI_BAR_STEP) - tinggi;
    if (i < jumlahBar) {
      oled.fillRect(x, y, LEBAR_BAR, tinggi, SSD1306_WHITE);
    } else {
      oled.drawRect(x, y, LEBAR_BAR, tinggi, SSD1306_WHITE);
    }
  }
  oled.setCursor(62, BARIS_BAR_Y + 4);
  if (rssiTerkuatDbm <= RSSI_LEMAH_DBM) {
    oled.print("LEMAH");
  } else if (rssiTerkuatDbm >= RSSI_SANGAT_KUAT_DBM) {
    oled.print("KUAT");
  } else {
    oled.print("BAGUS");
  }

  // Baris info: jumlah jaringan + kanal.
  oled.setCursor(0, BARIS_INFO_Y);
  oled.print(jumlahJaringan);
  oled.print(" jaringan  Ch ");
  oled.print(kanalTerkuat);
  oled.display();
}

// Kirim data yang sama ke Serial Monitor (untuk kalibrasi & debug).
void tampilkanSerial(bool jaringanDitemukan) {
  if (!jaringanDitemukan) {
    Serial.println("Tidak ada jaringan WiFi ditemukan.");
    return;
  }
  Serial.print("Terkuat: ");
  Serial.print(ssidTerkuat);
  Serial.print(" | RSSI: ");
  Serial.print(rssiTerkuatDbm);
  Serial.print(" dBm | Kualitas: ");
  Serial.print(hitungKualitasPersen(rssiTerkuatDbm));
  Serial.print("% | Kanal: ");
  Serial.print(kanalTerkuat);
  Serial.print(" | Jaringan: ");
  Serial.println(jumlahJaringan);
}

void setup() {
  Serial.begin(BAUD_SERIAL);
  Serial.println("Pemantau Sinyal WiFi - ESP32 + OLED");

  // Mode stasiun saja, jangan tersambung ke jaringan apa pun.
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);

  Wire.begin(PIN_SDA_OLED, PIN_SCL_OLED);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("OLED tidak ditemukan! Periksa wiring I2C.");
    while (true) {
      delay(1000);
    }
  }
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print("Pemantau WiFi");
  oled.setCursor(0, 12);
  oled.print("ESP32 + OLED");
  oled.setCursor(0, 24);
  oled.print("Memindai...");
  oled.display();

  // Pindai pertama langsung, supaya layar tidak kosong.
  bool ditemukan = pindaiJaringanTerkuat();
  tampilkanOled(ditemukan);
  tampilkanSerial(ditemukan);
  waktuPindaiTerakhirMs = millis();
}

void loop() {
  unsigned long sekarang = millis();
  if (sekarang - waktuPindaiTerakhirMs >= PERIODE_PINDAI_MS) {
    bool ditemukan = pindaiJaringanTerkuat();
    tampilkanOled(ditemukan);
    tampilkanSerial(ditemukan);
    waktuPindaiTerakhirMs = sekarang;
  }
}
