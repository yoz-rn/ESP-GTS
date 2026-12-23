# Product Requirements Document (PRD)
# ESP Groundwater Telemetry Simulator

**Project:** Smart Groundwater Management System (SGMS)  
**Module:** ESP Groundwater Telemetry Simulator  
**Document Version:** 1.0  
**Status:** Baseline Draft  
**Target Platform:** ESP32-WROOM / ESP32 DevKit  
**Development Framework:** PlatformIO – ESP-IDF + Arduino Hybrid  
**Primary Language:** C++  
**Filesystem:** LittleFS  

---

# 1. Pendahuluan

## 1.1 Latar Belakang

Smart Groundwater Management System (SGMS) merupakan sistem pemantauan dan pengelolaan air tanah yang dirancang untuk mendukung kegiatan monitoring kondisi air tanah, sumur, akuifer, dan infrastruktur penyediaan air baku.

Dalam pengembangan SGMS, diperlukan sistem simulasi telemetry untuk mendukung pengembangan dan pengujian sisi backend serta frontend sebelum perangkat sensor dan jaringan monitoring sebenarnya tersedia.

ESP Groundwater Telemetry Simulator merupakan perangkat berbasis ESP32 yang bertugas menghasilkan data dummy dari berbagai parameter monitoring air tanah, mengelola jadwal pengiriman data, menyimpan telemetry ketika koneksi terputus, serta mengirimkan data ke backend melalui protokol komunikasi yang dapat dikonfigurasi.

Perangkat juga menyediakan web interface lokal yang dapat diakses melalui Wi-Fi Access Point ESP32 untuk konfigurasi, monitoring, dan pengelolaan simulator.

## 1.2 Tujuan Produk

Tujuan pengembangan perangkat ini adalah:

1. Menyediakan simulator telemetry berbasis ESP32 untuk kebutuhan pengembangan SGMS.
2. Menghasilkan data dummy dari berbagai parameter monitoring secara otomatis.
3. Memungkinkan pengguna mengatur parameter, kelompok parameter, dan interval pengambilan data.
4. Mendukung pengiriman telemetry melalui HTTP/REST dan MQTT.
5. Menyimpan telemetry secara persisten ketika koneksi internet atau backend tidak tersedia.
6. Mengirimkan kembali data yang belum terkirim setelah koneksi pulih.
7. Menyediakan API lokal agar frontend dapat mengambil konfigurasi, status perangkat, dan telemetry terbaru secara langsung dari ESP32.
8. Menyediakan arsitektur yang dapat dikembangkan untuk teknologi komunikasi lain pada fase berikutnya.

## 1.3 Ruang Lingkup

Produk difokuskan pada simulasi lapisan perangkat dan komunikasi jaringan, bukan simulasi hidrologi atau pemodelan hidrogeologi yang kompleks.

ESP32 bertindak sebagai perangkat telemetry virtual yang menghasilkan data seolah-olah berasal dari sensor monitoring lapangan.

---

# 2. Ruang Lingkup Pengembangan

## 2.1 Phase 1 – Implementasi Utama

Fitur yang wajib tersedia:

- Wi-Fi Access Point untuk konfigurasi lokal.
- Wi-Fi Station untuk koneksi ke jaringan uplink.
- Web interface lokal yang di-host oleh ESP32.
- REST API lokal.
- HTTP/REST client untuk pengiriman telemetry.
- MQTT client untuk publikasi telemetry.
- Pemilihan protokol pengiriman melalui web interface.
- Konfigurasi parameter simulasi.
- Konfigurasi kelompok parameter.
- Scheduler per parameter dan per kelompok.
- Dummy data generator.
- Mode data normal, trending, dan anomaly.
- Persistent telemetry queue menggunakan LittleFS.
- Retry dan mekanisme pengiriman ulang.
- Monitoring status perangkat dan jaringan.
- API key untuk API lokal.
- Pengelolaan kredensial uplink.
- Logging dan diagnostik perangkat.

## 2.2 Di Luar Ruang Lingkup Phase 1

Fitur berikut tidak wajib diimplementasikan pada fase pertama:

- Integrasi sensor fisik.
- Modul komunikasi LTE/4G.
- Modul komunikasi NB-IoT.
- Modul komunikasi LoRaWAN.
- Komunikasi satelit.
- Automatic failover antarjenis konektivitas.
- OTA firmware update.
- Broker MQTT yang berjalan di dalam ESP32.
- Penyimpanan histori telemetry jangka panjang.
- Algoritma prediksi atau pemodelan hidrogeologi.
- Integrasi langsung dengan perangkat sensor lapangan.

## 2.3 Arah Pengembangan Berikutnya

Arsitektur perangkat harus memungkinkan penambahan:

- Wi-Fi.
- Ethernet.
- LTE/4G.
- NB-IoT.
- LoRaWAN.
- Satellite communication.

Pemilihan konektivitas pada web interface tidak boleh membuat perangkat seolah-olah sudah memiliki dukungan hardware yang belum tersedia.

Untuk teknologi yang belum diimplementasikan, sistem harus menampilkan status seperti `NOT_IMPLEMENTED` atau `HARDWARE_NOT_AVAILABLE`.

Khusus LoRaWAN, arsitektur harus memperhitungkan bahwa komunikasi umumnya menggunakan LoRaWAN gateway dan network server. ESP32 tidak boleh diasumsikan dapat mengirim HTTP/MQTT secara langsung melalui radio LoRaWAN tanpa komponen perantara.

---

# 3. Spesifikasi Hardware dan Platform

## 3.1 Hardware

| Komponen | Spesifikasi |
|---|---|
| Microcontroller | ESP32 |
| Board | ESP32 DevKit |
| Modul | ESP32-WROOM |
| Flash fisik | 4 MiB |
| Konektivitas Phase 1 | Wi-Fi |
| Wi-Fi mode | AP + STA |
| Filesystem | LittleFS |

## 3.2 Software Development Environment

| Komponen | Konfigurasi |
|---|---|
| Build system | PlatformIO |
| Platform | espressif32 |
| Board | rymcu-esp32-devkitc |
| Framework | Arduino + ESP-IDF |
| Language | C++ |
| Web server | ESPAsyncWebServer |
| JSON | ArduinoJson |
| Filesystem | LittleFS |
| Serial monitor | 115200 baud |

Konfigurasi dasar PlatformIO:

