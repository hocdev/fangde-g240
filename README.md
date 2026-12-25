# VOS Desktop 5.0 G240 — International Edition

Build tự động tệp ISO **VOS Desktop 5.0 (G240 - Found 4.0)** bản Quốc tế trên nền **Debian 13 (Trixie)** qua GitHub Actions.

## Thành phần
- `custom-debs/` chứa các gói Debian dựng sẵn cho VOS.
- `src/` chứa mã nguồn và cấu hình đóng gói. Chạy `bash src/build.sh custom-debs` trong môi trường build của dự án để tạo các gói VOS.
- `.github/workflows/build-iso.yml` dựng các gói, tạo kho APT cục bộ và đóng gói ISO VOS trên nền Debian 13.

## Đẩy lên Git remote mới
```bash
git remote add origin <URL_REPO_MOI_CUA_BAN>
git push -u origin main
```
