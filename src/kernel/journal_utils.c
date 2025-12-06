#include "../include/journal_utils.h"
#include "../include/josfs.h"
#include "../include/kernel.h"

// Build a full journal path: journal/<mood>/<name>.txt
void build_journal_path(char *dest, const char *mood, const char *name) {
  kstrcpy(dest, "journal/");
  kstrcat(dest, mood);
  kstrcat(dest, "/");
  kstrcat(dest, name);

  // Add .txt extension if not already present
  int has_extension = 0;
  const char *p = name;
  while (*p) {
    if (*p == '.') {
      has_extension = 1;
      break;
    }
    p++;
  }

  if (!has_extension) {
    kstrcat(dest, ".txt");
  }
}

// Create a directory for a specific mood (e.g., "journal/happy/")
int create_directory(const char *mood) {
  char path[64];

  // First ensure base "journal" directory exists
  if (josfs_create_dir("journal") < 0) {
    // Already exists or error - check if it exists
    if (!josfs_file_exists("journal")) {
      serial_print("ERROR: Could not create journal/ directory\r\n");
      return -1;
    }
  }

  // Now create the mood subdirectory
  kstrcpy(path, "journal/");
  kstrcat(path, mood);

  if (josfs_create_dir(path) < 0) {
    // Already exists or error
    if (!josfs_file_exists(path)) {
      serial_print("ERROR: Could not create mood directory: ");
      serial_print(path);
      serial_print("\r\n");
      return -1;
    }
  }

  return 0;
}

// Create a new journal file in the mood directory
int create_file(const char *mood, const char *journal_name) {
  // Ensure directory exists first
  if (create_directory(mood) < 0) {
    return -1;
  }

  char filepath[128];
  build_journal_path(filepath, mood, journal_name);

  // Create empty file by writing empty string
  if (josfs_write_file(filepath, "", 0) < 0) {
    serial_print("ERROR: Could not create file: ");
    serial_print(filepath);
    serial_print("\r\n");
    return -1;
  }

  return 0;
}

// Write data to a journal file
int write_file(const char *mood, const char *journal_name, const char *data,
               uint32_t size) {
  // Ensure directory exists first
  if (create_directory(mood) < 0) {
    return -1;
  }

  char filepath[128];
  build_journal_path(filepath, mood, journal_name);

  if (josfs_write_file(filepath, data, size) < 0) {
    serial_print("ERROR: Failed to write file\r\n");
    return -1;
  }

  return 0;
}

// Read data from a journal file
int read_file(const char *mood, const char *journal_name, char *buffer,
              uint32_t max_size) {
  char filepath[128];
  build_journal_path(filepath, mood, journal_name);

  int size = josfs_read_file(filepath, buffer, max_size);

  if (size < 0) {
    serial_print("ERROR: Could not read file: ");
    serial_print(filepath);
    serial_print("\r\n");
    return -1;
  }

  return size;
}

// Simple text editor for creating/editing journal entries
// This is a simplified version - the full editor is in ui/editor.c
int simple_text_editor(char *buffer, uint32_t max_size,
                       const char *initial_content) {
  // If there's initial content, copy it to buffer
  size_t len = 0;
  if (initial_content) {
    while (initial_content[len] && len < max_size - 1) {
      buffer[len] = initial_content[len];
      len++;
    }
    buffer[len] = '\0';
  }

  // For now, this is a placeholder
  // The actual text editing happens in ui_editor()
  // This function is here for future enhancements

  return (int)len;
}
