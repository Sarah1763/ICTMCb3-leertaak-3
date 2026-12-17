#include "../config.h"
#include "lcd.h"
#include "meteor.h"
#include <stdint.h>
#include <avr/pgmspace.h>

#define WARNING_RED       0xF986
#define WARNING_DARK_RED  0xB104

#define WARNING_BORDER    2
#define WARNING_SPACING   4
#define WARNING_CROSS     3
#define WARNING_SEGMENT   5

#define METEOR_ROCK_DARK    0x4208
#define METEOR_ROCK_BROWN   0x8A64
#define METEOR_ROCK_LIGHT   0xBC0A

#define METEOR_FIRE_RED     0xF800
#define METEOR_FIRE_ORANGE  0xFD20
#define METEOR_FIRE_YELLOW  0xFFE0

#define METEOR_PIXEL_SIZE   3
#define METEOR_SPRITE_SIZE  13

#define EXPLOSION_FRAME_COUNT 3
#define EXPLOSION_CORE_COLOR  0xFFF5

// Drie animatieframes voor de meteorietexplosie
static const char explosion_sprite
    [EXPLOSION_FRAME_COUNT]
    [METEOR_SPRITE_SIZE]
    [METEOR_SPRITE_SIZE + 1]
    PROGMEM =
{
    // Frame 0: begin van de inslag
    {
        ".............",
        ".............",
        "......R......",
        "...R..O..R...",
        "....ROYOR....",
        "....OYWYO....",
        "..ROYWWWYOR..",
        "....OYWYO....",
        "....ROYOR....",
        "...R..O..R...",
        "......R......",
        ".............",
        "............."
    },

    // Frame 1: volledige explosie
    {
        "......R......",
        ".R....O....R.",
        "..R...Y...R..",
        "...ROOYOOR...",
        "....OYWYO....",
        "...OYWYWYO...",
        "ROYYWWWWWYYOR",
        "...OYWYWYO...",
        "....OYWYO....",
        "...ROOYOOR...",
        "..R...Y...R..",
        ".R....O....R.",
        "......R......"
    },

    // Frame 2: uitdovende explosie
    {
        "......R......",
        ".R.........R.",
        "......O......",
        "...R.....R...",
        "....O...O....",
        ".............",
        "R.O.......O.R",
        ".............",
        "....O...O....",
        "...R.....R...",
        "......O......",
        ".R.........R.",
        "......R......"
    }
};

static const char meteor_sprite
    [METEOR_SPRITE_SIZE][METEOR_SPRITE_SIZE + 1]
    PROGMEM =
{
    "............R",
    "..........RRO",
    ".........ROOR",
    ".......RROOR.",
    "......ROYYR..",
    "....DDOYYR...",
    "...DLLDOOR...",
    "..DLBBBDR....",
    ".DLBBBBBD....",
    ".DBBDBBBD....",
    ".DBBBDBD.....",
    "..DDBBD......",
    "...DDD......."
};

void lcd_draw_meteor_warning(int x, int y)
{
    const int radius = METEOR_RADIUS;
    const int inner_radius = radius - WARNING_BORDER;

    // Controleer of de waarschuwing binnen het speelveld past
    if (x - radius < 0 ||
        x + radius >= LCD_WIDTH ||
        y - radius < HUD_HEIGHT ||
        y + radius >= LCD_HEIGHT)
    {
        return;
    }

    for (int dy = -radius; dy <= radius; dy++)
    {
        for (int dx = -radius; dx <= radius; dx++)
        {
            int distance = dx * dx + dy * dy;

            uint16_t color;

            // Buiten de cirkel niets tekenen
            if (distance > radius * radius)
            {
                continue;
            }

            // Kruis in het midden
            if (dx >= -WARNING_CROSS &&
                dx <= WARNING_CROSS &&
                dy >= -WARNING_CROSS &&
                dy <= WARNING_CROSS &&
                (dx == dy || dx == -dy))
            {
                color = WARNING_RED;
            }

            // Onderbroken buitenrand
            else if (distance >= inner_radius * inner_radius)
            {
                if (((dx + radius) / WARNING_SEGMENT +
                     (dy + radius) / WARNING_SEGMENT) % 2 != 0)
                {
                    continue;
                }

                color = WARNING_RED;
            }

            // Donkerrode stippen binnen de cirkel
            else if (dx % WARNING_SPACING == 0 &&
                     dy % WARNING_SPACING == 0)
            {
                color = WARNING_DARK_RED;
            }
            else
            {
                continue;
            }

            // Pixel tekenen
            window_begin(x + dx, y + dy,
                         x + dx, y + dy);

            write_color(color);
            end_write();
        }
    }
}

