# Lumio Module: phần mềm ESP32

*English: [below](#english)*

Mã nguồn đầy đủ của phần mềm ESP32 0.2.1 đi kèm Lumio, theo giấy phép [GNU GPL phiên bản 3](LICENSE). Phần mềm này dùng [ESPHome](https://github.com/esphome/esphome/tree/2026.12.3), phần C++ của ESPHome cũng theo GPLv3. App Lumio và ROM là phần mềm riêng, không nằm ở đây.

ESP32 nối với Lumio bằng bốn dây 5V, GND, TX, RX. Phần mềm không có Wi-Fi và không chứa mật khẩu. Tính năng đang ở trạng thái "Sắp có": năm bản dưới đây chưa chạy trên bo thật, đừng hàn vào máy theo tệp này.

| Tệp | Bo |
|---|---|
| `esphome/c3.yaml` | ESP32-C3 Super Mini |
| `esphome/c6.yaml` | ESP32-C6 Super Mini |
| `esphome/s3mini.yaml` | ESP32-S3 Super Mini |
| `esphome/s3.yaml` | ESP32-S3 DevKitC-1 |
| `esphome/esp32.yaml` | ESP32 DevKit |

## Tự dựng

Cần Python 3.12 tới 3.15. ESPHome tự tải [ESP-IDF v6.1.1](https://github.com/espressif/esp-idf/tree/v6.1.1).

```
pip install esphome==2026.12.3
esphome compile esphome/c3.yaml
```

Kết quả nằm ở `esphome/.esphome/build/lumio-c3/build/`. Muốn nạp bản tự sửa: tháo ESP32 khỏi Lumio, cắm USB, chạy `esphome upload esphome/c3.yaml`. Đừng cắm USB khi ESP32 đang lấy 5 V từ Lumio.

`ANH.txt` ghi SHA-256 của năm tệp đi kèm Lumio. Bản tự dựng khác mã SHA vì trong đó có giờ dựng. Lời ghi trong mã có nhắc vài tài liệu của dự án Lumio, các tài liệu đó không cần để dựng và không nằm ở đây.

<a id="english"></a>

# Lumio Module: ESP32 firmware

Complete source of the ESP32 firmware 0.2.1 that ships inside Lumio, under the [GNU GPL version 3](LICENSE). It is built on [ESPHome](https://github.com/esphome/esphome/tree/2026.12.3), whose C++ code is GPLv3 as well. The Lumio app and ROM are separate, proprietary programs and are not included.

The ESP32 talks to Lumio over four wires: 5V, GND, TX, RX. The firmware has no Wi-Fi and holds no passwords. The feature is still marked "Soon": none of the five builds has run on a real board yet, so do not solder anything based on these files.

To build it you need Python 3.12 to 3.15. ESPHome downloads [ESP-IDF v6.1.1](https://github.com/espressif/esp-idf/tree/v6.1.1) by itself.

```
pip install esphome==2026.12.3
esphome compile esphome/c3.yaml
```

The result is in `esphome/.esphome/build/lumio-c3/build/`. To install your own version, disconnect the ESP32 from Lumio, plug in USB and run `esphome upload esphome/c3.yaml`. Never connect USB while the ESP32 takes its 5 V from Lumio.

`ANH.txt` lists the SHA-256 of the five files that ship with Lumio. Your own build will differ, because the build time is part of it. Comments in the code mention a few Lumio project documents; they are not needed to build and are not included.
