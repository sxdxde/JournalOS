#include "../include/josfs.h"
#include "../include/kernel.h"
#include "../include/vga.h"

extern void disk_read_sector(uint32_t lba, uint8_t *buffer);
extern void disk_write_sector(uint32_t lba, const uint8_t *buffer);

static josfs_superblock_t superblock;
static josfs_entry_t entries[JOSFS_MAX_ENTRIES];
static uint8_t block_buffer[JOSFS_BLOCK_SIZE] __attribute__((aligned(2)));

void josfs_init(void) {
  // Read superblock
  disk_read_sector(0, (uint8_t *)&superblock);

  // Check if filesystem is formatted
  if (superblock.magic != JOSFS_MAGIC) {
    josfs_format();
  }

  //  Read index table
  for (int i = 0; i < JOSFS_MAX_ENTRIES;
       i += (JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t))) {
    int block = 1 + (i * sizeof(josfs_entry_t)) / JOSFS_BLOCK_SIZE;
    disk_read_sector(block, block_buffer);
    int entries_in_block = JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t);
    kmemcpy(&entries[i], block_buffer,
            entries_in_block * sizeof(josfs_entry_t));
  }

  // Note: Using fixed allocation, each entry at: JOSFS_DATA_START + (idx *
  // JOSFS_ENTRY_BLOCKS)
}

static void save_index_table(void) {
  for (int i = 0; i < JOSFS_MAX_ENTRIES;
       i += (JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t))) {
    int block = 1 + (i * sizeof(josfs_entry_t)) / JOSFS_BLOCK_SIZE;
    kmemset(block_buffer, 0, JOSFS_BLOCK_SIZE);
    int entries_in_block = JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t);
    kmemcpy(block_buffer, &entries[i],
            entries_in_block * sizeof(josfs_entry_t));
    disk_write_sector(block, block_buffer);
  }
}

static int find_free_entry(void) {
  for (int i = 0; i < JOSFS_MAX_ENTRIES; i++) {
    if (!entries[i].used) {
      return i;
    }
  }
  return -1;
}

static int find_entry(const char *name) {
  for (int i = 0; i < JOSFS_MAX_ENTRIES; i++) {
    if (entries[i].used && kstrcmp(entries[i].name, name) == 0) {
      return i;
    }
  }
  return -1;
}

// Fixed allocation: entry at index N starts at block: JOSFS_DATA_START + (N *
// JOSFS_ENTRY_BLOCKS)
static uint32_t get_entry_start_block(int entry_idx) {
  return JOSFS_DATA_START + (entry_idx * JOSFS_ENTRY_BLOCKS);
}

int josfs_create_dir(const char *path) {
  if (find_entry(path) >= 0) {
    return 0; // Already exists
  }

  int idx = find_free_entry();
  if (idx < 0) {
    return -1; // No free entries
  }

  kstrncpy(entries[idx].name, path, JOSFS_NAME_LEN - 1);
  entries[idx].type = JOSFS_DIR;
  entries[idx].used = 1;
  entries[idx].size = 0;
  entries[idx].start_block = 0;

  save_index_table();
  return 0;
}

int josfs_format(void) {
  // Initialize superblock
  superblock.magic = JOSFS_MAGIC;
  superblock.total_blocks = 32768; // 16MB / 512 bytes
  superblock.index_blocks = JOSFS_INDEX_BLOCKS;
  superblock.data_start = JOSFS_DATA_START;

  // Write superblock
  disk_write_sector(0, (uint8_t *)&superblock);

  // Clear index table
  kmemset(entries, 0, sizeof(entries));

  // Write index table
  for (int i = 0; i < JOSFS_MAX_ENTRIES;
       i += (JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t))) {
    int block = 1 + (i * sizeof(josfs_entry_t)) / JOSFS_BLOCK_SIZE;
    kmemset(block_buffer, 0, JOSFS_BLOCK_SIZE);
    int entries_in_block = JOSFS_BLOCK_SIZE / sizeof(josfs_entry_t);
    kmemcpy(block_buffer, &entries[i],
            entries_in_block * sizeof(josfs_entry_t));
    disk_write_sector(block, block_buffer);
  }

  // Create base journal directory (mood subdirectories created on demand)
  josfs_create_dir("journal");

  return 0;
}