```ini
[env:rymcu-esp32-devkitc]
platform = espressif32
board = rymcu-esp32-devkitc
framework = arduino, espidf

monitor_filters = log2file, esp32_exception_decoder
monitor_speed = 115200

board_build.partitions = partitions.csv
board_build.filesystem = littlefs

lib_deps =
    bblanchon/ArduinoJson @ ^7.4.3
    esp32async/ESPAsyncWebServer @ ^3.12.1
```

## 3.3 FreeRTOS Configuration

File `sdkconfig.defaults`:

```ini
CONFIG_FREERTOS_USE_TRACE_FACILITY=y
CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS=y
CONFIG_FREERTOS_VTASKLIST_INCLUDE_COREID=y
CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS=y

CONFIG_FREERTOS_HZ=1000
CONFIG_AUTOSTART_ARDUINO=y

CONFIG_ARDUINO_SELECTIVE_COMPILATION=y
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_ESPTOOLPY_FLASHSIZE="4MB"
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_ARDUINO_SELECTIVE_LITTLEFS=y
```

Konfigurasi ini digunakan untuk mendukung:

- Task monitoring.
- Runtime statistics.
- Task state inspection.
- Task CPU/core information.
- Diagnostik penggunaan resource.
- Arsitektur default arduino
- partisi custom dan konfigurasi flash 4 MB

Scheduler aplikasi harus berjalan di atas mekanisme FreeRTOS. Implementasi scheduler aplikasi tidak boleh menggantikan atau berkompetisi dengan scheduler bawaan FreeRTOS.

---

# 4. Flash Partition dan Storage Management

## 4.1 Kapasitas Flash

Kapasitas flash fisik telah diverifikasi menggunakan:

```cpp
ESP.getFlashChipSize();
```

Hasil:

```text
Flash size: 4194304 bytes
```

Dengan demikian, kapasitas flash perangkat ditetapkan sebesar 4 MiB.

## 4.2 Partition Table

Partition table yang digunakan:

```csv
# Name,     Type, SubType, Offset,   Size,      Flags
nvs,        data, nvs,     0x9000,   0x5000,
otadata,    data, ota,     0xE000,   0x2000,
app0,       app,  ota_0,   0x10000,  0x100000,
app1,       app,  ota_1,   0x110000, 0x100000,
spiffs,     data, spiffs,  0x210000, 0x1E0000,
coredump,   data, coredump,0x3F0000, 0x10000,
```

## 4.3 Alokasi Partisi

| Partisi | Ukuran | Keterangan |
|---|---:|---|
| NVS | 20 KiB | Konfigurasi kecil dan kredensial |
| OTA Data | 8 KiB | Metadata OTA |
| App 0 | 1 MiB | Firmware |
| App 1 | 1 MiB | Slot firmware alternatif |
| LittleFS | 1,875 MiB | File system |
| Core Dump | 64 KiB | Diagnostik crash |

Partition table menyediakan dua slot aplikasi untuk mendukung kemungkinan implementasi OTA di masa depan.

Fitur OTA tidak termasuk implementasi Phase 1.

## 4.4 Hasil Pengujian Kapasitas

Hasil build firmware (Kode sederhana untuk mengecek dan verifikasi ukuran kapasitas flash) saat ini:

```text
Flash: [===       ] 25.0%
(used 262425 bytes from 1048576 bytes)
```

Hasil verifikasi filesystem:

```text
Partition label : spiffs
Partition size  : 1966080 bytes (1.875 MiB)

Filesystem total : 1966080 bytes
Filesystem used  : 8192 bytes
Filesystem free  : 1957888 bytes
```

Label partisi `spiffs` digunakan pada partition table. Penggunaan label tersebut tidak berarti implementasi filesystem harus menggunakan SPIFFS. Firmware harus memastikan filesystem yang di-mount adalah LittleFS dan menggunakan partisi dengan label yang sesuai.

## 4.5 Alokasi Target LittleFS

Rencana alokasi awal:

| Penggunaan | Alokasi Target |
|---|---:|
| Web UI dan static assets | 384 KiB |
| Konfigurasi | 64 KiB |
| System logs | 128 KiB |
| Persistent telemetry queue | 512 KiB |
| Free space dan filesystem overhead | 832 KiB |
| **Total** | **1.920 KiB** |

Angka di atas merupakan anggaran perencanaan, bukan kapasitas yang dijamin dapat digunakan seluruhnya.

## 4.6 Storage Policy

Ketentuan penyimpanan:

1. NVS digunakan untuk konfigurasi kecil, status, dan kredensial.
2. LittleFS digunakan untuk static assets, konfigurasi berbasis file, log, dan telemetry queue.
3. Firmware tidak boleh melakukan format filesystem otomatis pada startup normal.
4. Proses recovery filesystem harus dilakukan secara eksplisit.
5. Telemetry queue harus menggunakan mekanisme penyimpanan yang mengurangi penulisan ulang file besar secara terus-menerus.
6. Implementasi queue disarankan menggunakan append-only journal atau segmented records.
7. Log sistem harus menggunakan mekanisme rotasi atau ring buffer.
8. ESP32 tidak digunakan untuk menyimpan histori telemetry jangka panjang.

---

# 5. Arsitektur Sistem

## 5.1 Gambaran Umum

Sistem dibagi menjadi lima lapisan utama:

1. User Interface Layer.
2. Device API Layer.
3. Application Layer.
4. Storage Layer.
5. Connectivity and Transport Layer.

Alur utama:

```text
+---------------------------------------+
|              WEB CLIENT               |
|                                       |
|       Browser / Local Dashboard       |
+-------------------+-------------------+
                    |
                    | Wi-Fi AP
                    |
+-------------------v-------------------+
|                 ESP32                 |
|                                       |
|  +---------------------------------+  |
|  |       Local Web Server          |  |
|  |       Static Web UI             |  |
|  +---------------------------------+  |
|                                       |
|  +---------------------------------+  |
|  |          Local API              |  |
|  | Config / Status / Telemetry     |  |
|  +---------------------------------+  |
|                                       |
|  +---------------------------------+  |
|  |       Application Layer         |  |
|  |                                 |  |
|  | Scheduler                       |  |
|  | Sensor Simulator                |  |
|  | Telemetry Manager               |  |
|  | Queue Manager                   |  |
|  | Network Manager                 |  |
|  +---------------------------------+  |
|                                       |
|  +---------------------------------+  |
|  |          Storage                |  |
|  | NVS / LittleFS / Queue          |  |
|  +---------------------------------+  |
|                                       |
|  +---------------------------------+  |
|  |      Transport Manager          |  |
|  |                                 |  |
|  | HTTP Transport                  |  |
|  | MQTT Transport                  |  |
|  +---------------------------------+  |
+-------------------+-------------------+
                    |
                    | Wi-Fi STA
                    |
+-------------------v-------------------+
|            SGMS BACKEND               |
|                                       |
|       HTTP API / MQTT Broker          |
+---------------------------------------+
```

