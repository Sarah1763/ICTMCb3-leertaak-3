#include "lcd.h"
#include "spi.h"
#include "font.h"
#include "background.h"
#include "game_timer.h"
#include "../config.h"

#include <stddef.h>
#include <stdio.h>
#include <util/delay.h>
#include <util/atomic.h>

/*
 * Driver voor een TFT-scherm met ILI9341-controller via SPI.
 * De commandocodes en instellingen komen uit de ILI9341-datasheet.
 */

#define LCD_CMD_SOFTWARE_RESET 0x01
#define LCD_CMD_SLEEP_OUT 0x11
#define LCD_CMD_DISPLAY_ON 0x29
#define LCD_CMD_COLUMN_ADDRESS_SET 0x2A
#define LCD_CMD_PAGE_ADDRESS_SET 0x2B
#define LCD_CMD_MEMORY_WRITE 0x2C
#define LCD_CMD_MEMORY_ACCESS_CONTROL 0x36
#define LCD_CMD_PIXEL_FORMAT 0x3A
#define LCD_CMD_FRAME_RATE_CONTROL 0xB1
#define LCD_CMD_DISPLAY_FUNCTION_CONTROL 0xB6
#define LCD_CMD_POSITIVE_GAMMA 0xE0
#define LCD_CMD_NEGATIVE_GAMMA 0xE1

// 16 bits per pixel (RGB565).
#define PIXEL_FORMAT_16_BIT 0x55

// Bits voor MEMORY_ACCESS_CONTROL: kolomvolgorde spiegelen en BGR als
// kleurvolgorde. Zodat het beeld in landscape goed om en de kleuren kloppen

#define MADCTL_MV 0x20
#define MADCTL_BGR 0x08

// Wachttijden zodat de controller klaar is voor het volgende commando.
#define RESET_DELAY_MS 120
#define SLEEP_OUT_DELAY_MS 120
#define DISPLAY_ON_DELAY_MS 20

// Geen klokdeling, scherm ververst met 79 Hz.
static const uint8_t FRAME_RATE_SETTINGS[] = {0x00, 0x18};

// Scaninstellingen de laatste byte (0x27) betekent 320 beeldlijnen.
static const uint8_t DISPLAY_FUNCTION_SETTINGS[] = {0x08, 0x82, 0x27};

/*
 * Gammacorrectie: bepaalt hoe helderheidsniveaus worden weergegeven.
 * Dit zijn veelgebruikte kalibratiewaarden voor ILI9341-schermen, geen
 * berekende getallen. Alleen aanpassen met de datasheet erbij.
 */
static const uint8_t POSITIVE_GAMMA[] = {
    0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
    0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00};

static const uint8_t NEGATIVE_GAMMA[] = {
    0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
    0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F};

static void select_lcd(void)
{
    PORTB &= ~(1 << LCD_CS);
}

static void deselect_lcd(void)
{
    PORTB |= (1 << LCD_CS);
}

static void set_command_mode(void)
{
    PORTB &= ~(1 << LCD_DC);
}

static void set_data_mode(void)
{
    PORTB |= (1 << LCD_DC);
}

static void send_command_data(uint8_t command, const uint8_t *data,
                              uint8_t length)
{
    select_lcd();
    set_command_mode();
    spi_write(command);

    if (length)
    {
        set_data_mode();
        for (uint8_t i = 0; i < length; i++)
        {
            spi_write(data[i]);
        }
    }

    deselect_lcd();
}

static void send_command(uint8_t command)
{
    send_command_data(command, NULL, 0);
}

static void send_command_byte(uint8_t command, uint8_t value)
{
    send_command_data(command, &value, 1);
}

// Verstuurt een begin- en eindadres als 16-bit waarden, hoge byte eerst.
static void write_address_range(uint8_t command, uint16_t start, uint16_t end)
{
    set_command_mode();
    spi_write(command);
    set_data_mode();

    spi_write(start >> 8);
    spi_write(start);
    spi_write(end >> 8);
    spi_write(end);
}

