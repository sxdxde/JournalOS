#include "../include/josfs.h"
#include "../include/kernel.h"
#include "../include/keyboard.h"
#include "../include/ui.h"
#include "../include/vga.h"

#define READER_BUFFER_ADDR 0x500000

void ui_reader(const char *mood) {
  // If mood is NULL, prompt user to select mood first
  char selected_mood[16];

  if (mood == NULL) {
    vga_clear_screen();
    vga_set_color(VGA_YELLOW, VGA_BLACK);

    vga_set_cursor(18, 2);
    vga_print("SELECT MOOD TO VIEW ENTRIES");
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
  vga_print("JOURNAL ENTRIES");
  if (mood) {
    vga_print(" - ");
    vga_print(mood);
  }
  vga_set_cursor(0, 1);
  vga_set_color(VGA_CYAN, VGA_BLACK);
  for (int i = 0; i < VGA_WIDTH; i++) {
    vga_putchar('-');
  }

  // List entries from mood-specific directory: journal/<mood>/
  char entries[32][JOSFS_NAME_LEN];
  char mood_dir[64];
  kstrcpy(mood_dir, "journal/");
  kstrcat(mood_dir, mood);

  int count = josfs_list_dir(mood_dir, entries, 32);

  vga_set_color(VGA_WHITE, VGA_BLACK);

  if (count == 0) {
    vga_set_cursor(15, 10);
    vga_print("No journal entries found for this mood.");
    vga_set_cursor(15, 12);
    vga_print("Press any key to return to menu...");
    keyboard_clear_buffer();
    keyboard_getchar();
    return;
  }

  // Display entries
  vga_set_cursor(0, 3);
  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
  vga_print("Found ");
  char count_str[3];
  count_str[0] = '0' + (count / 10);
  count_str[1] = '0' + (count % 10);
  count_str[2] = '\0';
  if (count < 10) {
    vga_putchar(count_str[1]);
  } else {
    vga_print(count_str);
  }
  vga_print(" entries:");
  vga_newline();
  vga_newline();

  vga_set_color(VGA_WHITE, VGA_BLACK);
  for (int i = 0; i < count && i < 15; i++) {
    vga_print("  [");
    char num[3];
    num[0] = '0' + (i / 10);
    num[1] = '0' + (i % 10);
    num[2] = '\0';
    if (num[0] == '0' && i < 10) {
      vga_print(" ");
      vga_putchar(num[1]);
    } else {
      vga_print(num);
    }
    vga_print("] ");
    vga_print(entries[i]);
    vga_newline();
  }

  vga_set_cursor(0, 20);
  vga_set_color(VGA_CYAN, VGA_BLACK);
  for (int i = 0; i < VGA_WIDTH; i++) {
    vga_putchar('-');
  }
  vga_set_cursor(0, 21);
  vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
  vga_print("Enter number to read (0-");
  char max_str[3];
  max_str[0] = '0' + ((count - 1) / 10);
  max_str[1] = '0' + ((count - 1) % 10);
  max_str[2] = '\0';
  if (max_str[0] == '0') {
    vga_putchar(max_str[1]);
  } else {
    vga_print(max_str);
  }
  vga_print(") or Q to return: ");

  keyboard_clear_buffer();

  char input[3];
  int input_len = 0;

  while (1) {
    char c = keyboard_getchar();

    if (c >= 'A' && c <= 'Z') {
      c = c - 'A' + 'a';
    }

    if (c == 'q') {
      return;
    }

    if (c >= '0' && c <= '9' && input_len < 2) {
      input[input_len++] = c;
      vga_putchar(c);
    }

    if (c == '\n' && input_len > 0) {
      input[input_len] = '\0';
      int selection = 0;
      for (int i = 0; i < input_len; i++) {
        selection = selection * 10 + (input[i] - '0');
      }

      if (selection >= 0 && selection < count) {
        // Read and display the entry from mood directory
        char filepath[128];
        kstrcpy(filepath, "journal/");
        kstrcat(filepath, mood);
        kstrcat(filepath, "/");
        kstrcat(filepath, entries[selection]);

        vga_clear_screen();
        vga_set_color(VGA_YELLOW, VGA_BLACK);
        vga_set_cursor(0, 0);
        vga_print("Reading: ");
        vga_print(entries[selection]);
        vga_set_cursor(0, 1);
        vga_set_color(VGA_CYAN, VGA_BLACK);
        for (int i = 0; i < VGA_WIDTH; i++) {
          vga_putchar('-');
        }
        vga_newline();

        // Show loading message
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        vga_print("Loading file...");
        vga_newline();

        char *file_buffer = (char *)READER_BUFFER_ADDR;
        kmemset(file_buffer, 0, 8192);
        int size = josfs_read_file(filepath, file_buffer, 8192);

        // Clear the "Loading..." message
        vga_set_cursor(0, 3);
        for (int i = 0; i < 80; i++) {
          vga_putchar(' ');
        }
        vga_set_cursor(0, 3);

        if (size > 0) {
          file_buffer[size] = '\0'; // Null terminate

          // Show file size info
          vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
          vga_print("File size: ");
          char size_str[6];
          size_str[0] = '0' + (size / 1000) % 10;
          size_str[1] = '0' + (size / 100) % 10;
          size_str[2] = '0' + (size / 10) % 10;
          size_str[3] = '0' + size % 10;
          size_str[4] = ' ';
          size_str[5] = '\0';
          vga_print(size_str);
          vga_print("bytes");
          vga_newline();
          vga_set_color(VGA_CYAN, VGA_BLACK);
          for (int i = 0; i < VGA_WIDTH; i++) {
            vga_putchar('-');
          }
          vga_newline();

          // Display content with smart coloring
          // Format: [timestamp]\nMood: X\n<content>\n<<END>>
          // White for metadata, Yellow for actual content

          vga_set_color(VGA_WHITE, VGA_BLACK);
          int in_content =
              0; // 0=timestamp, 1=mood line, 2=content, 3=end marker
          int line_start = 1;

          for (int i = 0; i < size; i++) {
            unsigned char ch = (unsigned char)file_buffer[i];

            // Detect section transitions
            if (ch == '\n') {
              vga_newline();
              line_start = 1;

              // Check if next line starts content or end marker
              if (i + 1 < size) {
                if (in_content == 1) {
                  // After mood line, content starts
                  in_content = 2;
                  vga_set_color(VGA_YELLOW, VGA_BLACK);
                } else if (file_buffer[i + 1] == '<' && i + 6 < size &&
                           file_buffer[i + 2] == '<' &&
                           file_buffer[i + 3] == 'E') {
                  // <<END>> detected
                  in_content = 3;
                  vga_set_color(VGA_WHITE, VGA_BLACK);
                }
              }
              continue;
            }

            // Detect mood line at start
            if (line_start && ch == 'M' && i + 5 < size &&
                file_buffer[i + 1] == 'o' && file_buffer[i + 2] == 'o' &&
                file_buffer[i + 3] == 'd' && file_buffer[i + 4] == ':') {
              in_content = 1;
              vga_set_color(VGA_WHITE, VGA_BLACK);
            }

            line_start = 0;

            if (ch == '\t') {
              vga_print("    ");
            } else if (ch == '\r') {
              continue;
            } else if (ch >= 32 && ch <= 126) {
              vga_putchar(ch);
            }
          }

        } else {
          serial_print("READER: File empty or read failed\r\n");
          vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
          vga_print("Error: Could not read file or file is empty.");
          vga_newline();
          vga_print("File size returned: 0 bytes");
        }

        vga_set_cursor(0, 24);
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
        vga_print("Press any key to return...");
        keyboard_clear_buffer();
        keyboard_getchar();
        return;
      }

      // Invalid selection, return to menu
      return;
    }

    if (c == '\b' && input_len > 0) {
      input_len--;
      uint8_t x = vga_get_cursor_x();
      uint8_t y = vga_get_cursor_y();
      vga_set_cursor(x - 1, y);
      vga_putchar(' ');
      vga_set_cursor(x - 1, y);
    }
  }
}
