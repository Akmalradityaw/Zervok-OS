#include "shell.h"
#include "vga.h"
#include "tables.h"
#include "io.h"
#include "memory.h"
#include "fs.h"
#include "paging.h"
#include "task.h"
#include "syscall.h"
#include "serial.h"
#include "ata.h"

int shell_str_eq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

int shell_starts_with(const char* str, const char* prefix) {
    while (*prefix) {
        if (*str != *prefix) return 0;
        str++;
        prefix++;
    }
    return 1;
}

void shell_execute_command(char* cmd) {
    if (shell_str_eq(cmd, "")) return;

    if (shell_str_eq(cmd, "help")) {
        vga_print("Perintah tersedia:\n", COLOR_DEFAULT);
        vga_print("  help               - tampilkan daftar perintah\n", COLOR_DEFAULT);
        vga_print("  clear              - bersihkan layar\n", COLOR_DEFAULT);
        vga_print("  ticks              - tampilkan detak timer IRQ0\n", COLOR_DEFAULT);
        vga_print("  mem                - cek pemakaian heap kmalloc/kfree\n", COLOR_DEFAULT);
        vga_print("  ls                 - daftar file di ramfs\n", COLOR_DEFAULT);
        vga_print("  touch <nama>       - buat file kosong\n", COLOR_DEFAULT);
        vga_print("  write <nama> <isi> - tulis teks ke file\n", COLOR_DEFAULT);
        vga_print("  cat <nama>         - baca isi file\n", COLOR_DEFAULT);
        vga_print("  rm <nama>          - hapus file\n", COLOR_DEFAULT);
        vga_print("  about              - info singkat OS\n", COLOR_DEFAULT);
        vga_print("  paging             - unit manajemen memory OS\n", COLOR_DEFAULT);
        vga_print("  sched              - demo preemptive multitasking\n", COLOR_DEFAULT);
        vga_print("  ps                 - daftar task\n", COLOR_DEFAULT);
        vga_print("  usermode           - demo Ring 3 + syscall int 0x80\n", COLOR_DEFAULT);
        vga_print("  log <pesan>        - kirim log ke serial COM1\n", COLOR_DEFAULT);
        vga_print("  diskwrite <pesan>  - tulis pesan ke sektor LBA 1 disk\n", COLOR_DEFAULT);
        vga_print("  diskread           - baca sektor LBA 1 dari disk\n", COLOR_DEFAULT);
        vga_print("  sync               - sinkronkan DiskFS ke disk.img\n", COLOR_DEFAULT);
        vga_print("  exec <nama> [arg...] - jalankan program dari DiskFS (Ring 3)\n", COLOR_DEFAULT);
        vga_print("  reboot             - restart mesin\n", COLOR_DEFAULT);
    } else if (shell_str_eq(cmd, "clear")) {
        vga_clear();
    } else if (shell_str_eq(cmd, "ticks")) {
        vga_print("Timer ticks: ", COLOR_DEFAULT);
        vga_print_uint(timer_get_ticks(), COLOR_GREEN);
        vga_putchar('\n', COLOR_DEFAULT);
    } else if (shell_str_eq(cmd, "mem")) {
        vga_print("Heap total (bytes): ", COLOR_DEFAULT);
        vga_print_uint(memory_total(), COLOR_CYAN);
        vga_print("\nHeap terpakai     : ", COLOR_DEFAULT);
        vga_print_uint(memory_used(), COLOR_GREEN);
        vga_putchar('\n', COLOR_DEFAULT);
    } else if (shell_str_eq(cmd, "ls")) {
        fs_list();
    } else if (shell_starts_with(cmd, "touch ")) {
        if (fs_touch(cmd + 6) != 0) {
            vga_print("Gagal membuat file.\n", COLOR_DEFAULT);
        }
    } else if (shell_starts_with(cmd, "write ")) {
        char* name = cmd + 6;
        char* space = name;
        while (*space && *space != ' ') space++;
        if (*space == '\0') {
            vga_print("Format: write <nama> <isi>\n", COLOR_DEFAULT);
            return;
        }
        *space = '\0';
        char* content = space + 1;
        if (fs_write(name, content) != 0) {
            vga_print("Gagal menulis file.\n", COLOR_DEFAULT);
        }
    } else if (shell_starts_with(cmd, "cat ")) {
        if (fs_cat(cmd + 4) != 0) {
            vga_print("File tidak ditemukan.\n", COLOR_DEFAULT);
        }
    } else if (shell_starts_with(cmd, "rm ")) {
        if (fs_rm(cmd + 3) != 0) {
            vga_print("File tidak ditemukan.\n", COLOR_DEFAULT);
        }
    } else if (shell_starts_with(cmd, "log ")) {
        serial_log("SHELL", cmd + 4);
        vga_print("Terkirim ke COM1.\n", COLOR_GREEN);
    } else if (shell_starts_with(cmd, "diskwrite ")) {
        unsigned char sector[ATA_SECTOR_SIZE];
        for (int i = 0; i < ATA_SECTOR_SIZE; i++) sector[i] = 0;
        const char* msg = cmd + 10;
        for (int i = 0; i < ATA_SECTOR_SIZE - 1 && msg[i] != '\0'; i++) {
            sector[i] = (unsigned char)msg[i];
        }
        if (ata_write_sector(1, sector) == 0) {
            vga_print("Tersimpan ke disk (LBA 1).\n", COLOR_GREEN);
            serial_log("ATA", "Tulis LBA 1 berhasil");
        } else {
            vga_print("Gagal menulis ke disk.\n", COLOR_DEFAULT);
        }
    } else if (shell_str_eq(cmd, "diskread")) {
        unsigned char sector[ATA_SECTOR_SIZE];
        if (ata_read_sector(1, sector) == 0) {
            sector[ATA_SECTOR_SIZE - 1] = '\0';
            vga_print("Isi LBA 1: ", COLOR_CYAN);
            vga_print((const char*)sector, COLOR_DEFAULT);
            vga_putchar('\n', COLOR_DEFAULT);
        } else {
            vga_print("Gagal membaca dari disk.\n", COLOR_DEFAULT);
        }
    } else if (shell_str_eq(cmd, "sync")) {
        if (fs_sync() == 0) {
            vga_print("DiskFS disinkronkan ke disk.img.\n", COLOR_GREEN);
        } else {
            vga_print("Gagal sinkronisasi DiskFS.\n", COLOR_DEFAULT);
        }
    } else if (shell_starts_with(cmd, "exec ")) {
        char* name = cmd + 5;
        char* args = name;
        while (*args && *args != ' ') args++;
        if (*args) {
            *args = '\0';
            args++;
            while (*args == ' ') args++;
        }
        syscall_set_exec_args(args);
        if (syscall_exec_file(name) != 0) {
            vga_print("File program tidak ditemukan.\n", COLOR_DEFAULT);
        }
    } else if (shell_str_eq(cmd, "about")) {
        vga_print("Zervok v1.0.0 (Initial Public Release)\n", COLOR_CYAN);
    } else if (shell_str_eq(cmd, "reboot")) {
        outb(0x64, 0xFE);
    } else if (shell_str_eq(cmd, "paging")) {
        vga_print("Status paging: ", COLOR_DEFAULT);
        if (paging_is_enabled()) {
            vga_print("AKTIF (CR0.PG = 1)\n", COLOR_GREEN);
            vga_print("Identity map : ", COLOR_DEFAULT);
            vga_print_uint(paging_mapped_mb(), COLOR_CYAN);
            vga_print(" MB (4 KB/page)\n", COLOR_DEFAULT);
        } else {
            vga_print("NONAKTIF\n", COLOR_DEFAULT);
        }
    } else if (shell_str_eq(cmd, "ps")) {
        task_list();
    } else if (shell_str_eq(cmd, "sched")) {
        task_run_demo();
    } else if (shell_str_eq(cmd, "usermode")) {
        syscall_run_usermode_demo();
    } else {
        vga_print("Perintah tidak dikenal: ", COLOR_DEFAULT);
        vga_print(cmd, COLOR_DEFAULT);
        vga_putchar('\n', COLOR_DEFAULT);
    }
}