## 5.2 Prinsip Arsitektur

Sistem harus memisahkan proses:

- Pembuatan data dummy.
- Penjadwalan pengambilan data.
- Pembentukan telemetry.
- Penyimpanan telemetry.
- Pengiriman telemetry.

Proses pembuatan data dummy tidak boleh bergantung langsung pada keberhasilan koneksi internet atau pengiriman ke backend.

Transport layer bertugas mengambil data dari queue dan mengirimkannya melalui adapter yang dipilih.

Dengan demikian, penggantian HTTP menjadi MQTT tidak memerlukan perubahan pada algoritma simulator.

---

# 6. Software Module Specification

## 6.1 NetworkManager

Bertanggung jawab atas manajemen konektivitas Wi-Fi.

Fungsi:

- Menjalankan Wi-Fi Access Point.
- Menjalankan Wi-Fi Station.
- Menyimpan dan membaca kredensial Wi-Fi.
- Menghubungkan ESP32 ke jaringan uplink.
- Memantau status koneksi.
- Melakukan reconnect.
- Menyediakan informasi IP address.
- Mempertahankan akses AP ketika koneksi STA gagal.

Wi-Fi AP digunakan untuk konfigurasi dan monitoring lokal.

Wi-Fi STA digunakan untuk koneksi menuju backend.

### Reconnection Policy

Implementasi saat ini memiliki rancangan:

| Parameter | Nilai |
|---|---:|
| Initial reconnect delay | 15 detik |
| Maximum reconnect delay | 300 detik |
| Maximum retry attempts | 5 |
| Backoff | Exponential |

Percobaan reconnect harus ditunda ketika terdapat client yang sedang menggunakan AP apabila diperlukan untuk menjaga kestabilan provisioning.

Setelah retry habis, sistem harus menampilkan status kegagalan dan tetap menyediakan mekanisme reconnect manual atau pemulihan yang terdefinisi.

## 6.2 ConfigurationManager

Mengelola seluruh konfigurasi perangkat.

Fungsi:

- Membaca konfigurasi.
- Menyimpan konfigurasi.
- Memvalidasi konfigurasi.
- Mengembalikan konfigurasi kepada API.
- Menyediakan default configuration.
- Mengelola versi konfigurasi.

Konfigurasi sensitif tidak boleh dikembalikan melalui endpoint GET.

## 6.3 SchedulerManager

Mengatur jadwal simulasi berdasarkan interval parameter dan kelompok parameter.

Scheduler harus mendukung:

- Interval per parameter.
- Interval per kelompok.
- Aktivasi dan deaktivasi parameter.
- Pengubahan interval saat runtime.
- Pengambilan data secara independen antarparameter.

### Interval Precedence

Ketentuan:

1. Jika parameter memiliki interval sendiri, gunakan interval parameter tersebut.
2. Jika parameter tidak memiliki interval sendiri, gunakan interval kelompok.
3. Jika kelompok tidak memiliki interval, gunakan default interval sistem.

Scheduler tidak boleh membuat proses blocking yang menghambat web server, network manager, atau task lain.

## 6.4 SensorSimulator

Menghasilkan data dummy untuk seluruh parameter yang diaktifkan.

Setiap parameter harus memiliki:

- ID.
- Nama.
- Unit.
- Kelompok.
- Minimum value.
- Maximum value.
- Interval.
- Status aktif.
- Mode simulasi.

### Dummy Data Modes

Sistem harus mendukung tiga mode:

**Normal**

Menghasilkan nilai yang berubah secara wajar di dalam rentang normal parameter.

**Trending**

Menghasilkan nilai dengan kecenderungan naik atau turun secara bertahap.

**Anomaly**

Menghasilkan nilai yang menyimpang dari rentang atau pola normal untuk keperluan pengujian sistem deteksi anomali.

Mode simulasi harus dapat dipilih secara independen untuk setiap parameter.

Implementasi harus memiliki batas nilai yang aman dan dapat dikonfigurasi. Mode anomaly boleh menghasilkan nilai di luar rentang normal apabila parameter tersebut mengizinkan perilaku tersebut.

## 6.5 TelemetryManager

Bertanggung jawab atas pembentukan telemetry record.

Fungsi:

- Mengambil hasil simulasi.
- Membuat telemetry message.
- Memberikan unique message ID.
- Memberikan sequence number.
- Menambahkan timestamp.
- Menambahkan informasi device.
- Menambahkan informasi kelompok parameter.
- Memasukkan telemetry ke queue.

## 6.6 QueueManager

Bertanggung jawab atas penyimpanan telemetry sebelum dikirim ke backend.

Ketentuan:

- Queue harus persistent.
- Data tidak boleh hilang ketika ESP32 restart.
- Setiap record harus mempunyai unique message ID.
- Queue harus mendukung pengiriman ulang.
- Queue harus memiliki batas kapasitas.
- Queue harus menyediakan status kapasitas dan jumlah record.
- Queue harus memiliki mekanisme pemulihan apabila proses penulisan atau pengiriman terganggu.

### Queue Overflow Policy

Kebijakan yang ditetapkan:

**Ketika queue penuh, sistem harus menghentikan penerimaan data baru ke queue.**

Sistem harus:

1. Mempertahankan seluruh data lama.
2. Tidak menghapus data lama secara otomatis.
3. Tidak menimpa record lama.
4. Mengaktifkan alarm `QUEUE_FULL`.
5. Menampilkan status queue pada web interface.
6. Melanjutkan penerimaan data setelah kapasitas kembali tersedia.

Kebijakan ini mengutamakan integritas data dibandingkan kontinuitas penerimaan data.

## 6.7 TransportManager

Mengelola proses pengiriman telemetry.

Fungsi:

- Memilih transport adapter aktif.
- Mengambil record dari queue.
- Menjalankan pengiriman.
- Memproses hasil pengiriman.
- Menentukan retry.
- Memperbarui status record.
- Mengelola interval pengiriman.

TransportManager harus menggunakan interface umum agar adapter dapat ditambahkan tanpa mengubah TelemetryManager atau SensorSimulator.

Interface konseptual:

```cpp
class ITransport {
public:
    virtual bool begin() = 0;
    virtual bool connect() = 0;
    virtual bool send(const TelemetryRecord& record) = 0;
    virtual bool isConnected() = 0;
    virtual void disconnect() = 0;
    virtual ~ITransport() = default;
};
```

Implementasi awal:

- `HttpTransport`
- `MqttTransport`

## 6.8 SystemMonitor

Mengelola informasi kondisi perangkat.

Data yang dipantau:

- Uptime.
- Free heap.
- Minimum free heap.
- Flash size.
- Filesystem total.
- Filesystem used.
- Filesystem free.
- Wi-Fi AP status.
- Wi-Fi STA status.
- RSSI.
- IP address.
- Queue size.
- Queue status.
- Active transport.
- Scheduler status.
- Task information.
- Error counters.

---

# 7. Telemetry Specification

## 7.1 Data Identity

Setiap telemetry record harus memiliki:

- `message_id`: identifier unik.
- `device_id`: identitas perangkat.
- `island_id`: identitas lokasi monitoring.
- `sequence`: nomor urut telemetry.
- `timestamp`: waktu pengambilan data.
- `time_valid`: validitas timestamp.
- `group`: kelompok parameter.
- `data_source`: sumber data.
- `parameters`: daftar parameter.

## 7.2 JSON Payload

Contoh struktur telemetry:

```json
{
  "message_id": "unique-message-id",
  "device_id": "ESP32-SGMS-001",
  "island_id": "ISLAND-001",
  "sequence": 125,
  "timestamp": null,
  "time_valid": false,
  "group": "groundwater",
  "data_source": "dummy",
  "parameters": [
    {
      "id": "water_level",
      "value": 12.45,
      "unit": "m",
      "timestamp": null,
      "time_valid": false,
      "quality": "good",
      "mode": "normal"
    }
  ]
}
```

Nilai timestamp di atas hanya contoh ketika waktu belum tersinkronisasi.

## 7.3 Timestamp Management

Sistem menggunakan Network Time Protocol (NTP).

Ketentuan:

1. ESP32 mencoba sinkronisasi waktu melalui NTP.
2. Sebelum sinkronisasi berhasil, timestamp harus dianggap tidak valid.
3. Record sebelum sinkronisasi harus memiliki `time_valid: false`.
4. Record lama tidak boleh diberi timestamp valid secara retroaktif.
5. Setelah NTP berhasil, record baru menggunakan timestamp ISO 8601.
6. Zona waktu dan format waktu harus konsisten dengan kontrak backend.

Contoh timestamp valid:

```text
2026-12-23T10:30:00Z
```

## 7.4 Sequence Number

Sequence number harus bertambah secara konsisten.

Sequence number digunakan untuk membantu backend mendeteksi:

- Record yang hilang.
- Record yang duplikat.
- Urutan telemetry.
- Proses pengiriman ulang.

Sequence number dan message ID harus tetap konsisten ketika record yang sama dikirim ulang.

## 7.5 Data Capture vs Upload Interval

Sistem harus memisahkan:

**Data Capture Interval**

Interval pembuatan data dummy berdasarkan konfigurasi scheduler.

**Upload Interval**

Interval pengiriman telemetry ke backend.

Keduanya tidak boleh saling mengunci.

Contoh:

- Water level dihasilkan setiap 10 detik.
- Temperature dihasilkan setiap 30 detik.
- Data dikirim ke backend setiap 60 detik.

Pengiriman dapat dilakukan secara batching apabila konfigurasi transport mendukungnya.

---

# 8. Connectivity dan Transport Specification

## 8.1 Connectivity Management

Phase 1 menggunakan Wi-Fi sebagai satu-satunya konektivitas fisik.

Mode:

| Mode | Fungsi |
|---|---|
| Wi-Fi AP | Konfigurasi lokal |
| Wi-Fi STA | Koneksi ke backend |

AP harus tetap tersedia apabila koneksi STA gagal, selama kondisi hardware dan implementasi AP+STA memungkinkan.

## 8.2 HTTP/REST Transport

ESP32 bertindak sebagai HTTP client.

Konfigurasi:

- Backend URL.
- HTTP method.
- Port.
- Request timeout.
- Authentication header.
- Upload interval.
- Batch size.

Default:

```text
Method: POST
Content-Type: application/json
```

Contoh request:

```http
POST /api/v1/telemetry HTTP/1.1
Content-Type: application/json
Authorization: Bearer <UPLINK_TOKEN>
```

Respons sukses harus ditentukan berdasarkan status HTTP dan kontrak backend.

Record hanya boleh ditandai terkirim setelah sistem menerima konfirmasi sukses yang sesuai dengan kontrak tersebut.

## 8.3 MQTT Transport

ESP32 bertindak sebagai MQTT client dan publisher.

ESP32 tidak menjalankan MQTT broker internal.

Konfigurasi:

- Broker host.
- Broker port.
- Username.
- Password.
- Client ID.
- Topic.
- QoS.
- Retain flag.
- Keep-alive.
- TLS settings.

Default yang direkomendasikan:

```text
QoS: 1
Retain: false
```

Contoh topic:

```text
sgms/telemetry/{device_id}
```

Payload menggunakan format telemetry JSON yang sama dengan HTTP.

## 8.4 Retry dan Delivery Guarantee

Sistem menggunakan mekanisme retry dengan exponential backoff.

HTTP retry dan MQTT QoS 1 dapat menghasilkan pengiriman duplikat.

Karena itu:

- Message ID harus dipertahankan ketika retry.
- Sequence number tidak boleh berubah ketika retry.
- Backend harus mendukung deduplikasi berdasarkan `message_id`.
- Queue record tidak boleh langsung dihapus hanya karena proses pengiriman dimulai.
- Record baru dianggap berhasil dikirim setelah memenuhi kriteria konfirmasi transport.

Sistem menargetkan mekanisme at-least-once delivery dengan deduplikasi di backend, bukan mengklaim exactly-once delivery.

