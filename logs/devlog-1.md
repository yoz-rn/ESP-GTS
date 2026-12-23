Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. Shouldn't use AI for this devlog. 

# Source Code Structure

Firmware, Webapp, Credentials, and other configuration files

## Root

a `tree -L 1` command in the root project

```
.
├── CMakeLists.txt
├── components
├── data
├── dependencies.lock
├── docs
├── include
├── lib
├── logs
├── partitions.csv
├── platformio.ini
├── sdkconfig.defaults
├── sdkconfig.rymcu-esp32-devkitc
├── setup.sh
├── src
└── test
```

## Firmware

The `include` and `src` folder

```
include
├── AppConfig.h
├── README
└── secrets.h
src
├── api
│   ├── ApiAuth.cpp
│   ├── ApiAuth.h
│   ├── ApiServer.cpp
│   ├── ApiServer.h
│   └── routes
│       └── NetworkRoutes.cpp
├── app
│   ├── Application.cpp
│   └── Application.h
├── CMakeLists.txt
├── config
│   ├── ConfigurationManager.cpp
│   └── ConfigurationManager.h
├── main.cpp
├── models
│   ├── DeviceConfig.h
│   ├── SensorGroup.h
│   ├── SensorParameter.h
│   └── TelemetryRecord.h
├── network
│   ├── NetworkManager.cpp
│   └── NetworkManager.h
├── queue
│   ├── QueueManager.cpp
│   └── QueueManager.h
├── scheduler
│   ├── SchedulerManager.cpp
│   └── SchedulerManager.h
├── simulator
│   ├── SensorSimulator.cpp
│   └── SensorSimulator.h
├── storage
├── system
├── telemetry
│   ├── TelemetryManager.cpp
│   └── TelemetryManager.h
├── transport
│   ├── HttpTransport.cpp
│   ├── HttpTransport.h
│   ├── ITransport.h
│   ├── MqttTransport.cpp
│   ├── MqttTransport.h
│   ├── TransportManager.cpp
│   └── TransportManager.h
└── utils
    ├── Lock.h
    ├── ReconnectPolicy.h
    └── TimeManager.h
```

## WebApp

The `data` folder

```
data
└── webapp
    └── index.html
```

# Checklist

Task and Discussions

## 16.1 Hardware dan Startup

- [x] ESP32 berhasil melakukan boot.
- [x] Flash terdeteksi sebesar 4 MiB.
- [x] Partition table berhasil digunakan.
- [x] LittleFS berhasil di-mount.
- [x] Filesystem tidak diformat otomatis ketika startup normal.
- [x] Web server berhasil dijalankan.

## 16.2 Wi-Fi

- [x] AP ESP32 dapat diakses.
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
- [x] Mode normal menghasilkan data.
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

- [x] Telemetry masuk ke persistent queue.
- [x] Queue bertahan setelah restart.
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

# Troubleshoot, recommendations, mitigation, and additional setup

walawe