void lcd_draw_meteor(int x, int y)
{
    const int sprite_size =
        METEOR_SPRITE_SIZE * METEOR_PIXEL_SIZE;

    const int start_x = x - sprite_size / 2;
    const int start_y = y - sprite_size / 2;

    // Controleer de grenzen van het speelveld
    if (start_x < 0 ||
        start_x + sprite_size > LCD_WIDTH ||
        start_y < HUD_HEIGHT ||
        start_y + sprite_size > LCD_HEIGHT)
    {
        return;
    }

    for (int row = 0; row < METEOR_SPRITE_SIZE; row++)
    {
        for (int col = 0; col < METEOR_SPRITE_SIZE; col++)
        {
            char pixel = pgm_read_byte(
                &meteor_sprite[row][col]);

            uint16_t color;

            switch (pixel)
            {
                case 'D':
                    color = METEOR_ROCK_DARK;
                    break;

                case 'B':
                    color = METEOR_ROCK_BROWN;
                    break;

                case 'L':
                    color = METEOR_ROCK_LIGHT;
                    break;

                case 'R':
                    color = METEOR_FIRE_RED;
                    break;

                case 'O':
                    color = METEOR_FIRE_ORANGE;
                    break;

                case 'Y':
                    color = METEOR_FIRE_YELLOW;
                    break;

                default:
                    continue;
            }

            // Gevuld blok: één schermvenster i.p.v. acht losse lijntjes
            lcd_fill_rect(
                start_x + col * METEOR_PIXEL_SIZE,
                start_y + row * METEOR_PIXEL_SIZE,
                METEOR_PIXEL_SIZE,
                METEOR_PIXEL_SIZE,
                color
            );
        }
    }
}

// Teken een animatieframe van de meteorietexplosie
void lcd_draw_meteor_explosion(int x, int y, uint8_t frame)
{
    // Controleer of het animatieframe geldig is
    if (frame >= EXPLOSION_FRAME_COUNT)
    {
        return;
    }

    const int sprite_size =
        METEOR_SPRITE_SIZE * METEOR_PIXEL_SIZE;

    const int start_x = x - sprite_size / 2;
    const int start_y = y - sprite_size / 2;

    // Controleer de grenzen van het speelveld
    if (start_x < 0 ||
        start_x + sprite_size > LCD_WIDTH ||
        start_y < HUD_HEIGHT ||
        start_y + sprite_size > LCD_HEIGHT)
    {
        return;
    }

    for (int row = 0; row < METEOR_SPRITE_SIZE; row++)
    {
        for (int col = 0; col < METEOR_SPRITE_SIZE; col++)
        {
            char pixel = pgm_read_byte(
                &explosion_sprite[frame][row][col]);

            uint16_t color;

            switch (pixel)
            {
                case 'R':
                    color = METEOR_FIRE_RED;
                    break;

                case 'O':
                    color = METEOR_FIRE_ORANGE;
                    break;

                case 'Y':
                    color = METEOR_FIRE_YELLOW;
                    break;

                case 'W':
                    color = EXPLOSION_CORE_COLOR;
                    break;

                default:
                    continue;
            }

            // Gevuld blok: één schermvenster i.p.v. acht losse lijntjes
            lcd_fill_rect(
                start_x + col * METEOR_PIXEL_SIZE,
                start_y + row * METEOR_PIXEL_SIZE,
                METEOR_PIXEL_SIZE,
                METEOR_PIXEL_SIZE,
                color
            );
        }
    }
}