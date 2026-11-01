/*
 * st7735_text.h
 *
 *  Librería para escribir texto en pantalla ST7735 (0.96" 80x160)
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#ifndef INC_ST7735_TEXT_ENHANCED_H_
#define INC_ST7735_TEXT_ENHANCED_H_

#include "st7735.h"
#include "st7735_reg.h"
#include <stdint.h>
#include <stdio.h>

/* ╔════════════════════════════════════════════════════════════════╗
   ║  COLORES RGB565 (16 bits)                                      ║
   ╚════════════════════════════════════════════════════════════════╝ */
#define COLOR_BLACK         0x0000
#define COLOR_WHITE         0xFFFF
#define COLOR_RED           0xF800
#define COLOR_GREEN         0x07E0
#define COLOR_BLUE          0x001F
#define COLOR_CYAN          0x07FF
#define COLOR_MAGENTA       0xF81F
#define COLOR_YELLOW        0xFFE0
#define COLOR_DARK_GRAY     0x4208
#define COLOR_LIGHT_GRAY    0xC618
#define COLOR_ORANGE        0xFA60
#define COLOR_PURPLE        0xA105

/* ╔════════════════════════════════════════════════════════════════╗
   ║  TAMAÑO DE FUENTE                                               ║
   ║  - Font pequeña: 5x7 píxeles aprox                             ║
   ║  - Font mediana: 8x16 píxeles aprox                            ║
   ║  - Font pequeña superíndice: 3x4 píxeles aprox                 ║
   ╚════════════════════════════════════════════════════════════════╝ */
#define SMALL_FONT_WIDTH    5
#define SMALL_FONT_HEIGHT   8

#define MEDIUM_FONT_WIDTH   8
#define MEDIUM_FONT_HEIGHT  16

#define SUPERSCRIPT_FONT_WIDTH   3
#define SUPERSCRIPT_FONT_HEIGHT  4

/* ╔════════════════════════════════════════════════════════════════╗
   ║  TIPO DE FUENTE PARA TEXTO                                     ║
   ╚════════════════════════════════════════════════════════════════╝ */
typedef enum {
    FONT_SMALL = 0,        /* 5x7 píxeles */
    FONT_SMALL_SUPERSCRIPT = 1  /* 3x4 píxeles para superíndices */
} FontType_t;

/* ╔════════════════════════════════════════════════════════════════╗
   ║  ESTRUCTURA DE CONTEXTO PARA LA PANTALLA                       ║
   ╚════════════════════════════════════════════════════════════════╝ */
typedef struct {
    ST7735_Object_t *pDisplay;   /* Puntero al objeto ST7735 */
    uint16_t fg_color;           /* Color de fuente (foreground) */
    uint16_t bg_color;           /* Color de fondo (background) */
    uint16_t cursor_x;           /* Posición X actual del cursor */
    uint16_t cursor_y;           /* Posición Y actual del cursor */
    FontType_t font_type;        /* Tipo de fuente actual */
} ST7735_Text_Enhanced_t;

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PÚBLICAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */

/**
 * @brief Inicializa el contexto de texto para la pantalla
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param pDisplay Puntero al objeto ST7735
 * @param fg_color Color de fuente
 * @param bg_color Color de fondo
 */
void ST7735_Text_Enhanced_Init(ST7735_Text_Enhanced_t *pText, ST7735_Object_t *pDisplay,
                               uint16_t fg_color, uint16_t bg_color);

/**
 * @brief Limpia la pantalla completa
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 */
void ST7735_Text_Enhanced_Clear(ST7735_Text_Enhanced_t *pText);

/**
 * @brief Posiciona el cursor en coordenadas específicas (en píxeles)
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param x Posición X en píxeles
 * @param y Posición Y en píxeles
 */
void ST7735_Text_Enhanced_SetCursor(ST7735_Text_Enhanced_t *pText, uint16_t x, uint16_t y);

/**
 * @brief Cambia el color de fuente actual
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param fg_color Nuevo color de fuente
 */
void ST7735_Text_Enhanced_SetFgColor(ST7735_Text_Enhanced_t *pText, uint16_t fg_color);

/**
 * @brief Cambia el tipo de fuente (normal o superíndice)
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param font_type Tipo de fuente (FONT_SMALL o FONT_SMALL_SUPERSCRIPT)
 */
void ST7735_Text_Enhanced_SetFontType(ST7735_Text_Enhanced_t *pText, FontType_t font_type);

/**
 * @brief Dibuja un carácter en la posición actual del cursor
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param ch Carácter a dibujar (0-9, A-Z, a-z, y símbolos especiales)
 */
void ST7735_Text_Enhanced_DrawChar(ST7735_Text_Enhanced_t *pText, char ch);

/**
 * @brief Imprime un string completo a partir de la posición actual del cursor
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param str String a imprimir
 */
void ST7735_Text_Enhanced_DrawString(ST7735_Text_Enhanced_t *pText, const char *str);

/**
 * @brief Imprime un string formateado (como printf) en la pantalla
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param format Formato del string (como printf)
 */
void ST7735_Text_Enhanced_Printf(ST7735_Text_Enhanced_t *pText, const char *format, ...);

/**
 * @brief Imprime un string con color personalizado
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param str String a imprimir
 * @param fg_color Color del texto
 */
void ST7735_Text_Enhanced_DrawStringColor(ST7735_Text_Enhanced_t *pText, const char *str, uint16_t fg_color);

/**
 * @brief Imprime un string formateado con color personalizado
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param fg_color Color del texto
 * @param format Formato del string (como printf)
 */
void ST7735_Text_Enhanced_PrintfColor(ST7735_Text_Enhanced_t *pText, uint16_t fg_color, const char *format, ...);

/**
 * @brief Dibuja un rectángulo lleno
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param x Posición X
 * @param y Posición Y
 * @param width Ancho
 * @param height Alto
 * @param color Color del rectángulo
 */
void ST7735_Text_Enhanced_FillRect(ST7735_Text_Enhanced_t *pText, uint16_t x, uint16_t y,
                                   uint16_t width, uint16_t height, uint16_t color);

/**
 * @brief Limpia una línea de texto (rellena el área con el color de fondo)
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param line Línea a limpiar
 */
void ST7735_Text_Enhanced_ClearLine(ST7735_Text_Enhanced_t *pText, uint8_t line);

/**
 * @brief Función auxiliar para imprimir texto con superíndice ²
 *        Ejemplo: ST7735_Text_Enhanced_DrawStringWithSuperscript(pText, "m/s");
 *        Imprimirá m/s²
 * @param pText Puntero a la estructura ST7735_Text_Enhanced_t
 * @param base_str String base (sin el superíndice)
 * @param add_superscript_2 Si es 1, añade ² al final
 */
void ST7735_Text_Enhanced_DrawStringWithSuperscript(ST7735_Text_Enhanced_t *pText,
                                                     const char *base_str, uint8_t add_superscript_2);
#endif /* INC_ST7735_TEXT_ENHANCED_H_ */
