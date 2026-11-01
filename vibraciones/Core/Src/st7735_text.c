/*
 * st7735_text.c
 *
 *  Librería para escribir texto en pantalla ST7735 (0.96" 80x160)
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#include "st7735_text.h"
#include <string.h>
#include <stdarg.h>

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUENTE PEQUEÑA: 5x7 píxeles (32 caracteres ASCII)            ║
   ║  Mapeo: desde ' ' (32) hasta '_' (95) = 64 caracteres         ║
   ║  Datos: 5 bytes por carácter (5 columnas × 8 filas = 1 byte)  ║
   ╚════════════════════════════════════════════════════════════════╝ */
static const uint8_t font5x7[][5] = {
    /* Espacio (32) */
    {0x00, 0x00, 0x00, 0x00, 0x00},
    /* ! (33) */
    {0x00, 0x00, 0x5F, 0x00, 0x00},
    /* " (34) */
    {0x00, 0x07, 0x00, 0x07, 0x00},
    /* # (35) */
    {0x14, 0x7F, 0x14, 0x7F, 0x14},
    /* $ (36) */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12},
    /* % (37) */
    {0x23, 0x13, 0x08, 0x64, 0x62},
    /* & (38) */
    {0x36, 0x49, 0x55, 0x22, 0x50},
    /* ' (39) */
    {0x00, 0x05, 0x03, 0x00, 0x00},
    /* ( (40) */
    {0x00, 0x1C, 0x22, 0x41, 0x00},
    /* ) (41) */
    {0x00, 0x41, 0x22, 0x1C, 0x00},
    /* * (42) */
    {0x14, 0x08, 0x3E, 0x08, 0x14},
    /* + (43) */
    {0x08, 0x08, 0x3E, 0x08, 0x08},
    /* , (44) */
    {0x00, 0x50, 0x30, 0x00, 0x00},
    /* - (45) */
    {0x08, 0x08, 0x08, 0x08, 0x08},
    /* . (46) */
    {0x00, 0x60, 0x60, 0x00, 0x00},
    /* / (47) */
    {0x20, 0x10, 0x08, 0x04, 0x02},
    /* 0 (48) */
    {0x3E, 0x51, 0x49, 0x45, 0x3E},
    /* 1 (49) */
    {0x00, 0x42, 0x7F, 0x40, 0x00},
    /* 2 (50) */
    {0x42, 0x61, 0x51, 0x49, 0x46},
    /* 3 (51) */
    {0x21, 0x41, 0x45, 0x4B, 0x31},
    /* 4 (52) */
    {0x18, 0x14, 0x12, 0x7F, 0x10},
    /* 5 (53) */
    {0x27, 0x45, 0x45, 0x45, 0x39},
    /* 6 (54) */
    {0x3C, 0x4A, 0x49, 0x49, 0x31},
    /* 7 (55) */
    {0x41, 0x21, 0x11, 0x09, 0x07},
    /* 8 (56) */
    {0x36, 0x49, 0x49, 0x49, 0x36},
    /* 9 (57) */
    {0x46, 0x49, 0x49, 0x29, 0x1E},
    /* : (58) */
    {0x00, 0x36, 0x36, 0x00, 0x00},
    /* ; (59) */
    {0x00, 0x56, 0x36, 0x00, 0x00},
    /* < (60) */
    {0x08, 0x14, 0x22, 0x41, 0x00},
    /* = (61) */
    {0x14, 0x14, 0x14, 0x14, 0x14},
    /* > (62) */
    {0x00, 0x41, 0x22, 0x14, 0x08},
    /* ? (63) */
    {0x02, 0x01, 0x51, 0x09, 0x06},
    /* @ (64) */
    {0x32, 0x49, 0x59, 0x51, 0x3E},
    /* A (65) */
    {0x7E, 0x11, 0x11, 0x11, 0x7E},
    /* B (66) */
    {0x7F, 0x49, 0x49, 0x49, 0x36},
    /* C (67) */
    {0x3E, 0x41, 0x41, 0x41, 0x22},
    /* D (68) */
    {0x7F, 0x41, 0x41, 0x22, 0x1C},
    /* E (69) */
    {0x7F, 0x49, 0x49, 0x49, 0x41},
    /* F (70) */
    {0x7F, 0x09, 0x09, 0x09, 0x01},
    /* G (71) */
    {0x3E, 0x41, 0x49, 0x49, 0x7A},
    /* H (72) */
    {0x7F, 0x08, 0x08, 0x08, 0x7F},
    /* I (73) */
    {0x00, 0x41, 0x7F, 0x41, 0x00},
    /* J (74) */
    {0x20, 0x40, 0x41, 0x3F, 0x01},
    /* K (75) */
    {0x7F, 0x08, 0x14, 0x22, 0x41},
    /* L (76) */
    {0x7F, 0x40, 0x40, 0x40, 0x40},
    /* M (77) */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    /* N (78) */
    {0x7F, 0x04, 0x08, 0x10, 0x7F},
    /* O (79) */
    {0x3E, 0x41, 0x41, 0x41, 0x3E},
    /* P (80) */
    {0x7F, 0x09, 0x09, 0x09, 0x06},
    /* Q (81) */
    {0x3E, 0x41, 0x51, 0x21, 0x5E},
    /* R (82) */
    {0x7F, 0x09, 0x19, 0x29, 0x46},
    /* S (83) */
    {0x46, 0x49, 0x49, 0x49, 0x31},
    /* T (84) */
    {0x01, 0x01, 0x7F, 0x01, 0x01},
    /* U (85) */
    {0x3F, 0x40, 0x40, 0x40, 0x3F},
    /* V (86) */
    {0x1F, 0x20, 0x40, 0x20, 0x1F},
    /* W (87) */
    {0x3F, 0x40, 0x38, 0x40, 0x3F},
    /* X (88) */
    {0x63, 0x14, 0x08, 0x14, 0x63},
    /* Y (89) */
    {0x07, 0x08, 0x70, 0x08, 0x07},
    /* Z (90) */
    {0x61, 0x51, 0x49, 0x45, 0x43},
    /* [ (91) */
    {0x00, 0x7F, 0x41, 0x41, 0x00},
    /* \ (92) */
    {0x02, 0x04, 0x08, 0x10, 0x20},
    /* ] (93) */
    {0x00, 0x41, 0x41, 0x7F, 0x00},
    /* ^ (94) */
    {0x04, 0x02, 0x01, 0x02, 0x04},
    /* _ (95) */
    {0x40, 0x40, 0x40, 0x40, 0x40},
};

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES INTERNAS (PRIVADAS)                                  ║
   ╚════════════════════════════════════════════════════════════════╝ */

