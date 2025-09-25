# ESP32 RFID + Buzzer + LCD I2C (1602) Project

Proyek ini menggunakan **ESP32 Devkit** untuk membaca kartu **RFID RC522**, menampilkan hasil di **LCD 1602 I2C**, dan memberi notifikasi suara dengan **Buzzer**.  
Cocok untuk sistem presensi siswa/guru atau aplikasi akses sederhana.

---

## 📌 Fitur
- Membaca kartu RFID (RC522).
- Menampilkan status di LCD (Selamat datang, kartu terdaftar/tidak).
- Memberikan bunyi beep dari buzzer saat kartu dibaca.
- Koneksi database (opsional, di sisi backend PHP/CodeIgniter).

---

## ⚡ Koneksi Hardware

### 1. ESP32 ↔ RFID RC522
| RC522 Pin | ESP32 Pin |
|-----------|-----------|
| SDA       | GPIO 5    |
| SCK       | GPIO 18   |
| MOSI      | GPIO 23   |
| MISO      | GPIO 19   |
| RST       | GPIO 22   |
| 3.3V      | 3.3V      |
| GND       | GND       |

> **Catatan:** RC522 hanya bekerja dengan 3.3V. Jangan hubungkan ke 5V.

---

### 2. ESP32 ↔ LCD 1602 I2C
| LCD Pin | ESP32 Pin |
|---------|-----------|
| SDA     | GPIO 21   |
| SCL     | GPIO 22   |
| VCC     | 5V        |
| GND     | GND       |

> Library yang digunakan: `LiquidCrystal_I2C`

---

### 3. ESP32 ↔ Buzzer (Active Buzzer 5V)
| Buzzer Pin | ESP32 Pin |
|------------|-----------|
| VCC        | 5V        |
| GND        | GND       |
| Signal     | GPIO 4    |

> Gunakan **resistor** jika diperlukan untuk menghindari noise.

---

## 📂 Struktur Project
- `src/main.ino` → kode utama ESP32
- `backend/` → contoh script PHP (untuk validasi kartu siswa/guru)

---

## 🔧 Library yang Digunakan
Pastikan sudah menginstall library berikut di Arduino IDE / PlatformIO:
- `MFRC522` (untuk RFID)
- `LiquidCrystal_I2C` (untuk LCD I2C)
- `Wire.h` (built-in ESP32)
- `SPI.h` (built-in ESP32)

---

## 🚀 Cara Upload
1. Hubungkan ESP32 ke komputer dengan kabel USB.
2. Pilih board **ESP32 Dev Module** di Arduino IDE.
3. Pilih port serial yang sesuai.
4. Upload kode (`Ctrl + U`).
5. Jika gagal upload, tekan dan tahan tombol **BOOT** pada ESP32 saat proses flashing dimulai.

---

## 📖 Cara Kerja
1. Saat ESP32 menyala, LCD menampilkan pesan awal.
2. Tempelkan kartu RFID ke RC522.
3. ESP32 membaca UID kartu:
   - Jika **terdaftar di database**, LCD menampilkan nama dan buzzer berbunyi.
   - Jika **tidak terdaftar**, LCD menampilkan pesan error dan buzzer berbunyi panjang.

---

## 👨‍💻 Contoh Output di LCD
Selamat Datang
SMKN 1 Marga Sekampung

[RFID Terbaca]
Halo, Jihan


---

## 📝 Lisensi
MIT License – silakan digunakan, diubah, dan dikembangkan lebih lanjut.

---
