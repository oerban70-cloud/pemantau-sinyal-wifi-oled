# Pemantau Sinyal WiFi — ESP32 + OLED SSD1306

Sinyal WiFi di kamarmu cuma satu bar, padahal router di sebelah? Alat kecil
ini yang mengukurnya: ESP32 memindai semua jaringan WiFi di sekitar, mengambil
yang sinyalnya paling kuat, lalu menampilkan nama jaringannya (SSID), angka
RSSI dalam dBm, kualitas sinyal dalam persen, dan bar sinyal 0–4 di layar
OLED 128x64. Pindai diulang tiap 5 detik, jadi kamu bisa jalan keliling rumah
sambil melihat angkanya berubah — dan tahu persis di sudut mana WiFi-mu paling
kuat, dan di mana harus pindah router.

Video penjelasan (60 detik):
https://youtube.com/shorts/C60sY3YeO-A

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat, memindai jaringan WiFi |
| OLED SSD1306 128x64 I2C (0x3C) | Tampil SSID, RSSI dBm, kualitas %, bar sinyal |
| Adaptor USB 5V 2A | Catu daya |

## Wiring

| Dari | Ke |
|---|---|
| OLED VCC | ESP32 3V3 (bukan 5V) |
| OLED GND | GND |
| OLED SDA | ESP32 GPIO21 |
| OLED SCL | ESP32 GPIO22 |
| Adaptor USB 5V | ESP32 VIN |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

ESP32 bekerja dalam mode stasiun (`WIFI_STA`) tanpa tersambung ke jaringan
apa pun, lalu memanggil `WiFi.scanNetworks()` untuk memindai semua jaringan
di sekitar. Dari hasil pindai itu diambil satu jaringan dengan RSSI tertinggi
(makin dekat nol, makin kuat). Angkanya lalu diubah menjadi dua bentuk yang
lebih mudah dibaca:

```
kualitas (%) = 2 x (RSSI + 100), dibatasi 0-100
bar sinyal   = kualitas x 4 / 100  (0-4 bar)
```

Contoh angka: RSSI −50 dBm berarti kualitas 100% (4 bar, sangat kuat),
−70 dBm berarti 60% (2 bar, lemah), −90 dBm berarti 20% (hampir tak bisa
dipakai). OLED menampilkan SSID jaringan terkuat, angka RSSI, persen
kualitas, bar sinyal, label KUAT / BAGUS / LEMAH, serta jumlah jaringan
yang ditemukan dan nomor kanalnya. Data yang sama dikirim juga ke Serial
Monitor (115200 baud) untuk kalibrasi dan debug.

## Arti angka RSSI

| RSSI | Arti |
|---|---|
| −30 dBm | Sangat kuat (di sebelah router) |
| −50 dBm | Kuat (satu ruangan dengan router) |
| −60 dBm | Bagus (masih lancar buat streaming) |
| −70 dBm | Lemah (video mulai buffering) |
| −80 dBm | Sangat lemah (hampir tak bisa dipakai) |

## Konfigurasi di sketch

| Konstanta | Nilai bawaan | Arti |
|---|---|---|
| `PIN_SDA_OLED` | 21 | SDA bus I2C |
| `PIN_SCL_OLED` | 22 | SCL bus I2C |
| `ALAMAT_OLED` | 0x3C | Alamat I2C OLED SSD1306 |
| `PERIODE_PINDAI_MS` | 5000 | Pindai ulang tiap 5 detik |
| `RSSI_SANGAT_KUAT_DBM` | −50 | Di atas ini kualitas 100% |
| `RSSI_LEMAH_DBM` | −70 | Di bawah ini label LEMAH |
| `RSSI_MIN_DBM` | −100 | Di bawah ini kualitas 0% |
| `BAUD_SERIAL` | 115200 | Kecepatan Serial Monitor |

## Compile (terverifikasi)

- Board: ESP32 DevKit (esp32:esp32:esp32), ESP32 core 4.0.0, arduino-cli 1.6.0
- Sketch: 984.869 byte (75%) dari program storage; RAM 50.248 byte (15%)
- Library: Adafruit SSD1306 2.5.17, Adafruit GFX 1.13.0, Adafruit BusIO
  (tersedia di folder `libraries/` — ekstrak ke folder libraries Arduino)

## Catatan

- OLED SSD1306 dicatu 3V3 dari ESP32, jangan dari 5V.
- Kalau OLED tidak terdeteksi, periksa dulu wiring SDA/SCL dan alamat I2C
  (sebagian modul memakai 0x3D — ubah `ALAMAT_OLED` bila perlu).
- `WiFi.scanNetworks()` memakan waktu sekitar 2–3 detik; selama itu
  layar menampilkan hasil pindai sebelumnya.
