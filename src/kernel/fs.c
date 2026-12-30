#include "fs_internal.h"
#include "memory.h"
#include "vga.h"
#include "serial.h"

/* Untuk autocomplete Tab shell: daftar nama file yang diawali prefix */
int fs_prefix_list(const char* prefix, char out[][FS_MAX_NAME], int max) {
    int n = 0;
    for (int i = 0; i < FS_MAX_FILES && n < max; i++) {
        if (!fs_files[i].used) continue;
        int ok = 1;
        for (int j = 0; prefix[j] != '\0'; j++) {
            if (fs_files[i].name[j] != prefix[j]) {
                ok = 0;
                break;
            }
        }
        if (ok) fs_str_copy_n(out[n++], fs_files[i].name, FS_MAX_NAME);
    }
    return n;
}

int fs_sync(void) {
    if (write_superblock() != 0) return -1;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (save_slot(i) != 0) return -2;
    }
    return 0;
}

int fs_load(void) {
    struct fs_superblock sb;
    if (ata_read_sector(FS_SUPER_LBA, (unsigned char*)&sb) != 0) return -1;
    if (sb.magic != FS_MAGIC || sb.version != FS_VERSION) return -2;
    if (fat_load() != 0) return -3;

    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (fs_files[i].data) {
            kfree(fs_files[i].data);
            fs_files[i].data = 0;
        }
        fs_files[i].used = 0;
        fs_files[i].name[0] = '\0';
        fs_files[i].size = 0;
        fs_files[i].flags = 0;
        fs_files[i].first_block = FAT_EOC;

        struct fs_disk_meta meta;
        if (ata_read_sector(FS_META_LBA + (unsigned int)i,
                            (unsigned char*)&meta) != 0) {
            return -4;
        }
        if (!meta.used) continue;

        fs_files[i].used = 1;
        fs_files[i].flags = meta.flags;
        fs_files[i].first_block = meta.first_block;
        meta.name[FS_MAX_NAME - 1] = '\0';
        fs_str_copy_n(fs_files[i].name, meta.name, FS_MAX_NAME);

        unsigned int len = meta.size;
        if (len > FS_MAX_DATA) len = FS_MAX_DATA;
        if (len == 0) continue;

        char* buf = (char*)kmalloc(len + 1);
        if (!buf) return -5;

        unsigned int blk = meta.first_block;
        unsigned int offset = 0;
        while (offset < len && blk < FS_TOTAL_BLOCKS) {
            if (ata_read_sector(FS_DATA_START_LBA + blk, fs_sector_buf) != 0) {
                kfree(buf);
                return -6;
            }
            unsigned int chunk = len - offset;
            if (chunk > ATA_SECTOR_SIZE) chunk = ATA_SECTOR_SIZE;
            for (unsigned int j = 0; j < chunk; j++) {
                buf[offset + j] = (char)fs_sector_buf[j];
            }
            offset += chunk;
            blk = fs_fat_table[blk];
        }
        if (offset < len) {
            fs_mem_zero(buf + offset, len - offset);
        }
        buf[len] = '\0';
        fs_files[i].data = buf;
        fs_files[i].size = len;
    }
    return 0;
}

void fs_init(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        fs_files[i].used = 0;
        fs_files[i].name[0] = '\0';
        fs_files[i].data = 0;
        fs_files[i].size = 0;
        fs_files[i].flags = 0;
        fs_files[i].first_block = FAT_EOC;
    }

    if (fs_load() == 0) {
        serial_log("FS", "DiskFS v3 (Mini-FAT) dimuat dari disk.img");
    } else {
        serial_log("FS", "Format DiskFS v3 (Mini-FAT) pada disk.img");
        fs_mem_zero(fs_fat_table, sizeof(fs_fat_table));
        fat_save();
        fs_write("readme.txt", "Selamat datang di Zervok v1.0.0 (DiskFS v3 Mini-FAT)!");
        fs_sync();
    }
}

void fs_list(void) {
    int count = 0;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (fs_files[i].used) {
            vga_print("  ", COLOR_DEFAULT);
            vga_print(fs_files[i].name, COLOR_CYAN);
            vga_print(" (", COLOR_DEFAULT);
            vga_print_uint(fs_files[i].size, COLOR_GREEN);
            vga_print(" bytes)\n", COLOR_DEFAULT);
            count++;
        }
    }
    if (count == 0) vga_print("  (kosong)\n", COLOR_DEFAULT);
}

int fs_touch(const char* name) {
    if (name[0] == '\0') return -1;
    if (fs_find_file(name) >= 0) return 0;

    int slot = fs_find_free_slot();
    if (slot < 0) return -2;

    fs_files[slot].used = 1;
    fs_str_copy_n(fs_files[slot].name, name, FS_MAX_NAME);
    fs_files[slot].data = 0;
    fs_files[slot].size = 0;
    fs_files[slot].flags = 0;
    fs_files[slot].first_block = FAT_EOC;
    save_slot(slot);
    return 0;
}

