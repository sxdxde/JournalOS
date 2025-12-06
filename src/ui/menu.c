#include "../include/josfs.h"
#include "../include/kernel.h"
#include "../include/keyboard.h"
#include "../include/rtc.h"
#include "../include/ui.h"
#include "../include/vga.h"

char current_mood[16] = "happy";

static void draw_line(void) {
  vga_set_color(VGA_CYAN, VGA_BLACK);
  for (int i = 0; i < VGA_WIDTH; i++) {
    vga_putchar('-');
  }
}

// Get greeting based on time of day
static const char *get_greeting(void) {
  rtc_time_t time;
  rtc_get_time(&time);

  if (time.hour >= 5 && time.hour < 12) {
    return "Good Morning";
  } else if (time.hour >= 12 && time.hour < 18) {
    return "Good Afternoon";
  } else if (time.hour >= 18 && time.hour < 22) {
    return "Good Evening";
  } else {
    return "Good Night";
  }
}

// Count entries and mood distribution
typedef struct {
  int total;
  int happy;
  int sad;
  int angry;
  int grateful;
  int thoughtful;
} entry_stats_t;

static void get_entry_stats(entry_stats_t *stats) {
  kmemset(stats, 0, sizeof(entry_stats_t));

  const char *moods[] = {"happy", "sad", "angry", "grateful", "thoughtful"};

  for (int m = 0; m < 5; m++) {
    char dir_path[64];
    kstrcpy(dir_path, "journal/");
    kstrcat(dir_path, moods[m]);

    char entries[32][JOSFS_NAME_LEN];
    int count = josfs_list_dir(dir_path, entries, 32);

    stats->total += count;

    switch (m) {
    case 0:
      stats->happy = count;
      break;
    case 1:
      stats->sad = count;
      break;
    case 2:
      stats->angry = count;
      break;
    case 3:
      stats->grateful = count;
      break;
    case 4:
      stats->thoughtful = count;
      break;
    }
  }
}

// Draw a simple bar for mood distribution
static void draw_mood_bar(const char *emoji, const char *label, int count,
                          int total, int y_pos) {
  vga_set_cursor(2, y_pos);
  vga_set_color(VGA_WHITE, VGA_BLACK);
  vga_print(emoji);
  vga_print(" ");
  vga_print(label);

  // Calculate percentage
  int percentage = total > 0 ? (count * 100) / total : 0;

  // Draw bar (max 10 chars wide)
  vga_set_cursor(18, y_pos);
  vga_set_color(VGA_CYAN, VGA_BLACK);
  vga_putchar('[');

  int filled = percentage / 10;
  for (int i = 0; i < 10; i++) {
    if (i < filled) {
      vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
      vga_putchar('#');
    } else {
      vga_set_color(VGA_DARK_GREY, VGA_BLACK);
      vga_putchar('-');
    }
  }

  vga_set_color(VGA_CYAN, VGA_BLACK);
  vga_putchar(']');

  // Show percentage
  vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
  vga_putchar(' ');
  if (percentage < 10)
    vga_putchar(' ');
  if (percentage < 100)
    vga_putchar(' ');

  // Print percentage
  if (percentage >= 100) {
    vga_putchar('1');
    vga_putchar('0');
    vga_putchar('0');
  } else if (percentage >= 10) {
    vga_putchar('0' + (percentage / 10));
    vga_putchar('0' + (percentage % 10));
  } else {
    vga_putchar('0' + percentage);
  }
  vga_putchar('%');
}

void ui_change_mood(void) {
  vga_clear_screen();
  vga_set_color(VGA_YELLOW, VGA_BLACK);

  vga_set_cursor(0, 2);
  draw_line();
  vga_set_cursor(20, 3);
  vga_print("SELECT YOUR MOOD");
  vga_set_cursor(0, 4);
  draw_line();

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
  draw_line();
  vga_set_cursor(20, 13);
  vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
  vga_print("Press a number to select");

  keyboard_clear_buffer();
  while (1) {
    char c = keyboard_getchar();

    switch (c) {
    case '1':
      kstrcpy(current_mood, "happy");
      return;
    case '2':
      kstrcpy(current_mood, "sad");
      return;
    case '3':
      kstrcpy(current_mood, "angry");
      return;
    case '4':
      kstrcpy(current_mood, "grateful");
      return;
    case '5':
      kstrcpy(current_mood, "thoughtful");
      return;
    }
  }
}

