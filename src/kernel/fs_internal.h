#ifndef FS_INTERNAL_H
#define FS_INTERNAL_H

#include "fs.h"
#include "ata.h"

#define FS_SUPER_LBA   2u
#define FS_META_LBA    3u
#define FS_MAGIC       0x4D594F53u /* "MYOS" - dipertahankan untuk identitas magic */

struct fs_superblock {
    unsigned int magic;
    unsigned int version;
    unsigned char pad[ATA_SECTOR_SIZE - 8];
} __attribute__((packed));

/* first_block: indeks blok relatif 0..511, FAT_EOC (0xFFFF) = kosong / 0 byte */
struct fs_disk_meta {
    unsigned int used;
    unsigned int size;
    char name[FS_MAX_NAME];
    unsigned int flags;
    unsigned short first_block;
    unsigned char pad[ATA_SECTOR_SIZE - 14 - FS_MAX_NAME];
} __attribute__((packed));

struct fs_file {
    int used;
    unsigned int flags;
    char name[FS_MAX_NAME];
    char* data;
    unsigned int size;
    unsigned short first_block;
};

extern struct fs_file fs_files[FS_MAX_FILES];
extern unsigned char fs_sector_buf[ATA_SECTOR_SIZE];
extern unsigned short fs_fat_table[FS_TOTAL_BLOCKS];

unsigned int fs_str_len(const char* s);
int fs_str_eq(const char* a, const char* b);
void fs_str_copy_n(char* dst, const char* src, unsigned int max_len);
void fs_mem_zero(void* ptr, unsigned int len);
int fs_find_file(const char* name);
int fs_find_free_slot(void);
int fat_load(void);
int fat_save(void);
unsigned short fat_alloc_block(void);
void fat_free_chain(unsigned short start);
int save_slot(int idx);
int write_superblock(void);

#endif
