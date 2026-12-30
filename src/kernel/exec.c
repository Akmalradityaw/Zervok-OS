#include "syscall.h"
#include "vga.h"
#include "fs.h"
#include "paging.h"
#include "task.h"

extern void enter_usermode(unsigned int entry, unsigned int user_stack_top);
extern unsigned char syscall_user_stack[4096];

#define USER_LOAD_ADDR  0x00400000u
#define USER_MAX_SIZE   4096

/* shortcut: header QRX1 tanpa relokasi (biner hanya muat di 0x400000) dan shell terblokir. */

extern unsigned char hello_bin_start[];
extern unsigned char hello_bin_end[];
extern unsigned char app_bin_start[];
extern unsigned char app_bin_end[];
extern unsigned char note_bin_start[];
extern unsigned char note_bin_end[];
extern unsigned char fault_bin_start[];
extern unsigned char fault_bin_end[];
extern unsigned char calc_bin_start[];
extern unsigned char calc_bin_end[];

static void install_bin(const char* name, const unsigned char* start,
                        const unsigned char* end) {
    unsigned int size = (unsigned int)(end - start);
    fs_write_bin(name, start, size);
    fs_set_flags(name, FS_FLAG_SYSTEM);
}

void syscall_install_demo_bin(void) {
    install_bin("hello.bin", hello_bin_start, hello_bin_end);
    install_bin("app.bin", app_bin_start, app_bin_end);
    install_bin("note.bin", note_bin_start, note_bin_end);
    install_bin("fault.bin", fault_bin_start, fault_bin_end);
    install_bin("calc.bin", calc_bin_start, calc_bin_end);
}

int syscall_exec_file(const char* name) {
    unsigned char* dst = (unsigned char*)USER_LOAD_ADDR;
    int bytes = fs_read_bin(name, dst, USER_MAX_SIZE);
    if (bytes <= 0) return -1;

    /* Header QRX1 opsional; biner flat lama tanpa magic tetap jalan dari USER_LOAD_ADDR */
    unsigned int entry_addr = USER_LOAD_ADDR;
    if (bytes >= (int)sizeof(struct qrx_header)) {
        struct qrx_header* hdr = (struct qrx_header*)USER_LOAD_ADDR;
        if (hdr->magic == QRX_MAGIC) {
            if (hdr->entry_off >= hdr->code_size ||
                sizeof(struct qrx_header) + hdr->code_size > (unsigned int)bytes) {
                vga_print("Header QRX1 tidak valid.\n", COLOR_CYAN);
                return -1;
            }
            entry_addr = USER_LOAD_ADDR + sizeof(struct qrx_header) + hdr->entry_off;
            if (hdr->bss_size > 0 &&
                sizeof(struct qrx_header) + hdr->code_size + hdr->bss_size <= USER_MAX_SIZE) {
                unsigned char* bss = (unsigned char*)(USER_LOAD_ADDR +
                    sizeof(struct qrx_header) + hdr->code_size);
                for (unsigned int k = 0; k < hdr->bss_size; k++) bss[k] = 0;
            }
        }
    }

    vga_print("Menjalankan ", COLOR_CYAN);
    vga_print(name, COLOR_CYAN);
    vga_print(" di Ring 3 (isolated PD)...\n", COLOR_CYAN);

    int slot = paging_alloc_user_space();
    if (slot < 0) return -1;

    unsigned int user_pd = paging_setup_user_dir_slot(
        slot,
        USER_LOAD_ADDR,
        (unsigned int)syscall_user_stack
    );
    task_set_current_cr3(user_pd);
    paging_switch_directory(user_pd);

    syscall_set_exit_code(0);
    enter_usermode(entry_addr,
                   (unsigned int)(syscall_user_stack + sizeof(syscall_user_stack)));

    paging_switch_directory(paging_get_kernel_dir());
    task_set_current_cr3(paging_get_kernel_dir());
    paging_free_user_space(slot);
    vga_print("Program selesai (exit=", COLOR_DEFAULT);
    vga_print_uint((unsigned int)syscall_get_exit_code(), COLOR_GREEN);
    vga_print("), kembali ke shell (Ring 0).\n", COLOR_DEFAULT);
    return 0;
}
