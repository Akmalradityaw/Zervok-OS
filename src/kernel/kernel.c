#include "vga.h"
#include "tables.h"
#include "memory.h"
#include "fs.h"
#include "paging.h"
#include "task.h"
#include "syscall.h"
#include "serial.h"
#include "ata.h"
#include "shell.h"

void kernel_main(void) {
    serial_init();
    serial_irq_init();
    serial_log("BOOT", "Zervok v1.0.0 (Initial Public Release) mulai inisialisasi...");

    gdt_init();
    serial_log("GDT", "GDT + TSS aktif");

    memory_init(1024 * 1024);
    serial_log("MEM", "Heap 1 MB aktif");

    paging_init();
    serial_log("PAGING", "Identity map 16 MB aktif (CR0.PG = 1)");

    if (ata_init() == 0) {
        serial_log("ATA", "Primary master disk siap");
    } else {
        serial_log("ATA", "Disk tidak terdeteksi");
    }

    fs_init();
    serial_log("FS", "RamFS siap");
    syscall_install_demo_bin();

    task_init();
    serial_log("TASK", "Scheduler siap");

    idt_init();
    serial_log("IDT", "IDT + IRQ0/IRQ1/IRQ4 + syscall 0x80 aktif");
    serial_console_enabled = 1; /* mirror VGA -> COM1 mulai dari banner ini */

    vga_clear();

    vga_print("Zervok v1.0.0 (Initial Public Release)\n", COLOR_GREEN);
    vga_print("Ketik 'ls', 'cat readme.txt', atau 'help'.\n\n", COLOR_DEFAULT);

    shell_run_loop();
}