## 8.5 Upload Batching

Upload interval harus dapat dikonfigurasi terpisah dari capture interval.

TransportManager dapat mengirim:

- Satu record setiap pengiriman.
- Sekumpulan record dalam satu batch.

Batas batch size dan format request harus mengikuti kontrak backend yang akan ditetapkan.

---

# 9. Local Web Interface

## 9.1 General Requirements

Web interface harus di-host langsung oleh ESP32 menggunakan LittleFS.

Pengguna dapat mengaksesnya melalui Wi-Fi AP ESP32.

Frontend menggunakan static assets dan berkomunikasi dengan ESP32 melalui REST API lokal.

## 9.2 Halaman Utama

### Dashboard

Menampilkan:

- Device ID.
- Device status.
- Wi-Fi AP status.
- Wi-Fi STA status.
- Uplink connection.
- Active transport.
- Simulator status.
- Active parameter count.
- Queue usage.
- Latest telemetry.
- System alerts.

### Network Configuration

Menampilkan:

- Wi-Fi AP information.
- Wi-Fi STA connection status.
- SSID uplink.
- IP address.
- Signal strength.
- Reconnect status.
- Credential provisioning.
- Manual reconnect.
- Forget credentials.

Password tidak boleh ditampilkan kembali setelah disimpan.

### Sensor Configuration

Pengguna dapat:

- Menambahkan parameter.
- Mengubah parameter.
- Mengaktifkan atau menonaktifkan parameter.
- Menentukan kelompok.
- Mengatur unit.
- Mengatur nilai minimum dan maksimum.
- Mengatur interval.
- Mengatur mode simulasi.

### Group Configuration

Pengguna dapat:

- Membuat kelompok parameter.
- Mengubah nama kelompok.
- Mengatur interval default kelompok.
- Mengaktifkan atau menonaktifkan kelompok.
- Melihat daftar parameter di dalam kelompok.

### Transport Configuration

Pengguna dapat memilih:

- HTTP/REST.
- MQTT.

Konfigurasi yang tersedia harus menyesuaikan transport yang dipilih.

### Queue Monitoring

Menampilkan:

- Total queue records.
- Queue storage usage.
- Queue capacity.
- Queue status.
- Pending records.
- Sending records.
- Failed attempts.
- Last successful upload.
- Queue full alarm.

### System Logs

Menampilkan:

- Informasi startup.
- Network events.
- Scheduler events.
- Simulation events.
- Transport events.
- Queue events.
- Error dan warning.

---

# 10. Local REST API Specification

API lokal digunakan oleh frontend dan perangkat lain yang terhubung ke jaringan lokal ESP32.

Semua endpoint yang memerlukan autentikasi harus menggunakan local API key.

## 10.1 System API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/system/status` | Status perangkat |
| GET | `/api/v1/system/info` | Informasi hardware dan firmware |

## 10.2 Configuration API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/config` | Membaca konfigurasi non-sensitif |
| PUT | `/api/v1/config` | Memperbarui konfigurasi |

Credential rahasia tidak boleh dikembalikan melalui GET.

## 10.3 Sensor API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/sensors` | Daftar parameter |
| POST | `/api/v1/sensors` | Menambahkan parameter |
| GET | `/api/v1/sensors/{id}` | Detail parameter |
| PUT | `/api/v1/sensors/{id}` | Memperbarui parameter |
| DELETE | `/api/v1/sensors/{id}` | Menghapus parameter |

## 10.4 Group API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/groups` | Daftar kelompok |
| POST | `/api/v1/groups` | Menambahkan kelompok |
| PUT | `/api/v1/groups/{id}` | Memperbarui kelompok |
| DELETE | `/api/v1/groups/{id}` | Menghapus kelompok |

## 10.5 Simulator API

| Method | Endpoint | Fungsi |
|---|---|---|
| POST | `/api/v1/simulator/start` | Menjalankan simulator |
| POST | `/api/v1/simulator/stop` | Menghentikan simulator |
| GET | `/api/v1/simulator/status` | Status simulator |

## 10.6 Telemetry API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/telemetry/latest` | Mengambil telemetry terbaru |
| GET | `/api/v1/telemetry/status` | Status telemetry |

Endpoint latest harus menyediakan hasil simulasi terbaru tanpa harus menunggu pengiriman ke backend.

## 10.7 Queue API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/queue/status` | Status queue |
| GET | `/api/v1/queue/stats` | Statistik queue |

Operasi penghapusan queue secara manual tidak termasuk fitur standar Phase 1.

## 10.8 Network API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/network/status` | Status konektivitas |
| POST | `/api/v1/network/wifi/provision` | Provisioning Wi-Fi |
| POST | `/api/v1/network/wifi/reconnect` | Reconnect |
| POST | `/api/v1/network/wifi/disconnect` | Disconnect |
| POST | `/api/v1/network/wifi/forget` | Menghapus kredensial |

## 10.9 Log API

| Method | Endpoint | Fungsi |
|---|---|---|
| GET | `/api/v1/logs` | Mengambil log sistem |

## 10.10 API Response Convention

Semua API harus menggunakan struktur respons yang konsisten.

Contoh sukses:

```json
{
  "success": true,
  "message": "Configuration updated",
  "data": {}
}
```

Contoh error:

```json
{
  "success": false,
  "message": "Invalid configuration",
  "error_code": "INVALID_CONFIG",
  "data": null
}
```

Status HTTP harus sesuai dengan hasil operasi, misalnya:

- `200 OK`
- `201 Created`
- `400 Bad Request`
- `401 Unauthorized`
- `404 Not Found`
- `409 Conflict`
- `500 Internal Server Error`
- `503 Service Unavailable`

---

# 11. Security Requirements

## 11.1 Local API Security

API lokal harus menggunakan API key.

Ketentuan:

- API key harus dikonfigurasi secara aman.
- Request yang tidak memiliki API key valid harus ditolak.
- API key tidak boleh ditampilkan di halaman web secara publik.
- API key tidak boleh ditulis ke log.
- Endpoint konfigurasi sensitif harus dilindungi.
- Endpoint GET tidak boleh mengembalikan password atau token.

## 11.2 Uplink Security

Kredensial uplink harus dipisahkan dari local API key.

Kredensial dapat meliputi:

- HTTP bearer token.
- MQTT username.
- MQTT password.
- TLS certificate atau CA configuration.

