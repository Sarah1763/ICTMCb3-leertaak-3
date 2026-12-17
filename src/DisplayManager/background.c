#include "../config.h"
#include "lcd.h"
#include <stdint.h>
#include "plunder_background.h"

#define GRASS_BASE   0x3C48
#define GRASS_DARK   0x2B87
#define GRASS_LIGHT  0x4CA9
#define FLOWER_CENTER 0xFFE0

static uint16_t grass_pixel(int x, int y)
{
    // Pseudo-random hash voor grotere gebieden
    uint16_t bx = x / 64;
    uint16_t by = y / 48;

    uint16_t h = bx * 73 + by * 151 + bx * by * 13;
    h ^= h >> 7;
    h ^= h << 5;

    // Bepaal of dit gebied grasstructuren bevat
    if ((h % 5) < 3)
    {
        // Regelmatig patroon van donkere stippen
        if ((x % 4 == 0) && (y % 4 == 0))
        {
            uint16_t p = x * 37 + y * 91;
            p ^= p >> 5;

            if ((p % 3) != 0)
                return GRASS_DARK;
        }
    }

    // Verspreide lichtgroene pixels
    uint16_t light = x * 127 + y * 53;
    light ^= light >> 6;

    if ((light % 97) == 0)
        return GRASS_LIGHT;

    return GRASS_BASE;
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
        for (int x = 12; x < LCD_WIDTH - 8; x += 29)
        {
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
        if (plunder_background_is_active())
    {
        plunder_draw_background_region(x, y, width, height);
        return;
    }
    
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
        for (int px = x1; px <= x2; px++)
        {
            write_color(grass_pixel(px, py));
        }
    }

    end_write();

    draw_details_region(x1, y1, x2, y2);
}
