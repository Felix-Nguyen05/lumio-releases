# Lumio · bản phát hành

*English: [below](#english)*

Kho này chứa ROM, ứng dụng và dữ liệu cài sẵn **đã ký** của Lumio, bảng điều khiển nhà thông minh cho Home Assistant trên máy Sunmi V1s và Sunmi P1 (4G). Mã nguồn không công khai. Lumio là dự án độc lập, không liên kết với Sunmi.

Bản 1.0.0 cài bằng cáp với LumioFlasher. Cập nhật qua mạng ở kênh Ổn định chưa mở, cả ứng dụng lẫn hệ thống; Lumio sẽ mở sau khi thử đạt trên máy thật.

## Máy hỗ trợ

| Máy | Bản phát hành | Tình trạng |
|---|---|---|
| Sunmi V1s Ver 1 | [v1.0.0](../../releases/tag/v1.0.0) | 1.0.0, chưa nạp thử trên máy thật |
| Sunmi V1s Ver 2 | [v1.0.0](../../releases/tag/v1.0.0) | 1.0.0, bản thử trước khi phát hành đã chạy trên máy thật |
| Sunmi P1 (4G) Ver 1 | [v1.0.0-p1-e1](../../releases/tag/v1.0.0-p1-e1) | 1.0.0, bản thử trước khi phát hành đã chạy trên máy thật |
| Sunmi P1 (4G) Ver 2 | [v1.0.0-p1-h1](../../releases/tag/v1.0.0-p1-h1) | **Bản thử** 1.0.0, chưa nạp thử trên máy thật. Đọc ghi chú phát hành trước khi nạp |

## Cách cài

1. Đọc ghi chú phát hành của đúng đời máy ở bảng trên.
2. Tải [LumioFlasher](https://github.com/Felix-Nguyen05/lumio-flasher/releases/latest) bản mới nhất. Cần máy tính Windows.
3. Sao lưu máy bằng LumioFlasher và giữ lại bản sao lưu đó.
4. Nạp bằng cáp. Flasher tự nhận đời máy, tải đúng gói và kiểm chữ ký. **Nạp xóa hết dữ liệu và cài đặt trên máy.**

Tải tệp bằng tay thì so SHA-256 với `SHA256SUMS.txt` trong cùng bản phát hành. Không khớp thì xóa, đừng nạp.

Cần hỗ trợ: <https://felixnguyen.tech>

---

<a id="english"></a>

# Lumio releases

This repository holds the **signed** ROMs, apps and starting data of Lumio, a smart home panel for Home Assistant on the Sunmi V1s and Sunmi P1 (4G). The source code is private. Lumio is an independent project and is not affiliated with Sunmi.

Version 1.0.0 is installed by cable with LumioFlasher. Updates over the network on the Stable channel are not open yet, for the app or the system; Lumio will open them once they have passed testing on real devices.

## Supported devices

| Device | Release | Status |
|---|---|---|
| Sunmi V1s Ver 1 | [v1.0.0](../../releases/tag/v1.0.0) | 1.0.0, not installed on a real device yet |
| Sunmi V1s Ver 2 | [v1.0.0](../../releases/tag/v1.0.0) | 1.0.0, a pre-release test build has run on a real device |
| Sunmi P1 (4G) Ver 1 | [v1.0.0-p1-e1](../../releases/tag/v1.0.0-p1-e1) | 1.0.0, a pre-release test build has run on a real device |
| Sunmi P1 (4G) Ver 2 | [v1.0.0-p1-h1](../../releases/tag/v1.0.0-p1-h1) | **Test release** 1.0.0, not installed on a real device yet. Read the release notes before you install |

## How to install

1. Read the release notes for your device in the table above.
2. Download the latest [LumioFlasher](https://github.com/Felix-Nguyen05/lumio-flasher/releases/latest). You need a Windows PC.
3. Back up the device with LumioFlasher and keep that backup.
4. Install by cable. Flasher recognises the device, downloads the right package and checks its signature. **Installing erases all data and settings on the device.**

If you download the files yourself, compare their SHA-256 with `SHA256SUMS.txt` in the same release. If they differ, delete them and do not install.

Support: <https://felixnguyen.tech>
