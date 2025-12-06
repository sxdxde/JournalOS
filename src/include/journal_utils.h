#ifndef JOURNAL_UTILS_H
#define JOURNAL_UTILS_H

#include <stdint.h>

// Journal management helper functions

// Create a directory for a specific mood (e.g., "journal/happy/")
int create_directory(const char *mood);

// Create a new journal file in the mood directory
int create_file(const char *mood, const char *journal_name);

// Write data to a journal file
int write_file(const char *mood, const char *journal_name, const char *data,
               uint32_t size);

// Read data from a journal file
int read_file(const char *mood, const char *journal_name, char *buffer,
              uint32_t max_size);

// Simple text editor for creating/editing journal entries
// Returns the length of the final content
int simple_text_editor(char *buffer, uint32_t max_size,
                       const char *initial_content);

// Build a full journal path: journal/<mood>/<name>.txt
void build_journal_path(char *dest, const char *mood, const char *name);

#endif
