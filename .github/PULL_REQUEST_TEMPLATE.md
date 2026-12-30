## Ringkasan Perubahan
- ...

## Jenis Perubahan
- [ ] Fitur baru (`feat`)
- [ ] Perbaikan bug (`fix`)
- [ ] Refactor (`refactor`)
- [ ] Dokumentasi (`docs`)
- [ ] Build / CI / konfigurasi repo (`chore` / `ci`)

## Checklist Sebelum Merge
- [ ] Judul commit dan PR mengikuti format Conventional Commits (ASCII murni tanpa emoji)
- [ ] Tidak ada artefak yang seharusnya diabaikan `.gitignore` (`build/`, `kernel.bin`, `zervok.iso`, `disk.img`, `iso/boot/kernel.bin`, `*.o`, `.codegraph/`)
- [ ] Build bersih lulus tanpa warning baru (`make clean && make`)
- [ ] Skenario inti sudah diuji di QEMU (boot, serial COM1, dan fitur yang terdampak)
- [ ] Jika menyentuh source code, seluruh file tetap mematuhi batas `<= 300` baris (LOC)
- [ ] Dokumentasi terkait (`README.md`, `ARCHITECTURE.md`, `CHANGELOG.md`, `ROADMAP.md`) sudah diperbarui bila perilaku berubah

## Catatan Risiko / Hal yang Belum Diuji
- ...
