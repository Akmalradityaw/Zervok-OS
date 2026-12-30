# Roadmap Pengembangan Zervok OS (`v0.1.0` -> `v1.0.0` -> `v2.0.0+`)

Dokumen ini memetakan pencapaian **`v0.1.0` sampai `v1.0.0` (`[Done]`)** serta rencana pengembangan lanjutan **Zervok OS** (ekosistem **Hexaverse Technology**) menuju **`v2.0.0` (GUI Desktop & Window Manager)** dan ekosistem berikutnya. Seluruh prasyarat teknis mengacu langsung pada hasil audit kode aktual.

---

## Milestone Selesai (`v0.1.0` - `v1.0.0`)

| Versi | Status | Ringkasan |
| :--- | :---: | :--- |
| `v0.1.0` - `v0.3.0` | `[Done]` | Bootloader GRUB Multiboot v1, VGA `80x25`, GDT/IDT/PIC, `IRQ0`/`IRQ1`, heap allocator 1 MB |
| `v0.4.0` - `v0.6.0` | `[Done]` | Paging 16 MB, preemptive multitasking, Ring 3 + TSS + `int 0x80`, Serial `COM1`, ATA PIO, DiskFS v1 |
| `v0.7.0` - `v0.9.0` | `[Done]` | Flat binary loader, syscall interaktif & file, hardening + `FS_FLAG_SYSTEM`, `#PF` + `CS` check, PIT 100 Hz, `IRQ4` serial RX, 4-slot user PD pool, DiskFS v3 Mini-FAT, edit baris tengah + `Tab`, `QRX1` + `SYS_GETARGS` |
| **`v1.0.0`** | `[Done]` | **Initial Public Release:** `calc.bin` (`QRX1`), **Serial Shell / Virtual Console (`IRQ4`)**, refactor modul `src/kernel/` (`<= 300` LOC, `0 [ERR]`), `assets/logo.svg`, dokumentasi & tata kelola repo, serta workflow GitHub Release |

---

## Ringkasan Audit Prasyarat Teknis (`v1.0.0`)

