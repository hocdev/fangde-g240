# Fangde Desktop V5.0 G240 — International Edition (Kernel 6.1 LTS)

Build tự động tệp ISO **Fangde Desktop V5.0 (G240 - Found 4.0)** bản Quốc tế trên nền **Debian 11 (Bullseye)** kèm **Linux Kernel 6.1 LTS** (`bullseye-backports`) qua GitHub Actions.

## Thành phần
- `custom-debs/`: **74 gói `.deb` sạch** (81,0 MiB) trích xuất từ `NFSDesktop-5.0-G240-251209-amd64.ISO`, đã loại bỏ hoàn toàn các gói đặc thù nội địa Trung Quốc, hệ thống kích hoạt bản quyền và giữ nguyên đầy đủ cây phụ thuộc.
- `src/`: Mã nguồn phục dựng hoàn chỉnh 3 gói `found-desktop`, `found-desktop-common` (`4.0.5-m117+1nfs5`) và `found-control-center` (`3.38.5-m120+1nfs5`) đã loại bỏ hoàn toàn mã license D-Bus, ảnh watermark/unregistered và applet feedback nội địa, được biên dịch và đóng gói `.deb` trực tiếp trong container Debian 11 trước khi dựng ISO.
- `.github/workflows/build-iso.yml`: Workflow tự động dựng chroot Debian 11, cài **Kernel 6.1 LTS** + firmware (`bullseye-backports`), cài Found Desktop V5.0 G240 và đóng gói ISO xuất bản lên GitHub Releases.

## Đẩy lên Git remote mới
```bash
git remote add origin <URL_REPO_MOI_CUA_BAN>
git push -u origin main
```