/**
 * @brief Dibuja un píxel de forma privada
 */
static void st7735_draw_pixel_internal(ST7735_Object_t *pDisplay, 
                                       uint16_t x, uint16_t y, uint16_t color)
{
    if (pDisplay != NULL) {
        ST7735_SetPixel(pDisplay, x, y, color);
    }
}

/**
 * @brief Dibuja un carácter pequeño (5x7) a partir de una posición en píxeles
 */
static void st7735_draw_char_small(ST7735_Text_t *pText, uint16_t x, uint16_t y, 
                                    char ch, uint16_t fg_color, uint16_t bg_color)
{
    if (ch < 32 || ch > 95) {
        ch = '?';  /* Carácter no válido */
    }

    const uint8_t *char_data = font5x7[ch - 32];

    /* Dibujar el carácter */
    for (int col = 0; col < 5; col++) {
        uint8_t col_data = char_data[col];
        for (int row = 0; row < 8; row++) {
            if (col_data & (1 << row)) {
                st7735_draw_pixel_internal(pText->pDisplay, x + col, y + row, fg_color);
            } else {
                st7735_draw_pixel_internal(pText->pDisplay, x + col, y + row, bg_color);
            }
        }
    }
}

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PÚBLICAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */

void ST7735_Text_Init(ST7735_Text_t *pText, ST7735_Object_t *pDisplay,
                      uint16_t fg_color, uint16_t bg_color)
{
    if (pText != NULL) {
        pText->pDisplay = pDisplay;
        pText->fg_color = fg_color;
        pText->bg_color = bg_color;
        pText->cursor_x = 0;
        pText->cursor_y = 0;
        pText->font_size = 0;  /* 0 = pequeña (5x7), 1 = mediana (8x16) */
    }
}

void ST7735_Text_Clear(ST7735_Text_t *pText)
{
    if (pText != NULL && pText->pDisplay != NULL) {
        ST7735_FillRect(pText->pDisplay, 0, 0, 80, 160, pText->bg_color);
        pText->cursor_x = 0;
        pText->cursor_y = 0;
    }
}

void ST7735_Text_SetCursor(ST7735_Text_t *pText, uint16_t x, uint16_t y)
{
    if (pText != NULL) {
        pText->cursor_x = x;
        pText->cursor_y = y;
    }
}

void ST7735_Text_DrawChar(ST7735_Text_t *pText, char ch)
{
    if (pText == NULL) return;

    /* Si es salto de línea */
    if (ch == '\n') {
        pText->cursor_x = 0;
        pText->cursor_y += SMALL_FONT_HEIGHT + 2;
        return;
    }

    /* Si es retorno de carro */
    if (ch == '\r') {
        pText->cursor_x = 0;
        return;
    }

    /* Verificar límites de pantalla */
    if (pText->cursor_y >= 160) {
        pText->cursor_y = 0;  /* Reiniciar arriba */
    }

    if (pText->cursor_x >= 80) {
        pText->cursor_x = 0;
        pText->cursor_y += SMALL_FONT_HEIGHT + 2;
        if (pText->cursor_y >= 160) {
            pText->cursor_y = 0;
        }
    }

    /* Dibujar el carácter */
    st7735_draw_char_small(pText, pText->cursor_x, pText->cursor_y, ch,
                           pText->fg_color, pText->bg_color);

    /* Avanzar el cursor */
    pText->cursor_x += SMALL_FONT_WIDTH + 1;  /* +1 para separación */
}

void ST7735_Text_DrawString(ST7735_Text_t *pText, const char *str)
{
    if (pText == NULL || str == NULL) return;

    while (*str) {
        ST7735_Text_DrawChar(pText, *str);
        str++;
    }
}

void ST7735_Text_Printf(ST7735_Text_t *pText, const char *format, ...)
{
    if (pText == NULL || format == NULL) return;

    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    ST7735_Text_DrawString(pText, buffer);
}

void ST7735_Text_FillRect(ST7735_Text_t *pText, uint16_t x, uint16_t y,
                          uint16_t width, uint16_t height, uint16_t color)
{
    if (pText != NULL && pText->pDisplay != NULL) {
        ST7735_FillRect(pText->pDisplay, x, y, width, height, color);
    }
}

void ST7735_Text_ClearLine(ST7735_Text_t *pText, uint8_t line)
{
    if (pText != NULL) {
        uint16_t y = line * (SMALL_FONT_HEIGHT + 2);
        ST7735_Text_FillRect(pText, 0, y, 80, SMALL_FONT_HEIGHT + 2, pText->bg_color);
    }
}
