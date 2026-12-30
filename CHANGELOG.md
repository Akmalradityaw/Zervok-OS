# Changelog

Semua perubahan penting pada proyek **Zervok OS** (bagian dari ekosistem **Hexaverse Technology**) didokumentasikan dalam file ini.

Format mengikuti panduan *Keep a Changelog* dan penomoran versi mengacu pada *Semantic Versioning*. Mulai rilis publik perdana ini, seluruh pencapaian fondasi dirangkum secara runut dari `v0.1.0` hingga **`v1.0.0` (`[Latest]`)**.

> Catatan kompatibilitas internal: `DiskFS v3` adalah nomor versi **format on-disk** (`FS_VERSION = 3`, magic `FS_MAGIC 0x4D594F53` / `"MYOS"`), dan `QRX1` adalah magic header biner (`0x31585251`). Keduanya terpisah dari nomor rilis OS (`v1.0.0`).

---

## [Unreleased]

### Planned

* Lihat [ROADMAP.md](ROADMAP.md) untuk rencana **`v1.1.0`** (panic register dump + CI QEMU smoke test, CMOS RTC), **`v1.2.0`** (Linear Framebuffer + PS/2 Mouse `IRQ12`), **`v2.0.0`** (GUI Desktop & syscall grafis), dan **`v2.1.0+`** (relokasi `QRX1`/ELF32, background `exec`, `argc`/`argv`, `Ctrl+C` di `IRQ0`, `DiskFS v4`).

---

## [1.0.0] - 2026-12-30

Rilis publik perdana **Zervok OS** di repositori `Akmalradityaw/Zervok-OS`.

### Added

* **Utilitas kalkulator `QRX1`:** `src/user/calc.asm` (`calc.bin`, 513 bytes) dengan header 16 byte `QRX1`, membaca argumen via `SYS_GETARGS` (`12`) format `<angka1> <+|-|*|/> <angka2>`, `exit=0` untuk sukses dan `exit=1` untuk `Usage:` atau pembagian nol.
* **Serial Shell / Virtual Console (`IRQ4`):** `shell_getchar()` menggabungkan input PS/2 keyboard dan `serial_try_getchar()` (`\r` -> `\n`, `0x7F` -> `\b`), serta mirroring output shell ke `COM1` setelah `idt_init()` agar `-display none -serial stdio` bisa dipakai interaktif.
* **Tata kelola repo & rilis publik:** `assets/logo.svg` (palet datar 60-30-10), `LICENSE` (MIT), `.editorconfig`, `.gitattributes`, `.gitignore`, `CONTRIBUTING.md`, `SECURITY.md`, `CODE_OF_CONDUCT.md`, template issue/PR, `ROADMAP.md`, `docs/DOCS_AND_REPO_RULES.md`, `docs/GIT_RULES.md`, dan workflow `.github/workflows/build.yml` (build check + GitHub Release otomatis dengan `SHA256SUMS.txt`).

### Changed

* **Refactor modular `<= 300` LOC di `src/kernel/`** (0 file `[ERR]`, 3 `[WARN]`: `tables.c` 287, `fs.c` 272, `task.c` 252):
  * `kernel.c` (461 -> 49 baris) dipecah ke `src/include/shell.h`, `src/kernel/shell_cmd.c`, dan `src/kernel/shell_input.c`.
  * `fs.c` (432 -> 272 baris) dipecah ke `src/kernel/fs_internal.h` dan `src/kernel/fs_fat.c`.
  * `syscall.c` (302 -> 208 baris) dipecah ke `src/kernel/exec.c`.
* **Penyelarasan brand & versi tampilan:** banner boot, log `[BOOT]`, perintah `about`, dan string `readme.txt` diperbarui ke `Zervok v1.0.0 (Initial Public Release)`; menu GRUB `Zervok` dan artefak `zervok.iso`.

---

## [0.9.0] - 2026-12-22

### Added

* **Format header biner `QRX1` & `SYS_GETARGS` (`12`):** `struct qrx_header` (16 byte: `magic`, `entry_off`, `code_size`, `bss_size`) dengan fallback ke biner flat lama di `0x00400000`, serta penerusan argumen `exec <nama> [arg...]` ke Ring 3.
* **Pool page directory user:** `MAX_USER_SPACES = 4` slot PD/PT user terisolasi (`paging_alloc_user_space`, `paging_free_user_space`, `paging_setup_user_dir_slot`) dan penghapusan demo `user_program()` hardcoded dari kernel (`usermode` kini menjalankan `hello.bin`).
* **Preemptive Ring 3 context switch & wait-queue input:** `irq0_stub` menyimpan/memulihkan `ds/es/fs/gs`; `task_schedule()` memuat `CR3` dan `tss.esp0` per task; `waiting_input` membangunkan penunggu `SYS_GETCHAR` lewat `task_wake_input()`.
* **`SYS_TRY_GETCHAR` (`11`):** pembacaan keyboard non-blocking.
* **Upgrade `DiskFS v3` (Mini-FAT):** `FS_VERSION = 3`, tabel FAT 512 entri (LBA `35-36`), area data 512 blok (LBA `37-548`), batas file 16 KB (`FS_MAX_DATA`), cache RAM write-through. `FS_MAGIC 0x4D594F53` (`"MYOS"`) dipertahankan.
* **Edit baris tengah & autocomplete `Tab`:** tabel extended `ext_map[128]` (`KEY_UP/DOWN/LEFT/RIGHT/HOME/END/DELETE`), `redraw_tail()`, dan `fs_prefix_list()`.

---

## [0.8.0] - 2026-12-21

