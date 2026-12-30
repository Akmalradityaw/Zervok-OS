#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "serial.h"
#include "fs.h"

#define HISTORY_MAX 10

static char history[HISTORY_MAX][CMD_MAX_LEN];
static int history_count = 0;

static const char* cmd_list[] = {
    "help", "clear", "ticks", "mem", "ls", "touch", "write", "cat", "rm",
    "log", "diskwrite", "diskread", "sync", "exec", "about", "reboot",
    "paging", "ps", "sched", "usermode"
};

static void copy_str(char* dst, const char* src) {
    int i = 0;
    while (i < CMD_MAX_LEN - 1 && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void history_push(const char* cmd) {
    if (cmd[0] == '\0') return;
    if (history_count > 0 && shell_str_eq(history[history_count - 1], cmd)) return;

    if (history_count < HISTORY_MAX) {
        copy_str(history[history_count++], cmd);
    } else {
        for (int i = 1; i < HISTORY_MAX; i++) {
            copy_str(history[i - 1], history[i]);
        }
        copy_str(history[HISTORY_MAX - 1], cmd);
    }
}

static void replace_input(char* buf, int* len, const char* next) {
    int old_len = *len;
    for (int i = 0; i < old_len; i++) {
        vga_putchar('\b', COLOR_DEFAULT);
    }
    int i = 0;
    while (i < CMD_MAX_LEN - 1 && next[i] != '\0') {
        buf[i] = next[i];
        vga_putchar(next[i], COLOR_DEFAULT);
        i++;
    }
    for (int j = i; j < old_len; j++) vga_putchar(' ', COLOR_DEFAULT);
    for (int j = i; j < old_len; j++) vga_putchar('\b', COLOR_DEFAULT);
    buf[i] = '\0';
    *len = i;
}

static void redraw_tail(const char* buf, int len, int cursor, int old_len) {
    for (int i = cursor; i < len; i++) vga_putchar(buf[i], COLOR_DEFAULT);
    for (int i = len; i < old_len; i++) vga_putchar(' ', COLOR_DEFAULT);
    for (int i = 0; i < old_len - cursor; i++) vga_putchar('\b', COLOR_DEFAULT);
}

/* Input gabungan shell: keyboard (PS/2) dulu, lalu serial COM1 (IRQ4).
 * shortcut: hanya shell yang membaca serial; input program Ring 3 masih keyboard-only. */
static int shell_getchar(void) {
    while (1) {
        int c = keyboard_try_getchar();
        if (c >= 0) return c;
        c = serial_try_getchar();
        if (c >= 0) {
            if (c == '\r') return '\n';
            if (c == 0x7F) return '\b';
            return c;
        }
        __asm__ volatile ("hlt");
    }
}

static void handle_tab(char* buffer, int* len, int* cursor) {
    /* shortcut: Tab hanya saat kursor di akhir baris, melengkapi kata pertama atau nama file. */
    if (*cursor != *len) return;

    int sp = -1;
    for (int i = 0; i < *cursor; i++) {
        if (buffer[i] == ' ') {
            sp = i;
            break;
        }
    }
    int base = (sp < 0) ? 0 : sp + 1;
    char prefix[CMD_MAX_LEN];
    int plen = *cursor - base;
    for (int i = 0; i < plen; i++) prefix[i] = buffer[base + i];
    prefix[plen] = '\0';

    char hits[20][FS_MAX_NAME];
    int nh = 0;
    if (sp < 0) {
        for (unsigned int i = 0; i < sizeof(cmd_list) / sizeof(cmd_list[0]); i++) {
            if (!shell_starts_with(cmd_list[i], prefix)) continue;
            int j = 0;
            while (cmd_list[i][j] && j < FS_MAX_NAME - 1) {
                hits[nh][j] = cmd_list[i][j];
                j++;
            }
            hits[nh][j] = '\0';
            nh++;
        }
    } else {
        nh = fs_prefix_list(prefix, hits, 20);
    }

    if (nh == 1) {
        int old_len = *len;
        int n = 0;
        while (hits[0][n] && base + n < CMD_MAX_LEN - 1) {
            buffer[base + n] = hits[0][n];
            n++;
        }
        *len = base + n;
        if (sp < 0 && *len < CMD_MAX_LEN - 1) buffer[(*len)++] = ' ';
        buffer[*len] = '\0';
        for (int i = 0; i < old_len; i++) vga_putchar('\b', COLOR_DEFAULT);
        for (int i = 0; i < *len; i++) vga_putchar(buffer[i], COLOR_DEFAULT);
        for (int i = *len; i < old_len; i++) vga_putchar(' ', COLOR_DEFAULT);
        for (int i = *len; i < old_len; i++) vga_putchar('\b', COLOR_DEFAULT);
        *cursor = *len;
    } else if (nh > 1) {
        vga_putchar('\n', COLOR_DEFAULT);
        for (int i = 0; i < nh; i++) {
            vga_print(hits[i], COLOR_DEFAULT);
            vga_print("  ", COLOR_DEFAULT);
        }
        vga_putchar('\n', COLOR_DEFAULT);
        vga_print("zervok> ", COLOR_CYAN);
        for (int i = 0; i < *len; i++) vga_putchar(buffer[i], COLOR_DEFAULT);
    }
}

static void reset_line(char* buffer, int* len, int* cursor, int* hist_idx) {
    *len = 0;
    *cursor = 0;
    buffer[0] = '\0';
    *hist_idx = history_count;
    vga_print("zervok> ", COLOR_CYAN);
}

void shell_run_loop(void) {
    char buffer[CMD_MAX_LEN];
    while (1) {
        vga_print("zervok> ", COLOR_CYAN);
        int len = 0;
        int cursor = 0;
        int hist_idx = history_count;

        while (1) {
            int c = shell_getchar();

            /* shortcut: Ctrl+C hanya membatalkan baris input shell yang sedang aktif. */
            if (c == 0x03) {
                vga_print("^C\n", COLOR_CYAN);
                reset_line(buffer, &len, &cursor, &hist_idx);
                continue;
            }
            if (c == 0x0C) {
                vga_clear();
                reset_line(buffer, &len, &cursor, &hist_idx);
                continue;
            }
            /* shortcut: 0x04 diteruskan apa adanya ke Ring 3 tanpa membedakan EOF. */
            if (c == 0x04) {
                if (len == 0) {
                    vga_print("(EOF)\n", COLOR_CYAN);
                    vga_print("zervok> ", COLOR_CYAN);
                }
                continue;
            }
            if (c == '\n') {
                vga_putchar('\n', COLOR_DEFAULT);
                buffer[len] = '\0';
                history_push(buffer);
                shell_execute_command(buffer);
                break;
            } else if (c == '\b' && cursor > 0) {
                int old_len = len;
                vga_putchar('\b', COLOR_DEFAULT);
                cursor--;
                for (int i = cursor; i < old_len - 1; i++) buffer[i] = buffer[i + 1];
                buffer[--len] = '\0';
                redraw_tail(buffer, len, cursor, old_len);
            } else if (c == KEY_DELETE && cursor < len) {
                int old_len = len;
                for (int i = cursor; i < old_len - 1; i++) buffer[i] = buffer[i + 1];
                buffer[--len] = '\0';
                redraw_tail(buffer, len, cursor, old_len);
            } else if (c == KEY_LEFT && cursor > 0) {
                vga_putchar('\b', COLOR_DEFAULT);
                cursor--;
            } else if (c == KEY_RIGHT && cursor < len) {
                vga_putchar(buffer[cursor++], COLOR_DEFAULT);
            } else if (c == KEY_HOME) {
                while (cursor > 0) {
                    vga_putchar('\b', COLOR_DEFAULT);
                    cursor--;
                }
            } else if (c == KEY_END) {
                while (cursor < len) vga_putchar(buffer[cursor++], COLOR_DEFAULT);
            } else if (c == KEY_UP) {
                while (cursor < len) vga_putchar(buffer[cursor++], COLOR_DEFAULT);
                if (hist_idx > 0) {
                    replace_input(buffer, &len, history[--hist_idx]);
                    cursor = len;
                }
            } else if (c == KEY_DOWN) {
                while (cursor < len) vga_putchar(buffer[cursor++], COLOR_DEFAULT);
                if (hist_idx < history_count) {
                    hist_idx++;
                    replace_input(buffer, &len,
                                  hist_idx == history_count ? "" : history[hist_idx]);
                    cursor = len;
                }
            } else if (c == '\t') {
                handle_tab(buffer, &len, &cursor);
            } else if (c >= 0x20 && c < 0x7F && len < CMD_MAX_LEN - 1) {
                for (int i = len; i > cursor; i--) buffer[i] = buffer[i - 1];
                buffer[cursor] = (char)c;
                buffer[++len] = '\0';
                for (int i = cursor; i < len; i++) vga_putchar(buffer[i], COLOR_DEFAULT);
                for (int i = len; i > cursor + 1; i--) vga_putchar('\b', COLOR_DEFAULT);
                cursor++;
            }
        }
    }
}
