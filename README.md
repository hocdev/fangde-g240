# Fangde Desktop V5.0 G240 — International Edition (Kernel 6.1 LTS)

Build tự động tệp ISO **Fangde Desktop V5.0 (G240 - Found 4.0)** bản Quốc tế trên nền **Debian 11 (Bullseye)** kèm **Linux Kernel 6.1 LTS** (`bullseye-backports`) qua GitHub Actions.

## Thành phần
- `custom-debs/`: **77 gói `.deb` sạch** (87,4 MiB) trích xuất từ `NFSDesktop-5.0-G240-251209-amd64.ISO`, đã loại bỏ hoàn toàn các gói đặc thù nội địa Trung Quốc và giữ nguyên đầy đủ cây phụ thuộc.
- `.github/workflows/build-iso.yml`: Workflow tự động dựng chroot Debian 11, cài **Kernel 6.1 LTS** + firmware (`bullseye-backports`), cài Found Desktop V5.0 G240 và đóng gói ISO xuất bản lên GitHub Releases.

## Đẩy lên Git remote mới
```bash
git remote add origin <URL_REPO_MOI_CUA_BAN>
git push -u origin main
```