Penyimpanan kredensial menggunakan NVS atau mekanisme penyimpanan yang sesuai.

Tidak boleh diasumsikan bahwa penggunaan NVS secara otomatis mengenkripsi seluruh kredensial.

## 11.3 Transport Security

Arsitektur harus mendukung HTTPS dan MQTT over TLS.

Implementasi TLS harus diuji terhadap penggunaan RAM, flash, dan stabilitas koneksi ESP32.

## 11.4 Input Validation

Semua konfigurasi yang diterima dari API harus divalidasi.

Validasi mencakup:

- Format data.
- Rentang nilai.
- Interval minimum dan maksimum.
- Panjang string.
- Parameter ID.
- URL dan port.
- MQTT topic.
- Ukuran payload.
- Kapasitas storage.

---

# 12. Error Handling dan System State

Sistem harus memiliki status dan error code yang konsisten.

Contoh status:

| Status | Keterangan |
|---|---|
| `READY` | Sistem siap |
| `RUNNING` | Simulator aktif |
| `STOPPED` | Simulator berhenti |
| `WIFI_DISCONNECTED` | Wi-Fi STA terputus |
| `UPLINK_UNAVAILABLE` | Backend tidak dapat diakses |
| `QUEUE_FULL` | Queue penuh |
| `TIME_NOT_SYNCED` | Waktu belum tersinkronisasi |
| `TRANSPORT_ERROR` | Kesalahan pengiriman |
| `CONFIG_ERROR` | Konfigurasi tidak valid |
| `STORAGE_ERROR` | Kesalahan filesystem |
| `HARDWARE_NOT_AVAILABLE` | Hardware belum tersedia |
| `NOT_IMPLEMENTED` | Fitur belum diimplementasikan |

Setiap error harus memiliki:

- Error code.
- Deskripsi.
- Timestamp apabila tersedia.
- Severity.
- Modul sumber.
- Informasi diagnostik yang relevan.

---

# 13. Functional Requirements

| ID | Requirement | Prioritas |
|---|---|---|
| FR-001 | ESP32 harus menjalankan Wi-Fi AP | Must |
| FR-002 | ESP32 harus mendukung Wi-Fi STA | Must |
| FR-003 | Web UI harus di-host melalui LittleFS | Must |
| FR-004 | Sistem menyediakan local REST API | Must |
| FR-005 | Sistem mendukung konfigurasi parameter | Must |
| FR-006 | Sistem mendukung konfigurasi kelompok | Must |
| FR-007 | Sistem mendukung interval per parameter | Must |
| FR-008 | Sistem mendukung interval per kelompok | Must |
| FR-009 | Sistem menghasilkan dummy data otomatis | Must |
| FR-010 | Sistem mendukung mode normal, trending, anomaly | Must |
| FR-011 | Sistem mendukung HTTP/REST transport | Must |
| FR-012 | Sistem mendukung MQTT transport | Must |
| FR-013 | Pengguna dapat memilih transport | Must |
| FR-014 | Sistem menyediakan persistent queue | Must |
| FR-015 | Sistem mendukung retry dan backoff | Must |
| FR-016 | Sistem mempertahankan data ketika offline | Must |
| FR-017 | Sistem menggunakan NTP | Must |
| FR-018 | Sistem menandai timestamp invalid sebelum sinkronisasi | Must |
| FR-019 | Sistem menyediakan monitoring queue | Must |
| FR-020 | Sistem menyediakan monitoring perangkat | Must |
| FR-021 | Sistem menyediakan local API key | Must |
| FR-022 | Sistem memisahkan kredensial uplink | Must |
| FR-023 | Sistem menangani queue overflow tanpa menghapus data lama | Must |
| FR-024 | Sistem mendukung upload interval terpisah | Must |
| FR-025 | Sistem menyediakan logging | Must |
| FR-026 | Sistem menyediakan arsitektur adapter konektivitas | Should |
| FR-027 | Sistem mendukung OTA firmware | Out of Scope |

---

# 14. Non-Functional Requirements

## 14.1 Reliability

- Simulator tidak boleh berhenti hanya karena backend offline.
- Kegagalan transport tidak boleh menyebabkan hilangnya telemetry yang sudah tersimpan.
- Restart perangkat tidak boleh menghapus queue.
- Kegagalan filesystem harus terdeteksi dan dilaporkan.
- Kegagalan Wi-Fi STA tidak boleh secara otomatis mematikan akses konfigurasi AP.

## 14.2 Performance

- Web server harus tetap responsif ketika simulator berjalan.
- Proses pengiriman tidak boleh memblokir scheduler.
- Operasi filesystem harus dilakukan secara efisien.
- Penggunaan heap harus dipantau.
- Payload harus dibatasi agar tidak menyebabkan kehabisan RAM.

Target waktu respons API, interval minimum scheduler, dan batas penggunaan RAM perlu ditetapkan melalui pengujian perangkat.

## 14.3 Maintainability

- Setiap modul harus memiliki tanggung jawab yang jelas.
- Transport harus menggunakan interface.
- Model data harus dipisahkan dari business logic.
- API route harus dipisahkan berdasarkan domain.
- Konfigurasi harus memiliki mekanisme validasi dan versioning.

## 14.4 Scalability

- Sistem harus mendukung penambahan parameter tanpa perubahan besar pada arsitektur.
- Sistem harus mendukung penambahan kelompok parameter.
- Transport baru harus dapat ditambahkan melalui adapter.
- Konektivitas baru harus dapat diintegrasikan melalui ConnectivityManager.

## 14.5 Data Integrity

- Setiap telemetry record memiliki unique message ID.
- Sequence number harus konsisten.
- Data yang belum terkirim tidak boleh dihapus.
- Retry harus mempertahankan identitas record.
- Backend harus mendukung deduplikasi.

---

# 15. Proposed Source Code Structure

Struktur proyek yang direkomendasikan:

