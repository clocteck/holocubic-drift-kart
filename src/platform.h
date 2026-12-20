#pragma once
#include "kart.h"
extern Target target;
extern uint16_t *frames[2];
extern volatile int cancelled;
uint32_t usec(void);
void log_line(const char *s);
void yield_ms(unsigned ms);
void select_textures(int island);
Input take_input(void);
void publish_screen(int screen);
void sound_frame(void);
void sound_report(void);
uint32_t wait_lcd(void);
void submit_lcd(const uint16_t *image);
void race_loop(void);
