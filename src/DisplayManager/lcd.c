#include "lcd.h"
#include "spi.h"
#include "font.h"
#include "background.h"
#include "game_timer.h"
#include "../config.h"
#include <util/delay.h>
#include <util/atomic.h>

static void select_lcd(void) 
{ 
    PORTB &= ~(1 << LCD_CS); 
}

static void deselect_lcd(void) { 
    PORTB |= (1 << LCD_CS); 
}

static void command_data(uint8_t c, const uint8_t *d, uint8_t n)
{
    select_lcd();
    PORTB &= ~(1 << LCD_DC);
    spi_write(c);

    if (n)
    {
        PORTB |= (1 << LCD_DC);
        for (uint8_t i = 0; i < n; i++)
            spi_write(d[i]);
    }

    deselect_lcd();
}

static void command(uint8_t c) 
{ 
    command_data(c, 0, 0); 
}

static void command1(uint8_t c, uint8_t v) 
{ 
    command_data(c, &v, 1); 
}

void window_begin(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    uint8_t d[4];
    select_lcd();

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2A);
    PORTB |= (1 << LCD_DC);

    d[0] = x1 >> 8;
    d[1] = x1;
    d[2] = x2 >> 8;
    d[3] = x2;

    for (uint8_t i = 0; i < 4; i++)
    {
        spi_write(d[i]);
    }

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2B);
    PORTB |= (1 << LCD_DC);
    d[0] = y1 >> 8;

    d[1] = y1;
    d[2] = y2 >> 8;
    d[3] = y2;

    for (uint8_t i = 0; i < 4; i++) 
    {
        spi_write(d[i]);
    }

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2C);
    PORTB |= (1 << LCD_DC);
}

void end_write(void) 
{ 
    deselect_lcd(); 
}

void write_color(uint16_t c)
{
    spi_write(c >> 8);
    spi_write(c);
}

void hline(int x1, int x2, int y, uint16_t c)
{
    if (y < 0 || y >= LCD_HEIGHT)
    {
        return;
    }

    if (x1 < 0)
    {
        x1 = 0;
    }

    if (x2 >= LCD_WIDTH)
    {
        x2 = LCD_WIDTH - 1;
    }

    if (x1 > x2)
    {
        return;
    }

    window_begin(x1, y, x2, y);

    for (int x = x1; x <= x2; x++)
    {
        write_color(c);
    }

    end_write();
}

void lcd_draw_ball(int x, int y, uint16_t c)
{
    for (int dy = -BALL_RADIUS; dy <= BALL_RADIUS; dy++)
    {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= BALL_RADIUS * BALL_RADIUS)
        {
            dx++;
        }

        hline(x - dx, x + dx, y + dy, c);
    }
}