| File | Kondisi Aktual di Kode | Implikasi untuk Roadmap |
| :--- | :--- | :--- |
| `src/boot/boot.asm` | Header Multiboot v1 memakai `flags = 0x00` (tanpa bit video `0x04`) dan tidak meneruskan `eax`/`ebx` ke `kernel_main()`. | Wajib ditambah flag `0x04`, field video header, serta `push ebx; push eax` sebelum `call kernel_main` untuk #1 (Framebuffer). |
| `iso/boot/grub/grub.cfg` | Hanya berisi `multiboot /boot/kernel.bin` dan `boot` (tanpa `gfxmode`/`gfxpayload` atau modul video). | Perlu konfigurasi video GRUB agar bootloader menyerahkan *linear framebuffer* sesuai target resolusi. |
| `src/kernel/paging.c` | `NUM_TABLES = 4` (16 MB *identity map*, indeks PD `0..3`); indeks `4..1023` *not present*. Belum ada helper pemetaan MMIO/dinamis. | Alamat fisik LFB (biasanya di atas 16 MB, mis. `0xFD000000`) akan memicu `#PF` jika belum dipetakan lewat `paging_map_mmio()`. |
| `src/kernel/tables.c` | `pic_remap()` mengaktifkan `IRQ0`, `IRQ1`, `IRQ4` di Master PIC (`0x21`); Slave PIC (`0xA1`) seluruhnya dimask `0xFF`. `exception_handler()` sudah cek `CS`, tapi panic Ring 0 belum mencetak dump register umum. | Untuk #2 (Mouse `IRQ12`), wajib unmask `IRQ2` (cascade) di Master PIC + `IRQ12` di Slave PIC, tambah gate IDT `44`, dan kirim EOI ke Slave lalu Master. |
| `src/kernel/fs_fat.c` | `DiskFS v3` Mini-FAT (`FS_MAGIC 0x4D594F53`, `512` blok) belum punya field direktori/parent dan penulisan belum atomik (komentar `shortcut:` di `fs_fat.c`). | Naik ke `DiskFS v4` (#7) membutuhkan format ulang atau migrasi metadata `fs_disk_meta`. |
| `src/kernel/shell_input.c` | Serial Shell `IRQ4` (#8) sudah `[Done]` di `v1.0.0`, namun input program Ring 3 (`SYS_GETCHAR`/`SYS_TRY_GETCHAR`) masih keyboard-only. | Dapat ditingkatkan saat memperluas syscall input di `v1.1.0+`. |

---

## Diagram Ketergantungan (`v1.0.0` -> `v2.0.0+`)

```mermaid
flowchart LR
    V1["v1.0.0: CLI, Serial Shell & QRX1"] --> P10["#10 Panic Dump & CI QEMU (v1.1.0)"]
    V1 --> P9["#9 CMOS RTC Clock (v1.1.0)"]

    P10 --> P1["#1 Linear Framebuffer (v1.2.0)"]
    V1 --> P2["#2 PS/2 Mouse IRQ12 (v1.2.0)"]

    P1 --> P3["#3 Window Manager & Desktop (v2.0.0)"]
    P2 --> P3
    P9 --> P3
    P3 --> P4["#4 Syscall Grafis & IPC (v2.0.0)"]

    V1 --> P5["#5 Relokasi QRX1 & Background Exec (v2.1.0+)"]
    V1 --> P6["#6 argc/argv & Ctrl+C IRQ0 (v2.1.0+)"]
    V1 --> P7["#7 DiskFS v4 Journal & Subdir (v2.1.0+)"]
    P7 --> P3
```

---

## Tabel Prioritas

| # | Rencana | Status / Target | Dampak | Kompleksitas | Estimasi Tahap |
| :---: | :--- | :--- | :---: | :---: | :--- |
| **8** | Serial Shell / Virtual Console (`IRQ4`) | `[Done]` (`v1.0.0`) | Tinggi | Rendah | Selesai |
| **10** | Panic Register Dump & CI QEMU Smoke Test | `[Planned]` (`v1.1.0`) | Tinggi | Rendah | 1 sesi singkat |
| **9** | CMOS RTC Wall Clock (+ opsional PC Speaker) | `[Planned]` (`v1.1.0`) | Sedang | Rendah | 1 sesi singkat |
| **1** | VESA / Multiboot Linear Framebuffer | `[Planned]` (`v1.2.0`) | Tinggi | Sedang | 1-2 sesi |
| **2** | PS/2 Mouse (`IRQ12`) | `[Planned]` (`v1.2.0`) | Tinggi | Sedang | 1 sesi |
| **3** | Window Manager & Desktop (Terminal, File Manager) | `[Planned]` (`v2.0.0`) | Tinggi | Tinggi | 2-3 sesi |
| **4** | Syscall Grafis & Event Queue Ring 3 | `[Planned]` (`v2.0.0`) | Tinggi | Tinggi | 2 sesi |
| **5** | Relokasi `QRX1` / Subset ELF32 & Background `exec` | `[Planned]` (`v2.1.0+`) | Sedang | Tinggi | 2 sesi |
| **6** | `argc`/`argv` & `Ctrl+C` di Timer `IRQ0` | `[Planned]` (`v2.1.0+`) | Sedang | Sedang | 1 sesi |
| **7** | `DiskFS v4` Journaling/`fsck` & Subdirektori | `[Planned]` (`v2.1.0+`) | Sedang | Tinggi | 2 sesi |

> **Rekomendasi langkah pertama paling aman:** mulai dari **#10 (Panic Register Dump & CI QEMU Smoke Test)** di `v1.1.0`. Risikonya rendah, langsung menutup `shortcut:` di `src/kernel/tables.c`, dan mempermudah debugging saat masuk ke grafis (`v1.2.0`).

---

## Fase A: Stabilitas & DevEx (`v1.1.0`)

### #8 Serial Shell / Virtual Console (`IRQ4`) — `[Done]` di `v1.0.0`
- Sudah diimplementasikan di `src/kernel/shell_input.c` (`shell_getchar()`) dan `src/drivers/vga.c` (`serial_console_enabled`).
- Batasan tersisa: input program Ring 3 (`SYS_GETCHAR` / `SYS_TRY_GETCHAR`) masih membaca PS/2 keyboard saja.

### #10 Panic Register Dump & Automated QEMU Smoke Test — `[Planned]` (`v1.1.0`)
- **Branch:** `feat/panic-dump-and-ci`
- **File:** `src/boot/tables.asm`, `src/kernel/tables.c`, `.github/workflows/build.yml`
- **Langkah:** teruskan pointer frame register (`struct regs*`) dari `isr_common_stub`, cetak `EAX..EDI`, `EIP`, `CS`, `EFLAGS` ke VGA + serial saat panic Ring 0, lalu tambahkan langkah boot test QEMU headless di job `build` CI.
- **Risiko:** perubahan layout push di `isr_common_stub` memengaruhi offset stack `err_code`/`vector`/`CS`; wajib uji ulang `exec fault.bin`.
- **DoD:** CI lulus smoke test `[BOOT]`..`[IDT]` + prompt `zervok>`, dan uji exception Ring 0 mencetak dump register lengkap.

### #9 CMOS RTC Wall Clock (+ opsional PC Speaker) — `[Planned]` (`v1.1.0`)
- **Branch:** `feat/rtc-clock`
- **File:** `src/drivers/rtc.c` (baru), `src/include/rtc.h` (baru), `src/kernel/shell_cmd.c`, `Makefile`
- **Langkah:** baca port CMOS `0x70`/`0x71`, tunggu bit UIP bersih, konversi BCD -> biner, dan tambah perintah `date`.
- **DoD:** perintah `date` menampilkan jam dan tanggal yang cocok dengan waktu host QEMU.

---

## Fase B: Fondasi Grafis & Input (`v1.2.0`)

### #1 VESA / Multiboot Linear Framebuffer — `[Planned]` (`v1.2.0`)
- **Branch:** `feat/framebuffer`
- **File:** `src/boot/boot.asm`, `iso/boot/grub/grub.cfg`, `src/kernel/paging.c`, `src/include/paging.h`, `src/include/multiboot.h` (baru), `src/drivers/fb.c` (baru), `src/include/fb.h` (baru), `Makefile`
- **Langkah:** tambah flag video `0x04` di header Multiboot, teruskan `eax`/`ebx` ke `kernel_main()`, tambah `paging_map_mmio()` untuk alamat LFB di atas 16 MB, dan bangun primitive gambar + font bitmap `8x16` (dengan fallback ke VGA text mode).
- **Risiko:** `paging.c` hanya memetakan 16 MB; akses LFB tanpa `paging_map_mmio()` langsung memicu `#PF`.
- **DoD:** QEMU boot ke mode grafis (mis. `800x600x32`), mencetak info LFB/pitch ke COM1, dan menggambar pola uji tanpa `#PF`.

### #2 Driver PS/2 Mouse (`IRQ12`) — `[Planned]` (`v1.2.0`)
- **Branch:** `feat/ps2-mouse`
- **File:** `src/drivers/mouse.c` (baru), `src/include/mouse.h` (baru), `src/boot/tables.asm`, `src/kernel/tables.c`, `Makefile`
- **Langkah:** aktifkan auxiliary device (`0xA8`) & data reporting (`0xF4`), unmask `IRQ2` cascade (Master PIC) + `IRQ12` (Slave PIC), tambah gate IDT vektor `44`, rakit paket 3 byte, dan kirim EOI ke Slave (`0xA0`) lalu Master (`0x20`).
- **DoD:** gerak dan klik mouse di QEMU memperbarui koordinat/tombol real-time tanpa mengganggu keyboard `IRQ1`.

---

## Fase C: GUI Desktop & Window Manager (`v2.0.0`)

### #3 Window Manager & Desktop Sederhana — `[Planned]` (`v2.0.0`)
- **Branch:** `feat/gui-desktop`
- **Prasyarat:** #1, #2, #9.
- **File:** `src/kernel/gui.c` (baru), `src/include/gui.h` (baru), `src/kernel/kernel.c`, `Makefile`
- **Langkah:** alokasikan back buffer (ingat heap kernel saat ini hanya 1 MB sedangkan `800x600x32` ~1.92 MB, jadi heap/area RAM wajib diperbesar), buat `struct window`, wallpaper solid, taskbar + jam RTC, kursor mouse, drag/focus/close, serta aplikasi **Terminal** dan **File Manager**.
- **DoD:** desktop tampil tanpa ghosting, jendela dapat di-drag/fokus/tutup/buka ulang dari taskbar.

### #4 System Call Grafis & Event Queue Ring 3 — `[Planned]` (`v2.0.0`)
- **Branch:** `feat/gui-syscalls`
- **Prasyarat:** #3.
- **File:** `src/include/syscall.h`, `src/kernel/syscall.c`, `src/kernel/gui.c`, app GUI Ring 3 baru.
- **Langkah:** tambah `SYS_WIN_CREATE`, `SYS_WIN_DRAW`, `SYS_POLL_EVENT`, `SYS_WIN_CLOSE`, validasi seluruh pointer dengan `is_valid_user_ptr()`, dan buat event queue per jendela.
- **DoD:** minimal satu aplikasi Ring 3 membuka jendela lewat `int 0x80`, merespons event input, dan keluar bersih dengan `exit=0`.

---

## Fase D: Ekosistem Aplikasi & Filesystem (`v2.1.0+`)

### #5 Relokasi `QRX1` / Subset ELF32 & Background `exec` — `[Planned]` (`v2.1.0`)
- **Branch:** `feat/exec-reloc-bg`
- **Catatan risiko:** `kernel_return_esp` dan `syscall_user_stack[4096]` masih global tunggal; wajib dipindah ke `struct task` sebelum multi-proses Ring 3 berjalan paralel.
- **DoD:** dua proses user berjalan bersamaan di `ps`/`jobs`, shell tetap responsif, `kill <id>` membebaskan slot PD tanpa kebocoran.

### #6 `argc`/`argv` Terstruktur & Sinyal `Ctrl+C` di Timer `IRQ0` — `[Planned]` (`v2.1.0`)
- **Branch:** `feat/argv-sigint`
- **Langkah:** susun `argc`/`argv` di `user_stack` (pertahankan fallback `SYS_GETARGS`) dan cek `ctrl_c_pending` di `timer_irq_handler()` untuk menghentikan program busy-loop (`exit=130`).
- **DoD:** program busy-loop tanpa syscall dapat dihentikan `Ctrl+C`, dan `calc.bin` membaca `argc`/`argv`.

### #7 `DiskFS v4` Journaling/`fsck` & Subdirektori — `[Planned]` (`v2.2.0`)
- **Branch:** `feat/diskfs-v4`
- **Langkah:** naikkan `FS_VERSION` ke `4` (pertahankan `FS_MAGIC 0x4D594F53`), tambah `parent_slot` + `FS_FLAG_DIR` untuk `mkdir`/`cd`/`pwd`, urutan tulis aman (`data -> FAT -> meta`) + checksum + `fsck` saat `fs_load()`.
- **Risiko:** kenaikan `FS_VERSION` memformat ulang `disk.img` lama (`DiskFS v3`) saat boot pertama.
- **DoD:** folder bersarang persisten lintas reboot dan `fsck` melaporkan kondisi bersih di log serial `[FS]`.