// Display stats dashboard in a separate screen
void ui_stats(void) {
  vga_clear_screen();

  // Get stats
  entry_stats_t stats;
  get_entry_stats(&stats);

  // Title
  vga_set_cursor(0, 2);
  draw_line();
  vga_set_cursor(28, 3);
  vga_set_color(VGA_YELLOW, VGA_BLACK);
  vga_print("JOURNAL STATISTICS");
  vga_set_cursor(0, 4);
  draw_line();

  // Total entries
  vga_set_cursor(2, 6);
  vga_set_color(VGA_WHITE, VGA_BLACK);
  vga_print("Total Entries: ");
  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);

  // Convert count to string manually
  if (stats.total == 0) {
    vga_print("0");
  } else {
    char num_str[8];
    int idx = 0;
    int temp = stats.total;

    char rev[8];
    int rev_idx = 0;
    while (temp > 0) {
      rev[rev_idx++] = '0' + (temp % 10);
      temp /= 10;
    }
    for (int i = rev_idx - 1; i >= 0; i--) {
      num_str[idx++] = rev[i];
    }
    num_str[idx] = '\0';
    vga_print(num_str);
  }

  // Mood distribution
  if (stats.total > 0) {
    vga_set_cursor(2, 8);
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Mood Distribution:");

    draw_mood_bar("*", "Happy     ", stats.happy, stats.total, 10);
    draw_mood_bar("~", "Sad       ", stats.sad, stats.total, 11);
    draw_mood_bar("!", "Angry     ", stats.angry, stats.total, 12);
    draw_mood_bar("+", "Grateful  ", stats.grateful, stats.total, 13);
    draw_mood_bar("?", "Thoughtful", stats.thoughtful, stats.total, 14);
  } else {
    vga_set_cursor(2, 10);
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_print("No journal entries yet. Start writing to see stats!");
  }

  // Footer
  vga_set_cursor(0, 20);
  draw_line();
  vga_set_cursor(22, 21);
  vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
  vga_print("Press any key to return to menu...");

  keyboard_clear_buffer();
  keyboard_getchar();
}

