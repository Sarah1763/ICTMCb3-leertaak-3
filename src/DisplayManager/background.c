#include "../config.h"
#include "lcd.h"
#include <stdint.h>

#define GRASS_BASE   0x3C48
#define GRASS_DARK   0x2B87
#define GRASS_LIGHT  0x4CA9
#define FLOWER_CENTER 0xFFE0

// Grootte van de grasvlakken die wel of geen donkere stippen hebben
#define GRASS_AREA_WIDTH  64
#define GRASS_AREA_HEIGHT 48

// Hoe ver een bloem of grasspriet van zijn rasterpunt kan liggen
#define DETAIL_MARGIN 10

/*
 * PRESTATIES: de ATmega328P heeft geen deelinstructie. Elke / of % op een
 * 16-bit getal wordt een functieaanroep van ongeveer 200 klokcycli. De oude
 * versie deed er per pixel drie (y / 48, h % 5 en light % 97), waardoor het
 * herstellen van een 41 x 41 gebied achter een meteoriet tientallen
 * milliseconden kostte. Bij een inslag van 10 meteorieten liep dat op tot
 * meer dan een seconde.
 *
 * Nu wordt alles wat alleen van de rij of van het grasvlak afhangt één keer
 * berekend, en worden de deelbaarheidstesten met een vermenigvuldiging
 * gedaan (de AVR kan wel snel vermenigvuldigen). Het patroon is pixel voor
 * pixel gelijk aan de oude versie.
 *
 * Truc: voor een oneven deler d bestaat een getal d_inv waarvoor
 * d * d_inv = 1 (mod 65536). Dan geldt voor elke 16-bit n:
 *     n % d == 0   <=>   (uint16_t)(n * d_inv) <= 65535 / d
 */
#define INVERSE_OF_3  0xAAABu   // 3  * 0xAAAB = 1 (mod 65536)
#define INVERSE_OF_97 0xA3A1u   // 97 * 0xA3A1 = 1 (mod 65536)

static uint8_t divisible_by_3(uint16_t n)
{
    return (uint16_t)(n * INVERSE_OF_3) <= 0xFFFFu / 3u;
}

static uint8_t divisible_by_97(uint16_t n)
{
    return (uint16_t)(n * INVERSE_OF_97) <= 0xFFFFu / 97u;
}

// Bepaal of een grasvlak (bx, by) donkere stippen bevat
static uint8_t grass_area_has_dots(uint16_t bx, uint16_t by)
{
    uint16_t h = bx * 73 + by * 151 + bx * by * 13;
    h ^= h >> 7;
    h ^= h << 5;

    return (h % 5) < 3;
}

static uint16_t grass_hash(int x, int y)
{
    uint32_t h = ((uint32_t)x * 73u) + ((uint32_t)y * 151u) + ((uint32_t)x * (uint32_t)y * 13u);

    h ^= h >> 7;
    h ^= h << 5;

    return (uint16_t)h;
}

static void draw_grass_blade(int x, int y, uint16_t h)
{
    uint16_t c = GRASS_LIGHT;

    // Linker spriet
    window_begin(x - 2, y - 3, x - 2, y - 3);
    write_color(c);
    end_write();

    window_begin(x - 1, y - 2, x - 1, y);
    write_color(c);
    write_color(c);
    write_color(c);
    end_write();

    // Middelste spriet
    window_begin(x, y - 5, x, y - 5);
    write_color(c);
    end_write();

    window_begin(x, y - 4, x, y);
    write_color(c);
    write_color(c);
    write_color(c);
    write_color(c);
    write_color(c);
    end_write();

    // Rechter spriet
    window_begin(x + 2, y - 4, x + 2, y - 4);
    write_color(c);
    end_write();

    window_begin(x + 1, y - 3, x + 1, y);
    write_color(c);
    write_color(c);
    write_color(c);
    write_color(c);
    end_write();
}

