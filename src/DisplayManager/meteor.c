#include "../config.h"
#include "lcd.h"
#include "meteor.h"
#include <stdint.h>

#define WARNING_RED       0xF986
#define WARNING_DARK_RED  0xB104

#define WARNING_BORDER    2
#define WARNING_SPACING   4
#define WARNING_CROSS     3
#define WARNING_SEGMENT   5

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