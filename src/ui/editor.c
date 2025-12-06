#include "../include/journal_utils.h"
#include "../include/kernel.h"
#include "../include/keyboard.h"
#include "../include/rtc.h"
#include "../include/ui.h"
#include "../include/vga.h"

#define MAX_ENTRY_SIZE 8192
#define MAX_NAME_LENGTH 32
#define EDITOR_BUFFER_ADDR 0x300000
#define FULLENTRY_BUFFER_ADDR 0x400000

void ui_editor(const char *mood) {
  // If mood is NULL, prompt user to select mood first
  char selected_mood[16];

  if (mood == NULL) {
    vga_clear_screen();
    vga_set_color(VGA_YELLOW, VGA_BLACK);

    vga_set_cursor(20, 2);
    vga_print("SELECT MOOD FOR ENTRY");
    vga_set_cursor(0, 3);
    vga_set_color(VGA_CYAN, VGA_BLACK);
    for (int i = 0; i < VGA_WIDTH; i++) {
      vga_putchar('-');
    }

    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_set_cursor(25, 6);
    vga_print("[1] Happy");
    vga_set_cursor(25, 7);
    vga_print("[2] Sad");
    vga_set_cursor(25, 8);
    vga_print("[3] Angry");
    vga_set_cursor(25, 9);
    vga_print("[4] Grateful");
    vga_set_cursor(25, 10);
    vga_print("[5] Thoughtful");

    vga_set_cursor(0, 12);
    vga_set_color(VGA_CYAN, VGA_BLACK);
    for (int i = 0; i < VGA_WIDTH; i++) {
      vga_putchar('-');
    }
    vga_set_cursor(20, 13);
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_print("Press a number to select");

    keyboard_clear_buffer();
    while (1) {
      char c = keyboard_getchar();

      switch (c) {
      case '1':
        kstrcpy(selected_mood, "happy");
        mood = selected_mood;
        goto mood_selected;
      case '2':
        kstrcpy(selected_mood, "sad");
        mood = selected_mood;
        goto mood_selected;
      case '3':
        kstrcpy(selected_mood, "angry");
        mood = selected_mood;
        goto mood_selected;
      case '4':
        kstrcpy(selected_mood, "grateful");
        mood = selected_mood;
        goto mood_selected;
      case '5':
        kstrcpy(selected_mood, "thoughtful");
        mood = selected_mood;
        goto mood_selected;
      }
    }
  }

mood_selected:
  vga_clear_screen();
  vga_set_color(VGA_YELLOW, VGA_BLACK);

  vga_set_cursor(20, 0);
  vga_print("NEW JOURNAL ENTRY");
  vga_set_cursor(0, 1);
  vga_set_color(VGA_CYAN, VGA_BLACK);
  for (int i = 0; i < VGA_WIDTH; i++) {
    vga_putchar('-');
  }

  // Prompt for entry name
  vga_set_cursor(0, 3);
  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
  vga_print("Give your entry a name (or press ENTER for timestamp):");
  vga_newline();
  vga_set_color(VGA_WHITE, VGA_BLACK);
  vga_print("> ");

  // Get entry name from user
  char entry_name[MAX_NAME_LENGTH];
  int name_len = 0;

  keyboard_clear_buffer();

  while (1) {
    char c = keyboard_getchar();

    if (c == '\n') {
      break;
    }

    if (c == '\b') {
      if (name_len > 0) {
        name_len--;
        uint8_t x = vga_get_cursor_x();
        uint8_t y = vga_get_cursor_y();
        if (x > 0) {
          vga_set_cursor(x - 1, y);
          vga_putchar(' ');
          vga_set_cursor(x - 1, y);
        }
      }
      continue;
    }

    // Only accept printable characters (no special chars for filename safety)
    if (c >= 32 && c <= 126 && name_len < MAX_NAME_LENGTH - 1) {
      entry_name[name_len++] = c;
      vga_putchar(c);
    }
  }
  entry_name[name_len] = '\0';

  // Clear screen for actual entry
  vga_clear_screen();
  vga_set_color(VGA_YELLOW, VGA_BLACK);

  if (name_len > 0) {
    vga_set_cursor(10, 0);
    vga_print("Entry: ");
    vga_print(entry_name);
    vga_print(" - Press ESC to save");
  } else {
    vga_set_cursor(12, 0);
    vga_print("NEW ENTRY - Press ESC to save");
  }

  vga_set_cursor(0, 1);
  vga_set_color(VGA_CYAN, VGA_BLACK);
  for (int i = 0; i < VGA_WIDTH; i++) {
    vga_putchar('-');
  }

  // Get timestamp
  char timestamp[32];
  rtc_get_timestamp(timestamp);

  vga_set_cursor(0, 2);
  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
  vga_print("[");
  vga_print(timestamp);
  vga_print("]");
  vga_newline();

  vga_set_color(VGA_WHITE, VGA_BLACK);

  // Use static arrays instead of memory addresses
  static char entry_buffer[MAX_ENTRY_SIZE];
  static char full_entry[MAX_ENTRY_SIZE];

  kmemset(entry_buffer, 0, MAX_ENTRY_SIZE);
  int entry_len = 0;

  keyboard_clear_buffer();

  while (1) {
    char c = keyboard_getchar();

    if (c == 0x1B) { // ESC key (scancode 0x01 mapped to 0x1B won't work, need
                     // raw ESC)
      break;
    }

    // Check for special control - we'll use Ctrl+S (save and exit) instead
    // For simplicity, let's make any non-printable except newline/backspace
    // exit
    if (c < 32 && c != '\n' && c != '\b' && c != '\t') {
      if (c == 19) { // Ctrl+S approximation - actually we'll just use a timeout
                     // or special key
        // For now, let's use Ctrl+D (0x04) as save
        if (entry_len > 0)
          break;
      }
      continue;
    }

    if (c == '\b') {
      if (entry_len > 0) {
        entry_len--;
        // Move cursor back
        uint8_t x = vga_get_cursor_x();
        uint8_t y = vga_get_cursor_y();
        if (x > 0) {
          vga_set_cursor(x - 1, y);
        } else if (y > 2) {
          vga_set_cursor(VGA_WIDTH - 1, y - 1);
        }
        vga_putchar(' ');
        x = vga_get_cursor_x();
        y = vga_get_cursor_y();
        if (x > 0) {
          vga_set_cursor(x - 1, y);
        } else if (y > 2) {
          vga_set_cursor(VGA_WIDTH - 1, y - 1);
        }
      }
      continue;
    }

    if (entry_len < MAX_ENTRY_SIZE - 1) {
      entry_buffer[entry_len++] = c;
      vga_putchar(c);
    }
  }

  entry_buffer[entry_len] = '\0';

  if (entry_len > 0) {
    // Create filename with mood-based directory structure
    // Format: journal/<mood>/<name>.txt
    char journal_name[MAX_NAME_LENGTH];

    // Use custom name if provided, otherwise use timestamp
    if (name_len > 0) {
      // Sanitize the entry name for use as filename
      int j = 0;
      for (int i = 0; i < name_len && entry_name[i]; i++) {
        char c = entry_name[i];
        // Replace spaces and special chars with underscores
        if (c == ' ' || c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
          journal_name[j++] = '_';
        } else {
          journal_name[j++] = c;
        }
      }
      journal_name[j] = '\0';
    } else {
      // Use timestamp as filename
      // Simplify timestamp for filename (replace spaces and colons)
      int j = 0;
      for (int i = 0; timestamp[i]; i++) {
        if (timestamp[i] == ' ') {
          journal_name[j++] = '_';
        } else if (timestamp[i] == ':') {
          journal_name[j++] = '-';
        } else {
          journal_name[j++] = timestamp[i];
        }
      }
      journal_name[j] = '\0';
    }

    // Create full entry with timestamp header (using static array declared
    // above)
    kmemset(full_entry, 0, MAX_ENTRY_SIZE);
    kstrcpy(full_entry, "[");
    kstrcat(full_entry, timestamp);
    kstrcat(full_entry, "]\nMood: ");
    kstrcat(full_entry, mood);
    kstrcat(full_entry, "\n");
    kstrcat(full_entry, entry_buffer);
    kstrcat(full_entry, "\n<<END>>\n");

    int len = kstrlen(full_entry);

    // Use helper function to write to mood-based directory
    if (write_file(mood, journal_name, full_entry, len) < 0) {
      vga_set_cursor(0, 24);
      vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
      vga_print("ERROR: Failed to save entry! Press any key...");
      keyboard_clear_buffer();
      keyboard_getchar();
      return;
    }

    vga_set_cursor(0, 24);
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_print("Journal entry saved! Press any key to continue...");
    keyboard_clear_buffer();
    keyboard_getchar();
  }
}