```text
project/
│
├── platformio.ini
├── partitions.csv
├── sdkconfig.defaults
│
├── include/
│   ├── AppConfig.h
│   ├── BuildConfig.h
│   └── Version.h
│
├── src/
│   ├── main.cpp
│   │
│   ├── app/
│   │   ├── Application.h
│   │   └── Application.cpp
│   │
│   ├── config/
│   │   ├── ConfigurationManager.h
│   │   └── ConfigurationManager.cpp
│   │
│   ├── network/
│   │   ├── NetworkManager.h
│   │   ├── NetworkManager.cpp
│   │   ├── ConnectivityManager.h
│   │   └── ConnectivityManager.cpp
│   │
│   ├── scheduler/
│   │   ├── SchedulerManager.h
│   │   └── SchedulerManager.cpp
│   │
│   ├── simulator/
│   │   ├── SensorSimulator.h
│   │   └── SensorSimulator.cpp
│   │
│   ├── telemetry/
│   │   ├── TelemetryManager.h
│   │   └── TelemetryManager.cpp
│   │
│   ├── queue/
│   │   ├── QueueManager.h
│   │   └── QueueManager.cpp
│   │
│   ├── transport/
│   │   ├── ITransport.h
│   │   ├── TransportManager.h
│   │   ├── TransportManager.cpp
│   │   ├── HttpTransport.h
│   │   ├── HttpTransport.cpp
│   │   ├── MqttTransport.h
│   │   └── MqttTransport.cpp
│   │
│   ├── system/
│   │   ├── SystemMonitor.h
│   │   └── SystemMonitor.cpp
│   │
│   ├── api/
│   │   ├── ApiServer.h
│   │   ├── ApiServer.cpp
│   │   └── routes/
│   │       ├── SystemRoutes.cpp
│   │       ├── ConfigRoutes.cpp
│   │       ├── SensorRoutes.cpp
│   │       ├── GroupRoutes.cpp
│   │       ├── NetworkRoutes.cpp
│   │       ├── TelemetryRoutes.cpp
│   │       ├── QueueRoutes.cpp
│   │       └── LogRoutes.cpp
│   │
│   ├── storage/
│   │   ├── StorageManager.h
│   │   └── StorageManager.cpp
│   │
│   ├── models/
│   │   ├── SensorParameter.h
│   │   ├── SensorGroup.h
│   │   ├── TelemetryRecord.h
│   │   ├── DeviceConfig.h
│   │   └── QueueRecord.h
│   │
│   └── utils/
│       ├── Logger.h
│       ├── Logger.cpp
│       ├── TimeManager.h
│       └── TimeManager.cpp
│
├── data/
│   └── webapp/
│       ├── index.html
│       ├── assets/
│       ├── css/
│       └── js/
│
└── test/
    ├── test_config/
    ├── test_scheduler/
    ├── test_simulator/
    ├── test_telemetry/
    └── test_queue/
```

Struktur tersebut merupakan rancangan modular. Implementasi aktual boleh menyesuaikan dependensi dan batasan framework selama tanggung jawab modul tetap terpisah.

---

# 16. Acceptance Criteria

## 16.1 Hardware dan Startup

- [ ] ESP32 berhasil melakukan boot.
- [ ] Flash terdeteksi sebesar 4 MiB.
- [ ] Partition table berhasil digunakan.
- [ ] LittleFS berhasil di-mount.
- [ ] Filesystem tidak diformat otomatis ketika startup normal.
- [ ] Web server berhasil dijalankan.

## 16.2 Wi-Fi

- [ ] AP ESP32 dapat diakses.
- [ ] Web UI dapat dibuka melalui AP.
- [ ] STA dapat terhubung ke jaringan uplink.
- [ ] Kredensial dapat disimpan.
- [ ] Reconnect berjalan ketika koneksi terputus.
- [ ] AP tetap tersedia ketika STA gagal.

## 16.3 Simulator

- [ ] Parameter dapat ditambahkan.
- [ ] Parameter dapat diaktifkan dan dinonaktifkan.
- [ ] Kelompok parameter dapat dibuat.
- [ ] Interval parameter dapat dikonfigurasi.
- [ ] Interval kelompok dapat dikonfigurasi.
- [ ] Mode normal menghasilkan data.
- [ ] Mode trending menghasilkan pola tren.
- [ ] Mode anomaly menghasilkan data anomali.
- [ ] Simulator dapat dihentikan dan dijalankan kembali.

## 16.4 Telemetry

- [ ] Payload JSON sesuai kontrak.
- [ ] Setiap record memiliki message ID.
- [ ] Sequence number konsisten.
- [ ] Timestamp valid setelah NTP sinkron.
- [ ] Timestamp invalid sebelum NTP sinkron.
- [ ] API lokal menampilkan telemetry terbaru.

## 16.5 Transport

- [ ] HTTP dapat mengirim telemetry.
- [ ] MQTT dapat mengirim telemetry.
- [ ] Transport dapat dipilih melalui web UI.
- [ ] Retry berjalan ketika pengiriman gagal.
- [ ] Upload interval terpisah dari capture interval.
- [ ] Record yang dikirim ulang mempertahankan message ID.

## 16.6 Persistent Queue

- [ ] Telemetry masuk ke persistent queue.
- [ ] Queue bertahan setelah restart.
- [ ] Data dikirim kembali setelah koneksi pulih.
- [ ] Queue penuh menghasilkan alarm `QUEUE_FULL`.
- [ ] Data lama tidak dihapus ketika queue penuh.
- [ ] Queue dapat menerima data kembali setelah kapasitas tersedia.

## 16.7 Security

- [ ] Local API membutuhkan API key.
- [ ] API key salah ditolak.
- [ ] Password Wi-Fi tidak dikembalikan melalui API.
- [ ] Uplink credentials tidak dikembalikan melalui API.
- [ ] Kredensial tidak ditulis ke log.
- [ ] Endpoint konfigurasi dilindungi.

---

# 17. Testing Strategy

Pengujian dilakukan secara bertahap.

## 17.1 Unit Testing

Pengujian masing-masing modul:

- ConfigurationManager.
- SchedulerManager.
- SensorSimulator.
- TelemetryManager.
- QueueManager.
- TimeManager.
- TransportManager.

## 17.2 Integration Testing

Pengujian integrasi:

- Scheduler dengan SensorSimulator.
- SensorSimulator dengan TelemetryManager.
- TelemetryManager dengan QueueManager.
- QueueManager dengan TransportManager.
- NetworkManager dengan TransportManager.
- API dengan ConfigurationManager.
- API dengan SystemMonitor.

## 17.3 Offline Testing

Skenario:

