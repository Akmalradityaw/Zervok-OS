#include "fs_internal.h"

struct fs_file fs_files[FS_MAX_FILES];
unsigned char fs_sector_buf[ATA_SECTOR_SIZE];
unsigned short fs_fat_table[FS_TOTAL_BLOCKS];

unsigned int fs_str_len(const char* s) {
    unsigned int len = 0;
    while (s[len] != '\0') len++;
    return len;
}

int fs_str_eq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

void fs_str_copy_n(char* dst, const char* src, unsigned int max_len) {
    unsigned int i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void fs_mem_zero(void* ptr, unsigned int len) {
    unsigned char* p = (unsigned char*)ptr;
    for (unsigned int i = 0; i < len; i++) p[i] = 0;
}

int fs_find_file(const char* name) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (fs_files[i].used && fs_str_eq(fs_files[i].name, name)) return i;
    }
    return -1;
}

int fs_find_free_slot(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!fs_files[i].used) return i;
    }
    return -1;
}

/* shortcut: penulisan tak atomik; power loss di tengah fs_write_bin bisa membuat meta, FAT, dan data tidak konsisten. */
int fat_load(void) {
    return ata_read_sectors(FS_FAT_LBA, FS_FAT_SECTORS, (unsigned char*)fs_fat_table);
}

int fat_save(void) {
    return ata_write_sectors(FS_FAT_LBA, FS_FAT_SECTORS, (const unsigned char*)fs_fat_table);
}

unsigned short fat_alloc_block(void) {
    for (unsigned int i = 0; i < FS_TOTAL_BLOCKS; i++) {
        if (fs_fat_table[i] == FAT_FREE) {
            fs_fat_table[i] = FAT_EOC;
            return (unsigned short)i;
        }
    }
    return FAT_EOC;
}

void fat_free_chain(unsigned short start) {
    unsigned int blk = start;
    unsigned int guard = 0;
    while (blk != FAT_EOC && blk < FS_TOTAL_BLOCKS) {
        unsigned int next = fs_fat_table[blk];
        fs_fat_table[blk] = FAT_FREE;
        blk = next;
        if (++guard > FS_TOTAL_BLOCKS) break; /* rantai korup berputar */
    }
}

int save_slot(int idx) {
    struct fs_disk_meta meta;
    fs_mem_zero(&meta, sizeof(meta));

    if (fs_files[idx].used) {
        meta.used = 1;
        meta.size = fs_files[idx].size;
        meta.flags = fs_files[idx].flags;
        meta.first_block = fs_files[idx].first_block;
        fs_str_copy_n(meta.name, fs_files[idx].name, FS_MAX_NAME);
    } else {
        meta.first_block = FAT_EOC;
    }

    return ata_write_sector(FS_META_LBA + (unsigned int)idx,
                            (const unsigned char*)&meta);
}

int write_superblock(void) {
    struct fs_superblock sb;
    fs_mem_zero(&sb, sizeof(sb));
    sb.magic = FS_MAGIC;
    sb.version = FS_VERSION;
    return ata_write_sector(FS_SUPER_LBA, (const unsigned char*)&sb);
}