/*
 * Stelt het rechthoekige tekengebied in en start het schrijven naar het
 * schermgeheugen. CS blijft bewust laag: daarna volgen de pixelkleuren
 * via write_color(), af te sluiten met end_write().
 */
void window_begin(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    select_lcd();

    write_address_range(LCD_CMD_COLUMN_ADDRESS_SET, x1, x2);
    write_address_range(LCD_CMD_PAGE_ADDRESS_SET, y1, y2);

    set_command_mode();
    spi_write(LCD_CMD_MEMORY_WRITE);
    set_data_mode();
}

void end_write(void)
{
    deselect_lcd();
}

// Kleur in RGB565-formaat, hoge byte eerst.
void write_color(uint16_t color)
{
    spi_write(color >> 8);
    spi_write(color);
}

// Tekent een horizontale lijn. De lijn wordt afgekapt op de schermranden,
// zodat er nooit buiten het scherm geschreven wordt.
static void draw_horizontal_line(int x1, int x2, int y, uint16_t color)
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
        write_color(color);
    }

    end_write();
}

void lcd_draw_ball(int x, int y, uint16_t color)
{
    const int radius_squared = BALL_RADIUS * BALL_RADIUS;

    /*
     * Tekent een gevulde cirkel als stapel horizontale lijnen. Per rij dy
     * wordt de grootste halve breedte dx gezocht waarbij het punt nog
     * binnen de cirkel valt: dx^2 + dy^2 <= r^2 (stelling van Pythagoras).
     */
    for (int dy = -BALL_RADIUS; dy <= BALL_RADIUS; dy++)
    {
        int dx = 0;

        while ((dx + 1) * (dx + 1) + dy * dy <= radius_squared)
        {
            dx++;
        }

        draw_horizontal_line(x - dx, x + dx, y + dy, color);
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
        int rx = dx * cos_values[direction] - dy * sin_values[direction];

        int ry = dx * sin_values[direction] + dy * cos_values[direction];

        rx = (rx >= 0) ? (rx + 50) / 100 : (rx - 50) / 100;
        ry = (ry >= 0) ? (ry + 50) / 100 : (ry - 50) / 100;

        draw_horizontal_line(x + rx, x + rx, y + ry, color);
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
            ".....OO......"};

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
            case 'O':
                pixel_color = PLAYER_OUTLINE;
                break;
            case 'S':
                pixel_color = shadow;
                break;
            case 'H':
                pixel_color = PLAYER_SKIN;
                break;
            case 'L':
                pixel_color = highlight;
                break;
            default:
                pixel_color = color;
                break;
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

            draw_horizontal_line(x + start - 6, x + col - 1 - 6,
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

void lcd_fill_screen(uint16_t color)
{
    // uint32_t is nodig want 240 x 320 = 76800 pixels
    const uint32_t pixel_count = (uint32_t)LCD_WIDTH * LCD_HEIGHT;

    window_begin(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);

    for (uint32_t i = 0; i < pixel_count; i++)
    {
        write_color(color);
    }

    end_write();
}

void lcd_init(void)
{
    DDRB |= (1 << LCD_CS) | (1 << LCD_DC);
    deselect_lcd();
    set_data_mode();
    spi_init();

    /*
     * Opstartvolgorde volgens de datasheet: eerst reset en sleep-out met
     * wachttijd, dan de instellingen, en pas daarna het scherm aanzetten.
     */
    send_command(LCD_CMD_SOFTWARE_RESET);
    _delay_ms(RESET_DELAY_MS);
    send_command(LCD_CMD_SLEEP_OUT);
    _delay_ms(SLEEP_OUT_DELAY_MS);

    send_command_byte(LCD_CMD_PIXEL_FORMAT, PIXEL_FORMAT_16_BIT);
    send_command_byte(LCD_CMD_MEMORY_ACCESS_CONTROL, MADCTL_MV | MADCTL_BGR);
    send_command_data(LCD_CMD_FRAME_RATE_CONTROL, FRAME_RATE_SETTINGS,
                      sizeof(FRAME_RATE_SETTINGS));
    send_command_data(LCD_CMD_DISPLAY_FUNCTION_CONTROL,
                      DISPLAY_FUNCTION_SETTINGS,
                      sizeof(DISPLAY_FUNCTION_SETTINGS));
    send_command_data(LCD_CMD_POSITIVE_GAMMA, POSITIVE_GAMMA,
                      sizeof(POSITIVE_GAMMA));
    send_command_data(LCD_CMD_NEGATIVE_GAMMA, NEGATIVE_GAMMA,
                      sizeof(NEGATIVE_GAMMA));

    send_command(LCD_CMD_DISPLAY_ON);
    _delay_ms(DISPLAY_ON_DELAY_MS);

    // Schermgeheugen bevat na opstarten willekeurige pixels; eerst wissen.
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
                    draw_horizontal_line(
                        x + col * scale + dx,
                        x + col * scale + dx,
                        y + row * scale + dy,
                        pixel_color);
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
    draw_horizontal_line(x, x + width - 1, y, color);

    draw_horizontal_line(x, x + width - 1, y + height - 1, color);

    for (int i = 0; i < height; i++)
    {
        draw_horizontal_line(x, x, y + i, color);
    }

    for (int i = 0; i < height; i++)
    {
        draw_horizontal_line(x + width - 1, x + width - 1, y + i, color);
    }
}

void lcd_fill_rect(int x, int y, int width, int height, uint16_t color)
{
    if (width <= 0 || height <= 0)
        return;

    int x2 = x + width - 1;
    int y2 = y + height - 1;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;

    if (x2 >= LCD_WIDTH)
        x2 = LCD_WIDTH - 1;
    if (y2 >= LCD_HEIGHT)
        y2 = LCD_HEIGHT - 1;

    if (x > x2 || y > y2)
        return;

    window_begin(x, y, x2, y2);

    for (int i = 0; i < (x2 - x + 1) * (y2 - y + 1); i++)
    {
        write_color(color);
    }

    end_write();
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
    draw_horizontal_line(x + 11, x + 12, y + 7, color);
    draw_horizontal_line(x + 9, x + 12, y + 8, color);
    draw_horizontal_line(x + 7, x + 12, y + 9, color);
    draw_horizontal_line(x + 5, x + 12, y + 10, color);
    draw_horizontal_line(x + 3, x + 12, y + 11, color);
    draw_horizontal_line(x + 3, x + 12, y + 12, color);
    draw_horizontal_line(x + 3, x + 12, y + 13, color);
    draw_horizontal_line(x + 5, x + 12, y + 14, color);
    draw_horizontal_line(x + 7, x + 12, y + 15, color);
    draw_horizontal_line(x + 9, x + 12, y + 16, color);
    draw_horizontal_line(x + 11, x + 12, y + 17, color);

    draw_horizontal_line(x + 15, x + 16, y + 7, color);
    draw_horizontal_line(x + 17, x + 18, y + 8, color);
    draw_horizontal_line(x + 18, x + 19, y + 9, color);
    draw_horizontal_line(x + 19, x + 20, y + 10, color);
    draw_horizontal_line(x + 19, x + 20, y + 11, color);
    draw_horizontal_line(x + 20, x + 21, y + 12, color);
    draw_horizontal_line(x + 20, x + 21, y + 13, color);
    draw_horizontal_line(x + 19, x + 20, y + 14, color);
    draw_horizontal_line(x + 19, x + 20, y + 15, color);
    draw_horizontal_line(x + 18, x + 19, y + 16, color);
    draw_horizontal_line(x + 17, x + 18, y + 17, color);
    draw_horizontal_line(x + 15, x + 16, y + 18, color);

    draw_horizontal_line(x + 20, x + 21, y + 3, color);
    draw_horizontal_line(x + 22, x + 23, y + 4, color);
    draw_horizontal_line(x + 23, x + 24, y + 5, color);
    draw_horizontal_line(x + 24, x + 25, y + 6, color);
    draw_horizontal_line(x + 25, x + 26, y + 7, color);
    draw_horizontal_line(x + 26, x + 27, y + 8, color);
    draw_horizontal_line(x + 26, x + 27, y + 9, color);
    draw_horizontal_line(x + 27, x + 28, y + 10, color);
    draw_horizontal_line(x + 27, x + 28, y + 11, color);
    draw_horizontal_line(x + 27, x + 28, y + 12, color);
    draw_horizontal_line(x + 27, x + 28, y + 13, color);
    draw_horizontal_line(x + 27, x + 28, y + 14, color);
    draw_horizontal_line(x + 26, x + 27, y + 15, color);
    draw_horizontal_line(x + 26, x + 27, y + 16, color);
    draw_horizontal_line(x + 25, x + 26, y + 17, color);
    draw_horizontal_line(x + 24, x + 25, y + 18, color);
    draw_horizontal_line(x + 23, x + 24, y + 19, color);
    draw_horizontal_line(x + 22, x + 23, y + 20, color);
    draw_horizontal_line(x + 20, x + 21, y + 21, color);
}

void draw_heart(int x, int y, uint16_t color)
{
    draw_horizontal_line(x + 2, x + 5, y, color);
    draw_horizontal_line(x + 9, x + 12, y, color);

    draw_horizontal_line(x + 1, x + 6, y + 1, color);
    draw_horizontal_line(x + 8, x + 13, y + 1, color);

    draw_horizontal_line(x, x + 14, y + 2, color);
    draw_horizontal_line(x, x + 14, y + 3, color);
    draw_horizontal_line(x + 1, x + 13, y + 4, color);
    draw_horizontal_line(x + 2, x + 12, y + 5, color);
    draw_horizontal_line(x + 3, x + 11, y + 6, color);
    draw_horizontal_line(x + 4, x + 10, y + 7, color);
    draw_horizontal_line(x + 5, x + 9, y + 8, color);
    draw_horizontal_line(x + 6, x + 8, y + 9, color);
    draw_horizontal_line(x + 7, x + 7, y + 10, color);
}

// Het aantal resterende levens van de speler in de HUD tekenen
void lcd_draw_lives(int8_t player1_lives, int8_t player2_lives)
{
    int start_x_p1 = 10;
    int start_x_p2 = 255;
    int start_y = 7;
    int spacing = 22;

    // Oude levens wissen
    lcd_fill_rect(0, 0, LCD_WIDTH, HUD_HEIGHT, BLACK);

    // Levens tekenen speler 1
    for (int i = 0; i < player1_lives; i++)
    {
        draw_heart(start_x_p1 + i * spacing, start_y, RED);
    }

    // Levens tekenen speler 2
    for (int i = 0; i < player2_lives; i++)
    {
        draw_heart(start_x_p2 + i * spacing, start_y, BLUE);
    }

    // Pauzeknop opnieuw tekenen
    lcd_draw_pause_button();
}

void lcd_draw_gained_coins(int8_t player1_coins, int8_t player2_coins)
{
    int start_x_p1 = 10;
    int start_x_p1_number = 25;
    int start_x_p2 = 300;
    int start_x_p2_number = 290;
    int start_y_coin = 7;
    int start_y_number = 9;

    // Oude coins wissen
    lcd_fill_rect(0, 0, LCD_WIDTH, HUD_HEIGHT, BLACK);

    // Coins tekenen speler 1
    lcd_draw_coin(start_x_p1, start_y_coin);
    char coins_buffer_p1[12];

    snprintf(coins_buffer_p1, sizeof(coins_buffer_p1), "%d", player1_coins);
    lcd_draw_string(start_x_p1_number, start_y_number, coins_buffer_p1, RED, BLACK, 1);

    // Coins tekenen speler 2
    lcd_draw_coin(start_x_p2, start_y_coin);
    char coins_buffer_p2[12];

    snprintf(coins_buffer_p2, sizeof(coins_buffer_p2), "%d", player2_coins);
    lcd_draw_string(start_x_p2_number, start_y_number, coins_buffer_p2, BLUE, BLACK, 1);

    // Pauzeknop opnieuw tekenen
    lcd_draw_pause_button();
}

void lcd_draw_hud(int8_t player1_lives, int8_t player2_lives)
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
    lcd_draw_lives(player1_lives, player2_lives);
}

void lcd_draw_hud_plunder(int8_t player1_coins, int8_t player2_coins)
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

    // Coins tekenen
    lcd_draw_gained_coins(player1_coins, player2_coins);
}

