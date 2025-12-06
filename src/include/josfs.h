#ifndef JOSFS_H
#define JOSFS_H

#include <stdint.h>

#define JOSFS_BLOCK_SIZE 512
#define JOSFS_MAX_ENTRIES 100     // Reduced for simplicity
#define JOSFS_ENTRY_BLOCKS 8      // 8 blocks = 4KB per entry
#define JOSFS_MAX_ENTRY_SIZE 4096 // 4KB max per journal entry
#define JOSFS_NAME_LEN 48
#define JOSFS_MAGIC 0x4A4F5346 // "JOSF"
#define JOSFS_INDEX_BLOCKS 8   // Blocks for index table
#define JOSFS_DATA_START 9     // Data starts at block 9

typedef enum { JOSFS_FILE = 0, JOSFS_DIR = 1 } josfs_entry_type_t;

// Simple file entry structure
typedef struct {
  char name[JOSFS_NAME_LEN];
  uint32_t start_block;
  uint32_t size;
  uint8_t type; // 0=file, 1=directory
  uint8_t used;
} __attribute__((packed)) josfs_entry_t;

typedef struct {
  uint32_t magic;
  uint32_t total_blocks;
  uint32_t index_blocks;
  uint32_t data_start;
} __attribute__((packed)) josfs_superblock_t;

// File system operations
void josfs_init(void);
int josfs_format(void);
int josfs_create_dir(const char *path);
int josfs_write_file(const char *path, const char *data, uint32_t size);
int josfs_read_file(const char *path, char *buffer, uint32_t max_size);
int josfs_list_dir(const char *path, char entries[][JOSFS_NAME_LEN],
                   int max_entries);
int josfs_file_exists(const char *path);

#endif
