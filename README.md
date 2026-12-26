# VOS Desktop 5.0 G240 — International Edition

Build tự động tệp ISO **VOS Desktop 5.0 (G240 - Found 4.0)** bản Quốc tế trên nền **Debian 13 (Trixie)** qua GitHub Actions.

## Thành phần
- `custom-debs/` chứa các gói Debian dựng sẵn cho VOS.
- `src/` chứa mã nguồn và cấu hình đóng gói. Chạy `bash src/build.sh custom-debs` trong môi trường build của dự án để tạo các gói VOS.
- Chạy `bash src/build.sh --list` để kiểm tra thứ tự build, thư mục nguồn và tên tệp `.deb` trước khi biên dịch.
- Các nhóm `src/found-desktop/`, `src/found-settings/`, `src/found-appearance/`, `src/mutter/` và `src/nemo/` chứa các gói con độc lập. Mỗi gói có `DEBIAN/control` riêng. Khi thêm gói, khai báo tên gói trong thứ tự build của `src/build.sh`. Quy trình tạo ISO đối chiếu tên, phiên bản và kiến trúc của từng gói trước khi tạo kho APT.
- `.github/workflows/build-iso.yml` dựng các gói, tạo kho APT cục bộ và đóng gói ISO VOS trên nền Debian 13.

## Kiểm tra nhận diện ISO trên VirtualBox cho Windows

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\check-virtualbox-iso.ps1 .\VOS-Desktop-5.0-G240-amd64.iso
```

VirtualBox có thể trả về `E_NOTIMPL` dù đã nhận diện được Linux. Script báo `Partial` khi có đủ tên bản phân phối, phiên bản và loại máy khách Linux 64-bit hợp lệ. Nếu thiếu thông tin hoặc không đọc được ISO, kiểm tra sẽ thất bại. Bước này chỉ đọc ISO, không cài hệ điều hành.

## Đẩy lên Git remote mới
```bash
git remote add origin <URL_REPO_MOI_CUA_BAN>
git push -u origin main
```
