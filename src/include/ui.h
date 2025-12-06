#ifndef UI_H
#define UI_H

// UI Modules
void ui_splash(void);
void ui_menu(void);
void ui_editor(const char *mood);
void ui_reader(const char *mood);

// Mood management
extern char current_mood[16];
void ui_change_mood(void);

#endif
