/* SPDX-License-Identifier: GPL-2.0-only */
/**
 * Copyright (C) 2025 Vitaliy N <vitaliy.nimych@gmail.com>
 */
#include <stdbool.h>
#include <string.h>
#include "canvas_char.h"
#include "main.h"

#if defined(USE_GRAPHICS)
#include "video_graphics.h"

#define FONT_WIDTH      (12)
#define FONT_HEIGHT     (18)

EXEC_RAM void canvas_char_flush_map(void)
{
    
}

EXEC_RAM void canvas_char_clean(void)
{
    video_graphics_clear_draw_buff(PX_TRANSPARENT);
}

EXEC_RAM void canvas_char_write(uint8_t x, uint8_t y, const char *data, const uint16_t len, uint8_t font)
{
    if (y >= ROW_SIZE) y = 0;
    if (x >= COLUMN_SIZE) x = 0;

    for (uint16_t i = 0; i < len; i++) {
        const uint8_t col = (x + i) % COLUMN_SIZE;
        video_draw_char_at(data[i], col * FONT_WIDTH, y * FONT_HEIGHT, font);
    }
}

EXEC_RAM void canvas_char_draw_complete(void)
{
    video_graphics_draw_complete();
}

EXEC_RAM void canvas_print(uint8_t x, uint8_t y, const char *str, uint8_t font) {
  if (x >= COLUMN_SIZE) return;
  if (y >= ROW_SIZE) return;

  while (*str && x < COLUMN_SIZE) {
    video_draw_char_at(*str++, x++ * FONT_WIDTH, y * FONT_HEIGHT, font);
  }
}


#else
CCMRAM_BSS canvasChar_t canvas_char_map[2][ROW_SIZE][COLUMN_SIZE];
#if defined(USE_INAV512FONT) && !defined(USE_COLOR)
uint8_t canvas_char_font_page_map[2][CANVAS_FONT_PAGE_MAP_BYTES];

static inline void canvas_char_set_font_page(uint8_t buffer, uint16_t cell, uint8_t font)
{
    const uint8_t mask = 1U << (cell & 0x07U);
    uint8_t *page_byte = &canvas_char_font_page_map[buffer][cell >> 3];
    if ((font & 0x03U) == 1U) {
        *page_byte |= mask;
    } else {
        *page_byte &= (uint8_t)~mask;
    }
}
#endif
CCMRAM_DATA uint8_t active_buffer = 0;
CCMRAM_DATA uint8_t paint_buffer = 1;

void canvas_char_flush_map(void)
{
    memset(canvas_char_map, ' ', sizeof(canvas_char_map));
#if defined(USE_INAV512FONT) && !defined(USE_COLOR)
    memset(canvas_char_font_page_map, 0, sizeof(canvas_char_font_page_map));
#endif
}

void canvas_char_clean(void)
{
    paint_buffer = 1 - active_buffer;
    memset(canvas_char_map[paint_buffer], ' ', sizeof(canvas_char_map[0]));
#if defined(USE_INAV512FONT) && !defined(USE_COLOR)
    memset(canvas_char_font_page_map[paint_buffer], 0, sizeof(canvas_char_font_page_map[0]));
#endif
}

void canvas_char_write(uint8_t x, uint8_t y, const char *data, const uint16_t len, uint8_t font)
{
#if !defined(USE_COLOR) && !defined(USE_INAV512FONT)
    UNUSED(font);
#endif
    if (y >= ROW_SIZE) y = 0;
    if (x >= COLUMN_SIZE) x = 0;

    for (uint16_t i = 0; i < len; i++) {
        const uint8_t col = (x + i) % COLUMN_SIZE;
#if defined(USE_COLOR)
        canvas_char_map[paint_buffer][y][col] = data[i] | (font<<8);
#elif defined(USE_INAV512FONT)
        canvas_char_map[paint_buffer][y][col] = data[i];
        canvas_char_set_font_page(paint_buffer, (uint16_t)y * COLUMN_SIZE + col, font);
#else
        canvas_char_map[paint_buffer][y][col] = data[i];
#endif
    }
}

EXEC_RAM void canvas_char_draw_complete(void)
{
    active_buffer = paint_buffer; // Switch active buffer 
}

void canvas_print(uint8_t x, uint8_t y, const char *str, uint8_t font) {
#if !defined(USE_COLOR) && !defined(USE_INAV512FONT)
  UNUSED(font);
#endif
  if (x >= COLUMN_SIZE) return;
  if (y >= ROW_SIZE) return;

  while (*str && x < COLUMN_SIZE) {
#if defined(USE_COLOR)
    canvas_char_map[paint_buffer][y][x++] = *str++ | (font<<8);
#elif defined(USE_INAV512FONT)
    canvas_char_map[paint_buffer][y][x] = *str++;
    canvas_char_set_font_page(paint_buffer, (uint16_t)y * COLUMN_SIZE + x, font);
    x++;
#else
    canvas_char_map[paint_buffer][y][x++] = *str++;
#endif
  }
}


#endif