// Een lijn van de speler tekenen, gedraaid volgens de bewegingsrichting
static void player_line(int x, int y, int start, int end,
                        int dy, uint16_t color, uint8_t direction)
{
   
    const int cos_values[8] = {100, 71, 0, -71, -100, -71, 0, 71};
    const int sin_values[8] = {0, 71, 100, 71, 0, -71, -100, -71};

    for (int dx = start; dx <= end; dx++)
    {
        int rx = dx * cos_values[direction]
               - dy * sin_values[direction];

        int ry = dx * sin_values[direction]
               + dy * cos_values[direction];

        
        rx = (rx >= 0) ? (rx + 50) / 100 : (rx - 50) / 100;
        ry = (ry >= 0) ? (ry + 50) / 100 : (ry - 50) / 100;

        hline(x + rx, x + rx, y + ry, color);
    }
}
// De speler als sprite tekenen bij een diagonale bewegingsrichting
static void player_diagonal(int x, int y, uint16_t color,
                            uint16_t shadow, uint16_t highlight,
                            uint8_t direction)
{
    const char sprite[13][14] =
{
    "....OOOOO....",
    "..OORROSSOO..",
    ".OORLRRSSSOO.",
    "OORRLLLRSSSO.",
    "ORRRRLLRRSSO.",
    "ORRRRRLRRRSHO",
    "OORRRRRRRLHHO",
    "OSSRRRRRLOHHO",
    "OSSSRRRLOOO..",
    "OOSSSRLOO....",
    ".OOSSSHO.....",
    "..OOOHHO.....",
    ".....OO......"
};

    for (int row = 0; row < 13; row++)
    {
        int col = 0;

        while (col < 13)
        {
            int start = col;
            char pixel;

            int sx = col;
            int sy = row;

            switch (direction)
            {
                case PLAYER_DOWN_LEFT:
                    sx = row;
                    sy = 12 - col;
                    break;

                case PLAYER_UP_LEFT:
                    sx = 12 - col;
                    sy = 12 - row;
                    break;

                case PLAYER_UP_RIGHT:
                    sx = 12 - row;
                    sy = col;
                    break;
            }

            pixel = sprite[sy][sx];

            if (pixel == '.')
            {
                col++;
                continue;
            }

            uint16_t pixel_color;

            switch (pixel)
            {
                case 'O': pixel_color = PLAYER_OUTLINE; break;
                case 'S': pixel_color = shadow; break;
                case 'H': pixel_color = PLAYER_SKIN; break;
                case 'L': pixel_color = highlight; break;
                default:  pixel_color = color; break;
            }

            col++;

            while (col < 13)
            {
                sx = col;
                sy = row;

                switch (direction)
                {
                    case PLAYER_DOWN_LEFT:
                        sx = row;
                        sy = 12 - col;
                        break;

                    case PLAYER_UP_LEFT:
                        sx = 12 - col;
                        sy = 12 - row;
                        break;

                    case PLAYER_UP_RIGHT:
                        sx = 12 - row;
                        sy = col;
                        break;
                }

                if (sprite[sy][sx] != pixel)
                {
                    break;
                }

                col++;
            }

            hline(x + start - 6, x + col - 1 - 6,
                  y + row - 6, pixel_color);
        }
    }
}

// De speler tekenen met de juiste richting, kleuren en details
void lcd_draw_player(int x, int y, uint16_t color,
                     uint16_t shadow, uint16_t highlight,
                     uint8_t direction)
{
    if (direction % 2 == 1)
    {
        player_diagonal(x, y, color, shadow,
                        highlight, direction);
        return;
    }
    player_line(x, y, -2, 1, -6, PLAYER_OUTLINE, direction);
    player_line(x, y, -3, 4, -5, PLAYER_OUTLINE, direction);
    player_line(x, y, -4, 5, -4, PLAYER_OUTLINE, direction);
    player_line(x, y, -5, 5, -3, PLAYER_OUTLINE, direction);

    for (int dy = -2; dy <= 2; dy++)
    {
        player_line(x, y, -6, 3, dy, PLAYER_OUTLINE, direction);
    }

    player_line(x, y, -5, 5, 3, PLAYER_OUTLINE, direction);
    player_line(x, y, -4, 5, 4, PLAYER_OUTLINE, direction);
    player_line(x, y, -3, 4, 5, PLAYER_OUTLINE, direction);
    player_line(x, y, -2, 1, 6, PLAYER_OUTLINE, direction);

    player_line(x, y, -2, 1, -5, shadow, direction);
    player_line(x, y, -3, 2, -4, shadow, direction);
    player_line(x, y, -4, 2, -3, color, direction);

    for (int dy = -2; dy <= 2; dy++)
    {
        player_line(x, y, -5, 2, dy, color, direction);
    }

    player_line(x, y, -4, 2, 3, color, direction);
    player_line(x, y, -3, 2, 4, shadow, direction);
    player_line(x, y, -2, 1, 5, shadow, direction);

    player_line(x, y, 3, 4, -4, PLAYER_SKIN, direction);
    player_line(x, y, 3, 4, -3, PLAYER_SKIN, direction);

    player_line(x, y, 3, 4, 3, PLAYER_SKIN, direction);
    player_line(x, y, 3, 4, 4, PLAYER_SKIN, direction);

    for (int dy = -2; dy <= 2; dy++)
    {
        player_line(x, y, 2, 2, dy, highlight, direction);
    }

    player_line(x, y, -3, -2, -2, highlight, direction);
    player_line(x, y, -4, -1, -1, highlight, direction);
}

void lcd_fill_screen(uint16_t c)
{
    window_begin(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);

    for (uint32_t i = 0; i < (uint32_t)LCD_WIDTH * LCD_HEIGHT; i++)
    {
        write_color(c);
    }

    end_write();
}