int fs_write_bin(const char* name, const unsigned char* data, unsigned int size) {
    if (name[0] == '\0' || size > FS_MAX_DATA) return -1;

    int idx = fs_find_file(name);
    if (idx < 0) {
        idx = fs_find_free_slot();
        if (idx < 0) return -2;
        fs_files[idx].used = 1;
        fs_str_copy_n(fs_files[idx].name, name, FS_MAX_NAME);
        fs_files[idx].data = 0;
        fs_files[idx].size = 0;
        fs_files[idx].flags = 0;
        fs_files[idx].first_block = FAT_EOC;
    }

    char* buf = 0;
    if (size > 0) {
        buf = (char*)kmalloc(size + 1);
        if (!buf) return -3;
        for (unsigned int i = 0; i < size; i++) buf[i] = (char)data[i];
        buf[size] = '\0';
    }

    if (fs_files[idx].first_block != FAT_EOC) {
        fat_free_chain(fs_files[idx].first_block);
        fs_files[idx].first_block = FAT_EOC;
    }
    if (fs_files[idx].data) kfree(fs_files[idx].data);
    fs_files[idx].data = buf;
    fs_files[idx].size = size;

    unsigned int prev = FAT_EOC;
    unsigned int need = (size + ATA_SECTOR_SIZE - 1) / ATA_SECTOR_SIZE;
    int rc = 0;
    for (unsigned int s = 0; s < need; s++) {
        unsigned int cur = fat_alloc_block();
        if (cur == FAT_EOC) { rc = -4; break; }
        if (prev == FAT_EOC) fs_files[idx].first_block = (unsigned short)cur;
        else fs_fat_table[prev] = (unsigned short)cur;

        fs_mem_zero(fs_sector_buf, ATA_SECTOR_SIZE);
        unsigned int offset = s * ATA_SECTOR_SIZE;
        unsigned int chunk = size - offset;
        if (chunk > ATA_SECTOR_SIZE) chunk = ATA_SECTOR_SIZE;
        for (unsigned int i = 0; i < chunk; i++) {
            fs_sector_buf[i] = (unsigned char)fs_files[idx].data[offset + i];
        }
        if (ata_write_sector(FS_DATA_START_LBA + cur, fs_sector_buf) != 0) {
            rc = -5;
            break;
        }
        prev = cur;
    }

    if (rc != 0) {
        if (fs_files[idx].first_block != FAT_EOC) {
            fat_free_chain(fs_files[idx].first_block);
            fs_files[idx].first_block = FAT_EOC;
        }
        if (fs_files[idx].data) {
            kfree(fs_files[idx].data);
            fs_files[idx].data = 0;
        }
        fs_files[idx].size = 0;
    }

    fat_save();
    save_slot(idx);
    return rc;
}

int fs_write(const char* name, const char* content) {
    unsigned int len = fs_str_len(content);
    if (len >= FS_MAX_DATA) len = FS_MAX_DATA - 1;
    return fs_write_bin(name, (const unsigned char*)content, len);
}

int fs_read_bin(const char* name, unsigned char* out_buf, unsigned int max_size) {
    int idx = fs_find_file(name);
    if (idx < 0 || !fs_files[idx].data) return -1;

    unsigned int n = fs_files[idx].size;
    if (n > max_size) return -2;
    for (unsigned int i = 0; i < n; i++) out_buf[i] = (unsigned char)fs_files[idx].data[i];
    return (int)n;
}

int fs_cat(const char* name) {
    int idx = fs_find_file(name);
    if (idx < 0) return -1;
    if (fs_files[idx].data) vga_print(fs_files[idx].data, COLOR_DEFAULT);
    vga_putchar('\n', COLOR_DEFAULT);
    return 0;
}

int fs_rm(const char* name) {
    int idx = fs_find_file(name);
    if (idx < 0) return -1;

    fat_free_chain(fs_files[idx].first_block);
    fat_save();
    if (fs_files[idx].data) {
        kfree(fs_files[idx].data);
        fs_files[idx].data = 0;
    }
    fs_files[idx].used = 0;
    fs_files[idx].name[0] = '\0';
    fs_files[idx].size = 0;
    fs_files[idx].flags = 0;
    fs_files[idx].first_block = FAT_EOC;
    save_slot(idx);
    return 0;
}

int fs_set_flags(const char* name, unsigned int flags) {
    int idx = fs_find_file(name);
    if (idx < 0) return -1;
    fs_files[idx].flags = flags;
    save_slot(idx);
    return 0;
}

unsigned int fs_get_flags(const char* name) {
    int idx = fs_find_file(name);
    if (idx < 0) return 0;
    return fs_files[idx].flags;
}
