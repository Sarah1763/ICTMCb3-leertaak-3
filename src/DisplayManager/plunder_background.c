#include "plunder_background.h"
#include "lcd.h"
#include "../config.h"

#include <stdint.h>

// RGB565-kleuren voor de woestijn
#define SAND_BASE       0xD58C
#define SAND_DARK       0xB4C9
#define SAND_LIGHT      0xEED0

#define STONE_BASE      0x9CCF
#define STONE_DARK      0x7BEB
#define STONE_LIGHT     0xB5B2

// Instellingen voor de woestijnstructuur
#define SAND_PATTERN_WIDTH    16
#define SAND_PATTERN_HEIGHT   12
#define SAND_LIGHT_CHANCE     97
#define SAND_DARK_CHANCE      5

// Instellingen voor stenen
#define STONE_GRID_SIZE       32
#define STONE_CHANCE          3
#define STONE_WIDTH           7
#define STONE_HEIGHT          4

// Instellingen voor de Plunder HUD
#define CLOCK_X             148
#define CLOCK_Y             10
#define HUD_TEXT_SCALE      1
#define CLOCK_BUFFER_SIZE   6
#define SECONDS_PER_MINUTE  60
#define MAX_CLOCK_MINUTES   100

// Geeft aan of de Plunder-achtergrond actief is
static uint8_t plunder_background_active = 0;
static uint32_t last_drawn_seconds = UINT32_MAX;

void plunder_background_select(uint8_t active)
{
    plunder_background_active = active;
}

uint8_t plunder_background_is_active(void)
{
    return plunder_background_active;
}

static uint16_t desert_hash(int x, int y)
{
    uint32_t h = (uint32_t)x * 73u
               + (uint32_t)y * 151u
               + (uint32_t)x * (uint32_t)y * 13u;

    h ^= h >> 7;
    h ^= h << 5;

    return (uint16_t)h;
}

static uint16_t sand_pixel(int x, int y)
{
    uint16_t h = desert_hash(x, y);

    // Verspreide lichte zandkorrels
    if ((h % SAND_LIGHT_CHANCE) == 0)
    {
        return SAND_LIGHT;
    }

    // Donkere zandstructuren
    if ((y % SAND_PATTERN_HEIGHT) == 0 &&
        (x % SAND_PATTERN_WIDTH) < SAND_PATTERN_WIDTH / 2)
    {
        if ((h % SAND_DARK_CHANCE) != 0)
        {
            return SAND_DARK;
        }
    }

    return SAND_BASE;
}

static uint16_t desert_pixel(int x, int y)
{
    int grid_x = x / STONE_GRID_SIZE;
    int grid_y = y / STONE_GRID_SIZE;

    uint16_t h = desert_hash(grid_x, grid_y);

    if ((h % STONE_CHANCE) == 0)
    {
        int stone_x = (h >> 4) %
                      (STONE_GRID_SIZE - STONE_WIDTH);

        int stone_y = (h >> 8) %
                      (STONE_GRID_SIZE - STONE_HEIGHT);

        int px = (x % STONE_GRID_SIZE) - stone_x;
        int py = (y % STONE_GRID_SIZE) - stone_y;

        if (px >= 0 && px < STONE_WIDTH &&
            py >= 0 && py < STONE_HEIGHT)
        {
            // Afgeronde hoeken
            if ((px == 0 || px == STONE_WIDTH - 1) &&
                (py == 0 || py == STONE_HEIGHT - 1))
            {
                return sand_pixel(x, y);
            }

            // Schaduw
            if (py == STONE_HEIGHT - 1 ||
                px == STONE_WIDTH - 1)
            {
                return STONE_DARK;
            }

            // Lichtval
            if (py == 0 || px == 0)
            {
                return STONE_LIGHT;
            }

            return STONE_BASE;
        }
    }

    return sand_pixel(x, y);
}

void plunder_draw_background_region(int x, int y,
                                    int width, int height)
{
    int x1 = x;
    int y1 = y;
    int x2 = x + width - 1;
    int y2 = y + height - 1;

    // Begrenzingen controleren
    if (x1 < 0)
        x1 = 0;

    if (y1 < HUD_HEIGHT)
        y1 = HUD_HEIGHT;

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
            write_color(desert_pixel(px, py));
        }
    }

    end_write();
}

void plunder_draw_clock(uint32_t remaining_seconds)
{
    if (remaining_seconds == last_drawn_seconds)
    {
        return;
    }

    last_drawn_seconds = remaining_seconds;

    uint8_t minutes =
        (remaining_seconds / SECONDS_PER_MINUTE) % MAX_CLOCK_MINUTES;

    uint8_t seconds =
        remaining_seconds % SECONDS_PER_MINUTE;

    char clock_buffer[CLOCK_BUFFER_SIZE];

    clock_buffer[0] = '0' + minutes / 10;
    clock_buffer[1] = '0' + minutes % 10;
    clock_buffer[2] = ':';
    clock_buffer[3] = '0' + seconds / 10;
    clock_buffer[4] = '0' + seconds % 10;
    clock_buffer[5] = '\0';

    lcd_draw_string(
        CLOCK_X,
        CLOCK_Y,
        clock_buffer,
        WHITE,
        BLACK,
        HUD_TEXT_SCALE);
}

void plunder_draw_hud(uint32_t remaining_seconds)
{
    window_begin(0, 0, LCD_WIDTH - 1, HUD_HEIGHT - 1);

    for (int y = 0; y < HUD_HEIGHT; y++)
    {
        for (int x = 0; x < LCD_WIDTH; x++)
        {
            write_color(BLACK);
        }
    }

    end_write();

    last_drawn_seconds = UINT32_MAX;

    plunder_draw_clock(remaining_seconds);
    lcd_draw_pause_button();
}

void plunder_draw_screen(uint32_t remaining_seconds)
{
    plunder_background_select(1);

    // Woestijnachtergrond tekenen
    plunder_draw_background_region(
        0,
        HUD_HEIGHT,
        LCD_WIDTH,
        LCD_HEIGHT - HUD_HEIGHT
    );

    // HUD tekenen
    plunder_draw_hud(remaining_seconds);
}