void ui_menu(void) {
  while (1) {
    vga_clear_screen();

    // Elegant header with decorative elements
    vga_set_cursor(0, 2);
    vga_set_color(VGA_CYAN, VGA_BLACK);
    for (int i = 0; i < VGA_WIDTH; i++) {
      vga_putchar('=');
    }

    // Centered greeting
    const char *greeting = get_greeting();
    int greeting_len = kstrlen(greeting);
    vga_set_cursor((VGA_WIDTH - greeting_len - 1) / 2, 3);
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_print(greeting);
    vga_print("!");

    // Welcome message
    vga_set_cursor(0, 4);
    vga_set_color(VGA_WHITE, VGA_BLACK);
    const char *welcome = "Welcome to JournalOS";
    vga_set_cursor((VGA_WIDTH - kstrlen(welcome)) / 2, 4);
    vga_print(welcome);

    vga_set_cursor(0, 5);
    vga_set_color(VGA_CYAN, VGA_BLACK);
    for (int i = 0; i < VGA_WIDTH; i++) {
      vga_putchar('=');
    }

    // Draw elegant box for menu
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    int box_width = 44;
    int box_height = 13;
    int start_x = (VGA_WIDTH - box_width) / 2;
    int start_y = 8;

    // Top border with corners
    vga_set_cursor(start_x, start_y);
    vga_putchar('+');
    for (int x = start_x + 1; x < start_x + box_width - 1; x++) {
      vga_set_cursor(x, start_y);
      vga_putchar('-');
    }
    vga_set_cursor(start_x + box_width - 1, start_y);
    vga_putchar('+');

    // Bottom border with corners
    vga_set_cursor(start_x, start_y + box_height - 1);
    vga_putchar('+');
    for (int x = start_x + 1; x < start_x + box_width - 1; x++) {
      vga_set_cursor(x, start_y + box_height - 1);
      vga_putchar('-');
    }
    vga_set_cursor(start_x + box_width - 1, start_y + box_height - 1);
    vga_putchar('+');

    // Side borders
    for (int y = start_y + 1; y < start_y + box_height - 1; y++) {
      vga_set_cursor(start_x, y);
      vga_putchar('|');
      vga_set_cursor(start_x + box_width - 1, y);
      vga_putchar('|');
    }

    // Title with decorative elements
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    const char *title = " * JOURNAL OS * ";
    vga_set_cursor(start_x + (box_width - kstrlen(title)) / 2, start_y + 2);
    vga_print(title);

    // Menu Options with icons
    int menu_y = start_y + 4;
    int menu_x = start_x + 8;

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_set_cursor(menu_x, menu_y);
    vga_print("[N] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("New Entry");

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_set_cursor(menu_x, menu_y + 2);
    vga_print("[R] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Read Entries");

    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_set_cursor(menu_x, menu_y + 4);
    vga_print("[S] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Stats");

    vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
    vga_set_cursor(menu_x, menu_y + 6);
    vga_print("[Q] ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_print("Shutdown");

    // Footer hint
    vga_set_color(VGA_DARK_GREY, VGA_BLACK);
    const char *footer = "Press a key to continue...";
    vga_set_cursor(start_x + (box_width - kstrlen(footer)) / 2,
                   start_y + box_height - 2);
    vga_print(footer);

    keyboard_clear_buffer();
    char c = keyboard_getchar();

    if (c >= 'A' && c <= 'Z') {
      c = c - 'A' + 'a'; // Convert to lowercase
    }

    switch (c) {
    case 'n':
      ui_editor(NULL); // Editor will prompt for mood
      break;
    case 'r':
      ui_reader(NULL); // Reader will prompt for mood
      break;
    case 's':
      ui_stats(); // Show stats dashboard
      break;
    case 'q':
      vga_clear_screen();

      // Draw a nice goodbye box
      vga_set_color(VGA_CYAN, VGA_BLACK);
      int goodbye_box_width = 30;
      int goodbye_box_height = 7;
      int goodbye_start_x = (VGA_WIDTH - goodbye_box_width) / 2;
      int goodbye_start_y = (25 - goodbye_box_height) / 2;

      // Top and bottom borders
      for (int x = goodbye_start_x; x < goodbye_start_x + goodbye_box_width;
           x++) {
        vga_set_cursor(x, goodbye_start_y);
        vga_putchar('=');
        vga_set_cursor(x, goodbye_start_y + goodbye_box_height - 1);
        vga_putchar('=');
      }

      // Side borders
      for (int y = goodbye_start_y + 1;
           y < goodbye_start_y + goodbye_box_height - 1; y++) {
        vga_set_cursor(goodbye_start_x, y);
        vga_putchar('|');
        vga_set_cursor(goodbye_start_x + goodbye_box_width - 1, y);
        vga_putchar('|');
      }

      // Goodbye message
      vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
      vga_set_cursor(goodbye_start_x + (goodbye_box_width - 8) / 2,
                     goodbye_start_y + 2);
      vga_print("Goodbye!");

      vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
      const char *shutdown_msg = "Shutting down...";
      vga_set_cursor(goodbye_start_x +
                         (goodbye_box_width - kstrlen(shutdown_msg)) / 2,
                     goodbye_start_y + 4);
      vga_print(shutdown_msg);

      // Small delay to show message, then halt
      for (volatile int i = 0; i < 10000000; i++)
        ;

      halt();
      break;
    }
  }
}