void lcd_init(void)
{
    DDRB |= (1 << LCD_CS) | (1 << LCD_DC);
    deselect_lcd();
    PORTB |= (1 << LCD_DC);
    spi_init();
    command(0x01);
    _delay_ms(120);
    command(0x11);
    _delay_ms(120);
    command1(0x3A, 0x55);
    command1(0x36, 0x28);
    {
        const uint8_t d[] = {0x00, 0x18};
        command_data(0xB1, d, sizeof(d));
    }
    {
        const uint8_t d[] = {0x08, 0x82, 0x27};
        command_data(0xB6, d, sizeof(d));
    }
    {
        const uint8_t d[] = {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00};
        command_data(0xE0, d, sizeof(d));
    }
    {
        const uint8_t d[] = {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F};
        command_data(0xE1, d, sizeof(d));
    }
    command(0x29);
    _delay_ms(20);
    lcd_fill_screen(BLACK);
}

void lcd_draw_char(int x, int y, char c, uint16_t color, uint16_t bg, uint8_t scale)
{
    if (c < 32 || c > 96 || scale == 0)
        return;

    const uint8_t *letter = font5x7[c - 32];

    for (uint8_t col = 0; col < 5; col++)
    {
        for (uint8_t row = 0; row < 7; row++)
        {
            uint16_t pixel_color;

            if (letter[col] & (1 << row))
                pixel_color = color;
            else
                pixel_color = bg;

            for (uint8_t dx = 0; dx < scale; dx++)
            {
                for (uint8_t dy = 0; dy < scale; dy++)
                {
                    hline(
                        x + col * scale + dx,
                        x + col * scale + dx,
                        y + row * scale + dy,
                        pixel_color
                    );
                }
            }
        }
    }
}

void lcd_draw_string(int x, int y, const char *str, uint16_t color, uint16_t bg, uint8_t scale)
{
    while (*str)
    {
        lcd_draw_char(x, y, *str, color, bg, scale);

        x += 6 * scale;
        str++;
    }
}

void lcd_draw_rect(int x, int y, int width, int height, uint16_t color)
{
    hline(x, x + width - 1, y, color);

    hline(x, x + width - 1, y + height - 1, color);

    for (int i = 0; i < height; i++)
    {
        hline(x, x, y + i, color);
    }

    for (int i = 0; i < height; i++)
    {
        hline(x + width - 1, x + width - 1, y + i, color);
    }
}

void lcd_fill_rect(int x, int y, int width, int height, uint16_t color)
{
    if (width <= 0 || height <= 0)
        return;

    int x2 = x + width - 1;
    int y2 = y + height - 1;

    if (x < 0) x = 0;
    if (y < 0) y = 0;

    if (x2 >= LCD_WIDTH) x2 = LCD_WIDTH - 1;
    if (y2 >= LCD_HEIGHT) y2 = LCD_HEIGHT - 1;

    if (x > x2 || y > y2)
        return;

    window_begin(x, y, x2, y2);

    for (int i = 0; i < (x2 - x + 1) * (y2 - y + 1); i++)
    {
        write_color(color);
    }

    end_write();
}

void lcd_draw_background(void)
{
    // Scherm tijdelijk uitschakelen
    command(0x28);

    // Volledige achtergrond inclusief details tekenen
    lcd_draw_background_region(0, HUD_HEIGHT, LCD_WIDTH, LCD_HEIGHT - HUD_HEIGHT);
    lcd_draw_hud();

    // Scherm weer inschakelen
    command(0x29);
}

void draw_trophy(int x, int y, uint16_t color)
{
    lcd_draw_rect(x + 9, y + 2, 14, 12, color);

    lcd_draw_rect(x + 3, y + 4, 6, 7, color);
    lcd_draw_rect(x + 23, y + 4, 6, 7, color);

    lcd_draw_rect(x + 14, y + 14, 4, 7, color);

    lcd_draw_rect(x + 9, y + 21, 14, 3, color);
}