1. ESP32 terhubung ke Wi-Fi.
2. Simulator dijalankan.
3. Backend dibuat tidak tersedia.
4. Telemetry tetap dihasilkan.
5. Telemetry masuk ke queue.
6. ESP32 direstart.
7. Queue diperiksa kembali.
8. Backend dipulihkan.
9. Telemetry dikirim kembali.

Hasil yang diharapkan: record yang belum berhasil dikirim tetap tersedia setelah restart dan dapat dikirim kembali.

## 17.4 Queue Overflow Testing

Skenario:

1. Queue diisi hingga mendekati kapasitas maksimum.
2. Koneksi backend diputus.
3. Simulator tetap berjalan.
4. Queue mencapai kapasitas penuh.
5. Sistem mengaktifkan alarm `QUEUE_FULL`.
6. Data lama diperiksa.
7. Backend dipulihkan.
8. Queue mulai berkurang setelah data berhasil dikirim.

Hasil yang diharapkan: tidak ada record lama yang dihapus atau ditimpa secara otomatis.

## 17.5 Transport Testing

Pengujian dilakukan untuk:

- HTTP success.
- HTTP timeout.
- HTTP server error.
- MQTT connect.
- MQTT disconnect.
- MQTT publish.
- MQTT reconnect.
- Retry.
- Duplicate delivery.
- Backend deduplication.

## 17.6 Resource Testing

Pantau:

- Heap.
- Minimum free heap.
- Stack watermark.
- Filesystem usage.
- Queue growth.
- Task runtime.
- CPU usage.
- Restart dan crash counter.

---

# 18. Development Milestones

| Milestone | Ruang Lingkup | Output |
|---|---|---|
| M1 | Platform dan filesystem | ESP32 boot, partition, LittleFS |
| M2 | Network dan web server | AP, STA, static web UI |
| M3 | Local API | Endpoint konfigurasi dan monitoring |
| M4 | Configuration Manager | Penyimpanan dan validasi konfigurasi |
| M5 | Scheduler dan simulator | Dummy data multi-parameter |
| M6 | Telemetry Manager | Payload JSON dan timestamp |
| M7 | Persistent Queue | Penyimpanan offline |
| M8 | HTTP Transport | Pengiriman HTTP |
| M9 | MQTT Transport | Pengiriman MQTT |
| M10 | Monitoring dan security | Dashboard, API key, logging |
| M11 | Integration testing | Pengujian menyeluruh |

---

# 19. Open Decisions / TBD

Hal berikut masih membutuhkan keputusan atau spesifikasi tambahan sebelum implementasi final:

| ID | Topik | Status |
|---|---|---|
| TBD-01 | Daftar final parameter monitoring | Belum ditetapkan |
| TBD-02 | Daftar final kelompok parameter | Belum ditetapkan |
| TBD-03 | Default capture interval | Belum ditetapkan |
| TBD-04 | Minimum dan maksimum interval | Belum ditetapkan |
| TBD-05 | Detail algoritma normal/trending/anomaly per parameter | Belum ditetapkan |
| TBD-06 | Kontrak API backend | Belum ditetapkan |
| TBD-07 | Format batch telemetry | Belum ditetapkan |
| TBD-08 | HTTP authentication scheme | Perlu ditetapkan |
| TBD-09 | MQTT topic final | Perlu ditetapkan |
| TBD-10 | MQTT broker dan TLS configuration | Perlu ditetapkan |
| TBD-11 | Queue record format dan recovery mechanism | Perlu dirancang |
| TBD-12 | Batas ukuran payload | Perlu ditetapkan |
| TBD-13 | Local API key provisioning dan rotation | Perlu ditetapkan |
| TBD-14 | Timezone dan format timestamp final | Perlu ditetapkan |
| TBD-15 | OTA implementation | Di luar Phase 1 |
| TBD-16 | Dukungan LoRaWAN dan gateway integration | Fase berikutnya |

---

# 20. Final Technical Decisions

Keputusan yang sudah disepakati dan menjadi baseline pengembangan:

| No. | Keputusan | Status |
|---|---|---|
| 1 | ESP32-WROOM / ESP32 DevKit | Locked |
| 2 | Flash fisik 4 MiB | Locked |
| 3 | Wi-Fi sebagai konektivitas fisik Phase 1 | Locked |
| 4 | Wi-Fi AP untuk konfigurasi lokal | Locked |
| 5 | Wi-Fi STA untuk uplink | Locked |
| 6 | Scheduler per parameter dan kelompok | Locked |
| 7 | Offline telemetry persistence | Locked |
| 8 | Satu konektivitas aktif pada satu waktu | Locked |
| 9 | Local API dan external backend API | Locked |
| 10 | HTTP/REST dan MQTT | Locked |
| 11 | HTTP/MQTT dapat dipilih melalui web UI | Locked |
| 12 | Dummy mode normal, trending, anomaly | Locked |
| 13 | NTP untuk sinkronisasi waktu | Locked |
| 14 | Timestamp invalid sebelum sinkronisasi | Locked |
| 15 | Local API key dan uplink credentials terpisah | Locked |
| 16 | Queue overflow mempertahankan data lama | Locked |
| 17 | Queue penuh memunculkan `QUEUE_FULL` | Locked |
| 18 | Dual OTA partition | Locked |
| 19 | OTA firmware tidak termasuk Phase 1 | Locked |
| 20 | LittleFS 1,875 MiB | Locked |
| 21 | Target queue allocation 512 KiB | Baseline planning |

---

# 21. Definition of Done

ESP Groundwater Telemetry Simulator dapat dinyatakan selesai untuk Phase 1 apabila:

1. ESP32 dapat menjalankan seluruh layanan dasar secara stabil.
2. Pengguna dapat mengakses web interface melalui Wi-Fi AP.
3. Pengguna dapat mengatur parameter dan kelompok simulasi.
4. Simulator dapat menghasilkan data dummy sesuai konfigurasi.
5. Data dapat dibaca melalui local REST API.
6. Data dapat dikirim ke backend menggunakan HTTP atau MQTT.
7. Pengiriman dapat dilakukan ulang ketika koneksi pulih.
8. Data yang belum terkirim tetap tersimpan setelah restart.
9. Queue overflow ditangani sesuai kebijakan integritas data.
10. Status jaringan, simulator, telemetry, queue, dan sistem dapat dipantau.
11. API lokal memiliki mekanisme autentikasi.
12. Seluruh acceptance criteria Phase 1 telah diuji dan dipenuhi.

**End of Document**