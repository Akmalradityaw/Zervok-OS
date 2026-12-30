#include "syscall.h"
#include "vga.h"
#include "tables.h"
#include "keyboard.h"
#include "fs.h"
#include "task.h"

extern void usermode_return(void);

unsigned int kernel_return_esp = 0;
static int last_exit_code = 0;

unsigned char syscall_user_stack[4096] __attribute__((aligned(4096)));

#define USER_LOAD_ADDR  0x00400000u
#define USER_MAX_SIZE   4096

void syscall_set_exit_code(int code) {
    last_exit_code = code;
}

int syscall_get_exit_code(void) {
    return last_exit_code;
}

/* Argumen string untuk exec berikutnya (diisi shell, dibaca Ring 3 via SYS_GETARGS) */
static char exec_args_buf[QRX_ARG_MAX];

void syscall_set_exec_args(const char* args) {
    int i = 0;
    if (args) {
        while (args[i] && i < QRX_ARG_MAX - 1) {
            exec_args_buf[i] = args[i];
            i++;
        }
    }
    exec_args_buf[i] = '\0';
}

/* statis: stack kernel TSS hanya 4 KB */
static unsigned char data_buf[FS_MAX_DATA];

static int is_in_range(unsigned int addr, unsigned int len,
                       unsigned int start, unsigned int size) {
    if (addr < start) return 0;
    unsigned int offset = addr - start;
    if (offset > size) return 0;
    return len <= (size - offset);
}

static int is_valid_user_ptr(unsigned int ptr, unsigned int len) {
    if (ptr == 0) return 0;
    unsigned int stack_base = (unsigned int)syscall_user_stack;
    unsigned int stack_size = (unsigned int)sizeof(syscall_user_stack);

    return is_in_range(ptr, len, USER_LOAD_ADDR, USER_MAX_SIZE) ||
           is_in_range(ptr, len, stack_base, stack_size);
}

static int copy_user_cstr(char* dst, unsigned int src_ptr, unsigned int max_len) {
    if (max_len == 0) return -1;
    for (unsigned int i = 0; i < max_len; i++) {
        if (!is_valid_user_ptr(src_ptr + i, 1)) return -1;
        char c = *((const char*)(src_ptr + i));
        dst[i] = c;
        if (c == '\0') return (int)i;
    }
    dst[max_len - 1] = '\0';
    return -2;
}

static int is_protected_file(const char* name) {
    return (fs_get_flags(name) & FS_FLAG_SYSTEM) != 0;
}

unsigned int syscall_handler(unsigned int num, unsigned int a1,
                             unsigned int a2, unsigned int a3) {
    char name_buf[FS_MAX_NAME];

    switch (num) {
        case SYS_WRITE: {
            char msg_buf[256];
            if (copy_user_cstr(msg_buf, a1, sizeof(msg_buf)) < 0) {
                return (unsigned int)-1;
            }
            vga_print(msg_buf, COLOR_GREEN);
            return 0;
        }

        case SYS_TICKS:
            return timer_get_ticks();

        case SYS_EXIT:
            last_exit_code = (int)a1;
            usermode_return();
            return 0;

        /* shortcut: Ctrl+C hanya bekerja saat program memanggil SYS_GETCHAR. */
        case SYS_GETCHAR: {
            for (;;) {
                int c = keyboard_try_getchar();
                if (c >= 0) {
                    if (c == 0x03) {
                        vga_print("^C\n", COLOR_CYAN);
                        last_exit_code = 130;
                        usermode_return();
                        return 0;
                    }
                    return (unsigned int)c;
                }
                task_mark_waiting_input(1);
                __asm__ volatile ("sti; hlt; cli");
                task_mark_waiting_input(0);
            }
        }

        case SYS_TRY_GETCHAR: {
            int c = keyboard_try_getchar();
            if (c == 0x03) {
                vga_print("^C\n", COLOR_CYAN);
                last_exit_code = 130;
                usermode_return();
                return 0;
            }
            return (unsigned int)c;
        }

        case SYS_CLEAR:
            vga_clear();
            return 0;

        case SYS_READ: {
            unsigned int max_size = a3;
            if (max_size == 0 || !is_valid_user_ptr(a2, max_size)) {
                return (unsigned int)-1;
            }
            if (copy_user_cstr(name_buf, a1, sizeof(name_buf)) <= 0) {
                return (unsigned int)-1;
            }
            int n = fs_read_bin(name_buf, (unsigned char*)a2, max_size);
            if (n >= 0 && (unsigned int)n < max_size) {
                ((unsigned char*)a2)[n] = '\0';
            }
            return (unsigned int)n;
        }

        case SYS_PUTCHAR:
            vga_putchar((char)a1, COLOR_DEFAULT);
            return 0;

        case SYS_WRITE_FILE: {
            unsigned int size = a3;
            if (size > FS_MAX_DATA) return (unsigned int)-1;
            if (size > 0 && !is_valid_user_ptr(a2, size)) {
                return (unsigned int)-1;
            }
            if (copy_user_cstr(name_buf, a1, sizeof(name_buf)) <= 0) {
                return (unsigned int)-1;
            }
            if (is_protected_file(name_buf)) {
                return (unsigned int)-2;
            }
            if (size > 0) {
                const unsigned char* src = (const unsigned char*)a2;
                for (unsigned int i = 0; i < size; i++) data_buf[i] = src[i];
            }
            return (unsigned int)fs_write_bin(name_buf, data_buf, size);
        }

        case SYS_RM_FILE: {
            if (copy_user_cstr(name_buf, a1, sizeof(name_buf)) <= 0) {
                return (unsigned int)-1;
            }
            if (is_protected_file(name_buf)) {
                return (unsigned int)-2;
            }
            return (unsigned int)fs_rm(name_buf);
        }

        case SYS_LIST_FILES:
            fs_list();
            return 0;

        case SYS_GETARGS: {
            /* shortcut: argumen hanya satu string datar tanpa argv/argc. */
            char* dst = (char*)a1;
            unsigned int max_len = a2;
            if (max_len == 0 || !is_valid_user_ptr((unsigned int)dst, max_len)) {
                return (unsigned int)-1;
            }
            unsigned int i = 0;
            while (exec_args_buf[i] && i + 1 < max_len) {
                dst[i] = exec_args_buf[i];
                i++;
            }
            dst[i] = '\0';
            return i;
        }

        default:
            return (unsigned int)-1;
    }
}

void syscall_run_usermode_demo(void) {
    syscall_set_exec_args("");
    syscall_exec_file("hello.bin");
}