// Tekent klok tijdens het spel
void lcd_draw_clock(GameScreen game_mode)
{
    uint32_t seconds;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if(game_mode == PLAYING_SURVIVAL){
            seconds = game_seconds;
        }
        else {
            seconds = countdown_seconds;
        }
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

// Tekent klok op gameover scherm met de gespeelde tijd
void lcd_draw_clock_game_over(void)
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

    char display_buffer[12];
    sprintf(display_buffer, "TIJD: %s", buffer);
    lcd_draw_string(90, 90, display_buffer, WHITE, BLACK, 2);
}

/**
 * @brief Tekent de pauzeknop in de HUD.
 */
void lcd_draw_pause_button(void)
{
    lcd_draw_rect(220, 2, 28, 21, YELLOW);

    lcd_fill_rect(228, 7, 4, 11, YELLOW);
    lcd_fill_rect(236, 7, 4, 11, YELLOW);
}

void lcd_draw_background(int8_t player1_lives, int8_t player2_lives)
{
    // Scherm tijdelijk uitschakelen
    send_command(0x28);

    // Volledige achtergrond inclusief details tekenen
    lcd_draw_background_region(0, HUD_HEIGHT, LCD_WIDTH, LCD_HEIGHT - HUD_HEIGHT);
    lcd_draw_hud(player1_lives, player2_lives);

    // Scherm weer inschakelen
    send_command(0x29);
}