static void draw_flower(int x, int y)
{
    // Bovenste blaadjes
    window_begin(x - 1, y - 3, x + 1, y - 2);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    end_write();

    // Linker- en rechterblaadjes
    window_begin(x - 3, y - 1, x - 2, y + 1);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    end_write();

    window_begin(x + 2, y - 1, x + 3, y + 1);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    end_write();

    // Onderste blaadjes
    window_begin(x - 1, y + 2, x + 1, y + 3);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);
    write_color(WHITE);

    end_write();

    // Geel hartje
    window_begin(x, y, x, y);
    write_color(FLOWER_CENTER);
    end_write();
}

static void draw_details_region(int x1, int y1, int x2, int y2)
{
    for (int y = 15; y < LCD_HEIGHT - 8; y += 25)
    {
        // Rijen die ver van het gebied liggen meteen overslaan
        if (y + DETAIL_MARGIN < y1 || y - DETAIL_MARGIN > y2)
            continue;

        for (int x = 12; x < LCD_WIDTH - 8; x += 29)
        {
            // Kolommen die ver van het gebied liggen meteen overslaan
            if (x + DETAIL_MARGIN < x1 || x - DETAIL_MARGIN > x2)
                continue;

            uint16_t h = grass_hash(x, y);

            int px = x + (h % 13) - 6;
            int py = y + ((h >> 4) % 11) - 5;

            // Controleer of het detail het herstelde gebied raakt
            if (px + 3 < x1 || px - 3 > x2 ||
                py + 3 < y1 || py - 5 > y2)
                continue;

            if ((h % 7) == 0)
            {
                draw_flower(px, py);
            }
            else if ((h % 3) == 0)
            {
                draw_grass_blade(px, py, h);
            }
        }
    }
}

void lcd_draw_background_region(int x, int y, int width, int height)
{
    int x1 = x;
    int y1 = y;
    int x2 = x + width - 1;
    int y2 = y + height - 1;

    // Begrenzingen controleren
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;

    if (x2 >= LCD_WIDTH)
        x2 = LCD_WIDTH - 1;

    if (y2 >= LCD_HEIGHT)
        y2 = LCD_HEIGHT - 1;

    if (x1 > x2 || y1 > y2)
        return;

    // Selecteer het LCD-gebied één keer
    window_begin(x1, y1, x2, y2);

    for (int py = y1; py <= y2; py++)
    {
        // Waarden die alleen van de rij afhangen één keer per rij berekenen
        uint16_t by = (uint16_t)py / GRASS_AREA_HEIGHT;
        uint8_t dot_row = ((uint16_t)py % 4 == 0);
        uint16_t dot_row_hash = py * 91;
        uint16_t light_row_hash = py * 53;

        // Grasvlak van de vorige pixel (0xFFFF = nog geen)
        uint16_t area_bx = 0xFFFF;
        uint8_t area_has_dots = 0;

        for (int px = x1; px <= x2; px++)
        {
            // Alleen opnieuw berekenen bij het betreden van een nieuw vlak
            uint16_t bx = (uint16_t)px / GRASS_AREA_WIDTH;

            if (bx != area_bx)
            {
                area_bx = bx;
                area_has_dots = grass_area_has_dots(bx, by);
            }

            uint16_t color = GRASS_BASE;
            uint8_t dark = 0;

            // Regelmatig patroon van donkere stippen
            if (area_has_dots && dot_row && ((uint16_t)px % 4 == 0))
            {
                uint16_t p = px * 37 + dot_row_hash;
                p ^= p >> 5;

                dark = !divisible_by_3(p);
            }

            if (dark)
            {
                color = GRASS_DARK;
            }
            else
            {
                // Verspreide lichtgroene pixels
                uint16_t light = px * 127 + light_row_hash;
                light ^= light >> 6;

                if (divisible_by_97(light))
                    color = GRASS_LIGHT;
            }

            write_color(color);
        }
    }

    end_write();

    draw_details_region(x1, y1, x2, y2);
}