void draw_speaker(int x, int y, uint16_t color)
{
    hline(x + 11, x + 12, y + 7, color);
    hline(x + 9, x + 12, y + 8, color);
    hline(x + 7, x + 12, y + 9, color);
    hline(x + 5, x + 12, y + 10, color);
    hline(x + 3, x + 12, y + 11, color);
    hline(x + 3, x + 12, y + 12, color);
    hline(x + 3, x + 12, y + 13, color);
    hline(x + 5, x + 12, y + 14, color);
    hline(x + 7, x + 12, y + 15, color);
    hline(x + 9, x + 12, y + 16, color);
    hline(x + 11, x + 12, y + 17, color);

    hline(x + 15, x + 16, y + 7,  color);
    hline(x + 17, x + 18, y + 8,  color);
    hline(x + 18, x + 19, y + 9,  color);
    hline(x + 19, x + 20, y + 10, color);
    hline(x + 19, x + 20, y + 11, color);
    hline(x + 20, x + 21, y + 12, color);
    hline(x + 20, x + 21, y + 13, color);
    hline(x + 19, x + 20, y + 14, color);
    hline(x + 19, x + 20, y + 15, color);
    hline(x + 18, x + 19, y + 16, color);
    hline(x + 17, x + 18, y + 17, color);
    hline(x + 15, x + 16, y + 18, color);

    hline(x + 20, x + 21, y + 3,  color);
    hline(x + 22, x + 23, y + 4,  color);
    hline(x + 23, x + 24, y + 5,  color);
    hline(x + 24, x + 25, y + 6,  color);
    hline(x + 25, x + 26, y + 7,  color);
    hline(x + 26, x + 27, y + 8,  color);
    hline(x + 26, x + 27, y + 9,  color);
    hline(x + 27, x + 28, y + 10, color);
    hline(x + 27, x + 28, y + 11, color);
    hline(x + 27, x + 28, y + 12, color);
    hline(x + 27, x + 28, y + 13, color);
    hline(x + 27, x + 28, y + 14, color);
    hline(x + 26, x + 27, y + 15, color);
    hline(x + 26, x + 27, y + 16, color);
    hline(x + 25, x + 26, y + 17, color);
    hline(x + 24, x + 25, y + 18, color);
    hline(x + 23, x + 24, y + 19, color);
    hline(x + 22, x + 23, y + 20, color);
    hline(x + 20, x + 21, y + 21, color);
}

void draw_heart(int x, int y)
{
    uint16_t color = RED;

    hline(x + 2,  x + 5,  y,      color);
    hline(x + 9, x + 12, y,      color);

    hline(x + 1,  x + 6,  y + 1,  color);
    hline(x + 8,  x + 13, y + 1,  color);

    hline(x,      x + 14, y + 2,  color);
    hline(x,      x + 14, y + 3,  color);
    hline(x + 1,  x + 13, y + 4,  color);
    hline(x + 2,  x + 12, y + 5,  color);
    hline(x + 3,  x + 11, y + 6,  color);
    hline(x + 4,  x + 10, y + 7,  color);
    hline(x + 5,  x + 9,  y + 8,  color);
    hline(x + 6,  x + 8,  y + 9,  color);
    hline(x + 7,  x + 7,  y + 10, color);
}

// Het aantal resterende levens van de speler in de HUD tekenen
void lcd_draw_lives(void)
{
    int start_x = 10;
    int start_y = 7;
    int spacing = 22;

    // Oude levens wissen
    lcd_fill_rect(0, 0, 80, HUD_HEIGHT, BLACK);

    // Nieuwe levens tekenen
    for (int i = 0; i < player_lives; i++)
    {
        draw_heart(start_x + i * spacing, start_y);
    }
}

void lcd_draw_hud(void)
{
    // Achtergrondkleur van de HUD
    window_begin(0, 0, LCD_WIDTH - 1, HUD_HEIGHT - 1);

    for (int y = 0; y < HUD_HEIGHT; y++)
    {
        for (int x = 0; x < LCD_WIDTH; x++)
        {
            write_color(BLACK);
        }
    }

    end_write();

    // Levens tekenen
    lcd_draw_lives();
}

void lcd_draw_clock(void)
{
    uint32_t seconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        seconds = game_seconds;
    }

    uint8_t minutes = (seconds / 60) % 100;
    uint8_t secs = seconds % 60;

    char buffer[6];

    buffer[0] = '0' + minutes / 10;
    buffer[1] = '0' + minutes % 10;
    buffer[2] = ':';
    buffer[3] = '0' + secs / 10;
    buffer[4] = '0' + secs % 10;
    buffer[5] = '\0';

    lcd_fill_rect(145, 5, 65, 20, BLACK);
    lcd_draw_string(148, 10, buffer, WHITE, BLACK, 1);
}