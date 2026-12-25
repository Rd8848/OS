#ifndef FAT_H
#define FAT_H

#include "common.h"

#define SECTOR_SIZE 512
#define ROOT_ENTRIES 224
#define FAT_SIZE_SECTORS 9
#define RESERVED_SECTORS 1
#define NUM_FATS 2

#define FAT1_START_SECTOR RESERVED_SECTORS
#define FAT2_START_SECTOR (FAT1_START_SECTOR + FAT_SIZE_SECTORS)
#define ROOT_DIR_START_SECTOR (FAT2_START_SECTOR + FAT_SIZE_SECTORS)
#define ROOT_DIR_SECTORS ((ROOT_ENTRIES * 32 + SECTOR_SIZE - 1) / SECTOR_SIZE)
#define DATA_START_SECTOR (ROOT_DIR_START_SECTOR + ROOT_DIR_SECTORS)

typedef struct __attribute__((packed)) {
    uint8_t DIR_Name[11];
    uint8_t DIR_Attr;
    uint8_t DIR_NTRes;
    uint8_t DIR_CrtTimeTenth;
    uint16_t DIR_CrtTime;
    uint16_t DIR_CrtDate;
    uint16_t DIR_LstAccDate;
    uint16_t DIR_FstClusHI;
    uint16_t DIR_WrtTime;
    uint16_t DIR_WrtDate;
    uint16_t DIR_FstClusLO;
    uint32_t DIR_FileSize;
} DirEntry;

#define MAX_GLOBAL_FILES 32

struct FileDescription {
    int used;
    int ref_count;
    uint32_t start_cluster;
    uint32_t curr_cluster;
    uint32_t curr_pos;
    uint32_t file_size;
};

void fat_init();
int fat_open(const char *path);
int fat_read(int fd, void *buf, uint32_t count);
int fat_close(int fd);

#endif