void lcd_draw_background_plunder(int8_t player1_coins, int8_t player2_coins)
{
    // Scherm tijdelijk uitschakelen
    send_command(0x28);

    // Volledige achtergrond inclusief details tekenen
    lcd_draw_background_region(0, HUD_HEIGHT, LCD_WIDTH, LCD_HEIGHT - HUD_HEIGHT);
    lcd_draw_hud_plunder(player1_coins, player2_coins);

    // Scherm weer inschakelen
    send_command(0x29);
}

void lcd_draw_coin(int x, int y)
{
    // Zwarte buitenrand
    draw_horizontal_line(x + 3, x + 6, y, BLACK);
    draw_horizontal_line(x + 1, x + 8, y + 1, BLACK);
    draw_horizontal_line(x, x + 9, y + 2, BLACK);
    draw_horizontal_line(x, x + 9, y + 3, BLACK);
    draw_horizontal_line(x, x + 9, y + 4, BLACK);
    draw_horizontal_line(x, x + 9, y + 5, BLACK);
    draw_horizontal_line(x, x + 9, y + 6, BLACK);
    draw_horizontal_line(x, x + 9, y + 7, BLACK);
    draw_horizontal_line(x + 1, x + 8, y + 8, BLACK);
    draw_horizontal_line(x + 3, x + 6, y + 9, BLACK);

    // Gele binnenkant
    draw_horizontal_line(x + 3, x + 6, y + 1, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 2, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 3, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 4, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 5, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 6, YELLOW);
    draw_horizontal_line(x + 1, x + 8, y + 7, YELLOW);
    draw_horizontal_line(x + 3, x + 6, y + 8, YELLOW);

    // Oranje streep
    draw_horizontal_line(x + 4, x + 5, y + 3, ORANGE);
    draw_horizontal_line(x + 4, x + 5, y + 4, ORANGE);
    draw_horizontal_line(x + 4, x + 5, y + 5, ORANGE);
    draw_horizontal_line(x + 4, x + 5, y + 6, ORANGE);
}