int josfs_write_file(const char *path, const char *data, uint32_t size) {
  int idx = find_entry(path);

  // Enforce max size
  if (size > JOSFS_MAX_ENTRY_SIZE) {
    size = JOSFS_MAX_ENTRY_SIZE;
  }

  if (idx < 0) {
    // Create new file
    idx = find_free_entry();
    if (idx < 0) {
      return -1;
    }

    kstrncpy(entries[idx].name, path, JOSFS_NAME_LEN - 1);
    entries[idx].name[JOSFS_NAME_LEN - 1] = '\0';
    entries[idx].type = JOSFS_FILE;
    entries[idx].used = 1;
    entries[idx].start_block = get_entry_start_block(idx);
  }

  // Always update size
  entries[idx].size = size;

  // Write data in fixed JOSFS_ENTRY_BLOCKS blocks
  for (uint32_t i = 0; i < JOSFS_ENTRY_BLOCKS; i++) {
    kmemset(block_buffer, 0, JOSFS_BLOCK_SIZE);

    // Copy data if within size
    uint32_t offset = i * JOSFS_BLOCK_SIZE;
    if (offset < size) {
      uint32_t copy_size = (size - offset) > JOSFS_BLOCK_SIZE ? JOSFS_BLOCK_SIZE
                                                              : (size - offset);
      kmemcpy(block_buffer, data + offset, copy_size);
    }

    disk_write_sector(entries[idx].start_block + i, block_buffer);
  }

  save_index_table();
  return 0;
}

int josfs_read_file(const char *path, char *buffer, uint32_t max_size) {
  int idx = find_entry(path);

  if (idx < 0 || entries[idx].type != JOSFS_FILE) {
    return -1;
  }

  uint32_t read_size =
      entries[idx].size < max_size ? entries[idx].size : max_size;
  uint32_t blocks_to_read =
      (read_size + JOSFS_BLOCK_SIZE - 1) / JOSFS_BLOCK_SIZE;

  // Ensure we don't exceed allocated blocks
  if (blocks_to_read > JOSFS_ENTRY_BLOCKS) {
    blocks_to_read = JOSFS_ENTRY_BLOCKS;
  }

  for (uint32_t i = 0; i < blocks_to_read; i++) {
    disk_read_sector(entries[idx].start_block + i, block_buffer);

    uint32_t offset = i * JOSFS_BLOCK_SIZE;
    uint32_t copy_size = (read_size - offset) > JOSFS_BLOCK_SIZE
                             ? JOSFS_BLOCK_SIZE
                             : (read_size - offset);
    kmemcpy(buffer + offset, block_buffer, copy_size);
  }

  return read_size;
}

// Removed josfs_append_file - not needed for simplified journal storage

int josfs_list_dir(const char *path, char entries_out[][JOSFS_NAME_LEN],
                   int max_entries) {
  int count = 0;
  size_t path_len = kstrlen(path);

  for (int i = 0; i < JOSFS_MAX_ENTRIES && count < max_entries; i++) {
    if (!entries[i].used)
      continue;

    // Check if entry is in this directory
    if (kstrncmp(entries[i].name, path, path_len) == 0) {
      // Ensure it's a real subdirectory/file, not just a prefix match
      if (entries[i].name[path_len] != '\0' &&
          entries[i].name[path_len] != '/') {
        continue;
      }

      const char *subpath = entries[i].name + path_len;
      if (*subpath == '/')
        subpath++;

      // Only include direct children (no subdirectories)
      const char *slash = subpath;
      while (*slash && *slash != '/')
        slash++;

      if (*slash == '\0' && *subpath != '\0') {
        // Safely copy with bounds checking
        size_t len = kstrlen(subpath);
        if (len >= JOSFS_NAME_LEN) {
          len = JOSFS_NAME_LEN - 1;
        }
        kmemcpy(entries_out[count], subpath, len);
        entries_out[count][len] = '\0';
        count++;
      }
    }
  }

  return count;
}

int josfs_file_exists(const char *path) { return find_entry(path) >= 0; }