### Added

* **PIT 100 Hz & Serial RX `IRQ4`:** `pit_init(100)` (time slice 2 tick = 20 ms), `serial_irq_init()`, `serial_irq_handler()`, `serial_try_getchar()`, dan stub `irq4_stub`.
* **Timeout ATA PIO:** `ATA_TIMEOUT` dan cek `ATA_SR_DF` pada `ata_wait_bsy()`/`ata_wait_drq()`, plus helper multi-sektor `ata_read_sectors()`/`ata_write_sectors()`.
* **Exception & `#PF` hardening:** `isr_pf_stub` + `page_fault_handler()` (baca `CR2`, `exit=142`, program uji `fault.bin` 103 B), generic exception handler vektor `0-31` dengan pengecekan register `CS` (`(cs & 3) == 3`), dan tracking exit code pada `SYS_EXIT`.
* **Syscall hardening & operasi file Ring 3:** `is_in_range()`, `is_valid_user_ptr()`, `copy_user_cstr()`, flag `FS_FLAG_SYSTEM` di metadata DiskFS, `SYS_WRITE_FILE` (`8`), `SYS_RM_FILE` (`9`), `SYS_LIST_FILES` (`10`), dan aplikasi `note.bin` (742 B).
* **Pintasan kontrol keyboard:** pelacakan Left/Right Ctrl (`0x1D`/`0x9D`, `E0 1D`/`E0 9D`), `Ctrl+C` (batal baris & `exit=130` di `SYS_GETCHAR`), `Ctrl+L` (bersihkan layar), dan `Ctrl+D` (EOF di baris kosong).

---

## [0.7.0] - 2026-12-19

### Added

* **Loader biner Ring 3 (`exec <nama>`):** pemuatan flat binary ke `0x00400000` dengan helper binary-safe (`fs_write_bin`, `fs_read_bin`), embedding biner via `incbin`, dan demo `hello.bin` (78 B).
* **Syscall interaktif:** `SYS_GETCHAR` (`4`), `SYS_CLEAR` (`5`), `SYS_READ` (`6`), `SYS_PUTCHAR` (`7`), dan aplikasi `app.bin` (522 B).
* **Shift, Caps Lock & riwayat perintah:** pemetaan simbol `scancode_shift_map`, extended `0xE0` panah Atas/Bawah, dan riwayat 10 perintah terakhir.
* **DiskFS v2 (multi-sektor fixed-extent):** naik dari 1 sektor menjadi 8 sektor (4096 B/file).

---

## [0.6.0] - 2026-12-18

### Added

* **Serial COM1 logging:** driver UART 16550 (`0x3F8`, 38400 baud 8N1, FIFO, loopback test), perintah `log <pesan>`, dan flag `-serial stdio` di `Makefile`.
* **Driver disk ATA/IDE PIO (28-bit LBA):** `src/drivers/ata.c`, `disk.img` 1 MB, perintah `diskwrite` dan `diskread` (LBA `1`).
* **Persistent DiskFS v1:** superblock di LBA `2` (`FS_MAGIC 0x4D594F53` / `"MYOS"`), 32 slot file di LBA `3-34`, fungsi `fs_sync()`/`fs_load()`, dan perintah `sync`.

---

## [0.5.0] - 2026-12-18

### Added

* **Multitasking:** cooperative context switch awal (`src/boot/switch.asm`, `task.c`, `sched`, `ps`), dilanjutkan preemptive round-robin berbasis `IRQ0` dengan synthetic interrupt stack frame.
* **User Mode (Ring 3) & TSS:** GDT 6 entri (Ring 0, Ring 3, TSS `0x28`), gerbang `int 0x80` (`DPL=3`), `SYS_WRITE` (`1`), `SYS_TICKS` (`2`), `SYS_EXIT` (`3`), `enter_usermode`, dan `usermode_return`.

---

## [0.4.0] - 2026-12-18

### Added

* **Filesystem in-memory awal (`ramfs`):** maks. 32 file di heap dengan file bawaan `readme.txt` serta perintah `ls`, `touch`, `write`, `cat`, dan `rm`.
* **Paging x86 (Virtual Memory):** identity mapping 16 MB (4 page table x 1024 entri x 4 KB), aktivasi `CR3` dan `CR0.PG = 1`, serta perintah `paging`.

---

## [0.3.0] - 2026-12-18

### Added

* Simbol `kernel_end` pada `linker.ld`.
* **Kernel Heap Allocator (`kmalloc`/`kfree`):** free-list 1 MB, alignment 8 byte, splitting dan coalescing, serta perintah `mem`.

---

## [0.2.0] - 2026-12-18

### Added

* Modularisasi folder `src/boot/`, `src/include/`, `src/kernel/`, dan `src/drivers/`.
* **GDT, IDT & PIC remap:** vektor `0-31` exception, `32` (`IRQ0` PIT timer), `33` (`IRQ1` PS/2 keyboard dengan ring buffer 64 byte), optimalisasi `hlt`, helper `io.h`, dan perintah `ticks`.

---

## [0.1.0] - 2026-12-18

### Added

* Setup lingkungan **WSL2 Debian** dan toolchain (`nasm`, `gcc`, `binutils`, `grub-pc-bin`, `grub-common`, `xorriso`, `qemu-system-x86`, `make`).
* Bootloader **GRUB Multiboot v1** (`0x1BADB002`), `linker.ld` (`1M`), kernel 32-bit *freestanding*, driver VGA text mode `80x25` (`0xB8000`), dan shell polling awal (`help`, `clear`, `about`, `reboot`).
