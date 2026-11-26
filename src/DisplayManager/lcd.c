#include "lcd.h"
#include "spi.h"
#include "../config.h"

#include <stddef.h>
#include <util/delay.h>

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
// kleurvolgorde. Zodat het beeld in portretstand goed om en de kleuren klopen

#define MADCTL_MIRROR_X 0x40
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
    0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00
};

static const uint8_t NEGATIVE_GAMMA[] = {
    0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
    0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F
};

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
static void window_begin(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    select_lcd();

    write_address_range(LCD_CMD_COLUMN_ADDRESS_SET, x1, x2);
    write_address_range(LCD_CMD_PAGE_ADDRESS_SET, y1, y2);

    set_command_mode();
    spi_write(LCD_CMD_MEMORY_WRITE);
    set_data_mode();
}

static void end_write(void)
{
    deselect_lcd();
}

// Kleur in RGB565-formaat, hoge byte eerst.
static void write_color(uint16_t color)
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
    send_command_byte(LCD_CMD_MEMORY_ACCESS_CONTROL,
                      MADCTL_MIRROR_X | MADCTL_BGR);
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