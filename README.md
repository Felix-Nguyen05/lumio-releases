# Lumio · bản phát hành

*English: [below](#english)*

Kho này chứa ROM, ứng dụng và dữ liệu cài sẵn **đã ký** của Lumio, bảng điều khiển nhà thông minh cho Home Assistant trên máy Sunmi V1s và Sunmi P1 (4G). Mã nguồn không công khai. Lumio là dự án độc lập, không liên kết với Sunmi.

Bản mới nhất là **1.2.0**. Cài lần đầu bằng cáp với LumioFlasher. Máy đang chạy Lumio từ 1.0.0 trở lên cập nhật được qua mạng: trên màn, vào Cài đặt, mục Cập nhật, bấm Kiểm tra.

Trang giới thiệu và hướng dẫn: **[lumio.felixnguyen.tech](https://lumio.felixnguyen.tech/)** · [Cài Lumio bằng LumioFlasher](https://lumio.felixnguyen.tech/lumioflasher/) · [Nối với Home Assistant](https://lumio.felixnguyen.tech/home-assistant/) · [Máy hỗ trợ và cách biết Ver 1, Ver 2](https://lumio.felixnguyen.tech/may-ho-tro/) · [Có gì mới](https://lumio.felixnguyen.tech/co-gi-moi/)

## Máy hỗ trợ

| Máy | Bản phát hành | Tình trạng |
|---|---|---|
| Sunmi V1s Ver 1 | [v1.2.0](../../releases/tag/v1.2.0) | Chính thức, mới thử trong máy ảo, chưa chạy trên máy thật |
| Sunmi V1s Ver 2 | [v1.2.0](../../releases/tag/v1.2.0) | Chính thức, đã chạy trên máy thật |
| Sunmi P1 (4G) Ver 1 | [v1.2.0-p1-e1](../../releases/tag/v1.2.0-p1-e1) | Chính thức, mới thử trong máy ảo. Bản dựng trước 1.0.0 đã chạy trên máy thật |
| Sunmi P1 (4G) Ver 2 | [v1.2.0-p1-h1](../../releases/tag/v1.2.0-p1-h1) | Chính thức, một máy thật đã lên bản này qua mạng, thời gian theo dõi còn ngắn |

## Cách cài

1. Đọc ghi chú phát hành của đúng đời máy ở bảng trên.
2. Tải [LumioFlasher](https://github.com/Felix-Nguyen05/lumio-flasher/releases/latest) bản mới nhất. Cần máy tính Windows.
3. Sao lưu máy bằng LumioFlasher và giữ lại bản sao lưu đó.
4. Nạp bằng cáp. Flasher tự nhận đời máy, tải đúng gói và kiểm chữ ký. **Nạp xóa hết dữ liệu và cài đặt trên máy.**

Tải tệp bằng tay thì so SHA-256 với `SHA256SUMS.txt` trong cùng bản phát hành. Không khớp thì xóa, đừng nạp.

Báo lỗi, góp ý: <https://felixnguyen.tech/gop-y-lumio/>

---

<a id="english"></a>

# Lumio releases

This repository holds the **signed** ROMs, apps and starting data of Lumio, a smart home panel for Home Assistant on the Sunmi V1s and Sunmi P1 (4G). The source code is private. Lumio is an independent project and is not affiliated with Sunmi.

The newest version is **1.2.0**. The first installation is by cable with LumioFlasher. A panel already on Lumio 1.0.0 or later can update over the network: on the panel, open Settings, then Update, and tap Check.

Website and guides: **[lumio.felixnguyen.tech](https://lumio.felixnguyen.tech/en/)** · [Install Lumio with LumioFlasher](https://lumio.felixnguyen.tech/en/lumioflasher/) · [Connect to Home Assistant](https://lumio.felixnguyen.tech/en/home-assistant/) · [Supported devices, Ver 1 or Ver 2](https://lumio.felixnguyen.tech/en/supported-devices/) · [What’s new](https://lumio.felixnguyen.tech/en/whats-new/)

## Supported devices

| Device | Release | Status |
|---|---|---|
| Sunmi V1s Ver 1 | [v1.2.0](../../releases/tag/v1.2.0) | Official, tested in a virtual machine only, not on a real device yet |
| Sunmi V1s Ver 2 | [v1.2.0](../../releases/tag/v1.2.0) | Official, has run on a real device |
| Sunmi P1 (4G) Ver 1 | [v1.2.0-p1-e1](../../releases/tag/v1.2.0-p1-e1) | Official, tested in a virtual machine only. A build made before 1.0.0 has run on a real device |
| Sunmi P1 (4G) Ver 2 | [v1.2.0-p1-h1](../../releases/tag/v1.2.0-p1-h1) | Official, one real device has updated to it over the network, observed for a short time |

## How to install

1. Read the release notes for your device in the table above.
2. Download the latest [LumioFlasher](https://github.com/Felix-Nguyen05/lumio-flasher/releases/latest). You need a Windows PC.
3. Back up the device with LumioFlasher and keep that backup.
4. Install by cable. Flasher recognises the device, downloads the right package and checks its signature. **Installing erases all data and settings on the device.**

If you download the files yourself, compare their SHA-256 with `SHA256SUMS.txt` in the same release. If they differ, delete them and do not install.

Report a problem: <https://felixnguyen.tech/en/lumio-feedback/>
