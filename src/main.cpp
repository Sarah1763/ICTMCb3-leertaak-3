#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdlib.h>

// Configuration
#define LCD_WIDTH       240
#define LCD_HEIGHT      320

#define LCD_CS          PB2       
#define LCD_DC          PB1       

#define NUNCHUCK_ADDR   0x52

#define BLACK           0x0000
#define RED             0xF800

#define BALL_RADIUS     6
#define BALL_STEP       2

#define JOY_CENTER_X    128
#define JOY_CENTER_Y    139
#define DEAD_ZONE       15

#define TWI_TIMEOUT     60000UL

static int ball_x = LCD_WIDTH / 2;
static int ball_y = LCD_HEIGHT / 2;
static uint8_t nunchuck_data[6];

// UART 
static void uart_init(void)
{
    UBRR0H = 0;
    UBRR0L = 103;
    UCSR0A = 0;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

static void uart_send_char(char c)
{
    while (!(UCSR0A & (1 << UDRE0))) {
    }
    UDR0 = c;
}

static void uart_send_string(const char *s)
{
    while (*s) {
        uart_send_char(*s++);
    }
}

static void uart_send_number(uint8_t value)
{
    char buffer[4];
    itoa(value, buffer, 10);
    uart_send_string(buffer);
}

static void uart_print_joystick(uint8_t x, uint8_t y)
{
    uart_send_string("X=");
    uart_send_number(x);
    uart_send_string("  Y=");
    uart_send_number(y);
    uart_send_string("\r\n");
}

// SPI
static void spi_init(void)
{
    DDRB |= (1 << PB3) | (1 << PB5) | (1 << PB2);

    SPCR = (1 << SPE) | (1 << MSTR);
    SPSR = (1 << SPI2X);       
}

static void spi_write(uint8_t value)
{
    SPDR = value;
    while (!(SPSR & (1 << SPIF))) {
    }
}

// LCD
static void lcd_select(void)
{
    PORTB &= ~(1 << LCD_CS);
}

static void lcd_deselect(void)
{
    PORTB |= (1 << LCD_CS);
}

static void lcd_command_data(uint8_t command,
                             const uint8_t *data,
                             uint8_t count)
{
    lcd_select();

    PORTB &= ~(1 << LCD_DC);      
    spi_write(command);

    if (count > 0) {
        PORTB |= (1 << LCD_DC);  
        for (uint8_t i = 0; i < count; i++) {
            spi_write(data[i]);
        }
    }

    lcd_deselect();
}

static void lcd_command(uint8_t command)
{
    lcd_command_data(command, 0, 0);
}

static void lcd_command_1(uint8_t command, uint8_t value)
{
    lcd_command_data(command, &value, 1);
}

static void lcd_set_window_begin(uint16_t x1, uint16_t y1,
                                  uint16_t x2, uint16_t y2)
{
    uint8_t d[4];

    lcd_select();

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2A);
    PORTB |= (1 << LCD_DC);
    d[0] = (uint8_t)(x1 >> 8);
    d[1] = (uint8_t)x1;
    d[2] = (uint8_t)(x2 >> 8);
    d[3] = (uint8_t)x2;
    for (uint8_t i = 0; i < 4; i++) spi_write(d[i]);

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2B);
    PORTB |= (1 << LCD_DC);
    d[0] = (uint8_t)(y1 >> 8);
    d[1] = (uint8_t)y1;
    d[2] = (uint8_t)(y2 >> 8);
    d[3] = (uint8_t)y2;
    for (uint8_t i = 0; i < 4; i++) spi_write(d[i]);

    PORTB &= ~(1 << LCD_DC);
    spi_write(0x2C);
    PORTB |= (1 << LCD_DC);
}

static void lcd_end_write(void)
{
    lcd_deselect();
}

static void lcd_write_color(uint16_t color)
{
    spi_write((uint8_t)(color >> 8));
    spi_write((uint8_t)color);
}

static void lcd_draw_hline(int x1, int x2, int y, uint16_t color)
{
    if (y < 0 || y >= LCD_HEIGHT) return;
    if (x1 < 0) x1 = 0;
    if (x2 >= LCD_WIDTH) x2 = LCD_WIDTH - 1;
    if (x1 > x2) return;

    lcd_set_window_begin((uint16_t)x1, (uint16_t)y,
                         (uint16_t)x2, (uint16_t)y);

    for (int x = x1; x <= x2; x++) {
        lcd_write_color(color);
    }

    lcd_end_write();
}

static void lcd_draw_ball(int x, int y, uint16_t color)
{
    const int r = BALL_RADIUS;

    for (int dy = -r; dy <= r; dy++) {
        int dx = 0;

        while (((dx + 1) * (dx + 1) + dy * dy) <= r * r) {
            dx++;
        }

        lcd_draw_hline(x - dx, x + dx, y + dy, color);
    }
}

static void lcd_fill_screen(uint16_t color)
{
    lcd_set_window_begin(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);

    for (uint32_t i = 0; i < (uint32_t)LCD_WIDTH * LCD_HEIGHT; i++) {
        lcd_write_color(color);
    }

    lcd_end_write();
}

static void lcd_init(void)
{
    DDRB |= (1 << LCD_CS) | (1 << LCD_DC);
    lcd_deselect();
    PORTB |= (1 << LCD_DC);

    spi_init();

    lcd_command(0x01);          
    _delay_ms(120);

    lcd_command(0x11);           
    _delay_ms(120);

    lcd_command_1(0x3A, 0x55);   
    lcd_command_1(0x36, 0x48);   

    {
        const uint8_t d[] = {0x00, 0x18};
        lcd_command_data(0xB1, d, sizeof(d));
    }

    {
        const uint8_t d[] = {0x08, 0x82, 0x27};
        lcd_command_data(0xB6, d, sizeof(d));
    }

    {
        const uint8_t d[] = {
            0x0F, 0x31, 0x2B, 0x0C, 0x0E,
            0x08, 0x4E, 0xF1, 0x37, 0x07,
            0x10, 0x03, 0x0E, 0x09, 0x00
        };
        lcd_command_data(0xE0, d, sizeof(d));
    }

    {
        const uint8_t d[] = {
            0x00, 0x0E, 0x14, 0x03, 0x11,
            0x07, 0x31, 0xC1, 0x48, 0x08,
            0x0F, 0x0C, 0x31, 0x36, 0x0F
        };
        lcd_command_data(0xE1, d, sizeof(d));
    }

    lcd_command(0x29);          
    _delay_ms(20);

    lcd_fill_screen(BLACK);
}

// I2C/TWI
static void i2c_init(void)
{
    TWSR = 0x00;                 
    TWBR = 72;                   
    TWCR = (1 << TWEN);
}

static uint8_t twi_wait(void)
{
    uint32_t timeout = TWI_TIMEOUT;

    while (!(TWCR & (1 << TWINT))) {
        if (--timeout == 0) return 0;
    }

    return 1;
}

static uint8_t i2c_start(uint8_t address)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (!twi_wait()) return 0;

    uint8_t status = TWSR & 0xF8;
    if (status != 0x08 && status != 0x10) return 0;

    TWDR = address;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (!twi_wait()) return 0;

    status = TWSR & 0xF8;

    if ((address & 1) == 0) {
        return (status == 0x18);  
    } else {
        return (status == 0x40);  
    }
}

static uint8_t i2c_write(uint8_t value)
{
    TWDR = value;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (!twi_wait()) return 0;

    return ((TWSR & 0xF8) == 0x28); 
}

static uint8_t i2c_read(uint8_t ack, uint8_t *value)
{
    if (ack) {
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    } else {
        TWCR = (1 << TWINT) | (1 << TWEN);
    }

    if (!twi_wait()) return 0;

    uint8_t status = TWSR & 0xF8;

    if (ack && status != 0x50) return 0;
    if (!ack && status != 0x58) return 0;

    *value = TWDR;
    return 1;
}

static void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

// Nunchuck
static uint8_t nunchuck_init(void)
{
    if (!i2c_start((NUNCHUCK_ADDR << 1) | 0)) {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(0x40) || !i2c_write(0x00)) {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(100);
    return 1;
}

static uint8_t nunchuck_read(void)
{
    if (!i2c_start((NUNCHUCK_ADDR << 1) | 0)) {
        i2c_stop();
        return 0;
    }

    if (!i2c_write(0x00)) {
        i2c_stop();
        return 0;
    }

    i2c_stop();
    _delay_ms(3);

    if (!i2c_start((NUNCHUCK_ADDR << 1) | 1)) {
        i2c_stop();
        return 0;
    }

    for (uint8_t i = 0; i < 6; i++) {
        if (!i2c_read(i < 5, &nunchuck_data[i])) {
            i2c_stop();
            return 0;
        }
    }

    i2c_stop();
    return 1;
}

// Gameplay
static void update_ball(uint8_t joy_x, uint8_t joy_y)
{
    if (joy_x < (JOY_CENTER_X - DEAD_ZONE)) {
        ball_x -= BALL_STEP;
    } else if (joy_x > (JOY_CENTER_X + DEAD_ZONE)) {
        ball_x += BALL_STEP;
    }

    if (joy_y < (JOY_CENTER_Y - DEAD_ZONE)) {
        ball_y += BALL_STEP;
    } else if (joy_y > (JOY_CENTER_Y + DEAD_ZONE)) {
        ball_y -= BALL_STEP;
    }

    if (ball_x < BALL_RADIUS) {
        ball_x = BALL_RADIUS;
    }
    if (ball_x > LCD_WIDTH - BALL_RADIUS - 1) {
        ball_x = LCD_WIDTH - BALL_RADIUS - 1;
    }
    if (ball_y < BALL_RADIUS) {
        ball_y = BALL_RADIUS;
    }
    if (ball_y > LCD_HEIGHT - BALL_RADIUS - 1) {
        ball_y = LCD_HEIGHT - BALL_RADIUS - 1;
    }
}

// IR protocol
static void ir_init(void)
{
    DDRD |= (1 << DDD6);

    TCCR0A = 0;
    TCCR0B = 0;
    TCNT0 = 0;

    OCR0A = 210;
}

static void ir_mark(uint16_t duration_us)
{
    TCNT0 = 0;
    TCCR0A = (1 << WGM01) | (1 << COM0A0);
    TCCR0B = (1 << CS00);

    while (duration_us >= 1000) {
        duration_us -= 1000;
    }

    while (duration_us >= 100) {
        duration_us -= 100;
    }

    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    PORTD &= ~(1 << PORTD6);
}

static void ir_space(uint16_t duration_us)
{
    TCCR0B = 0;
    TCCR0A = (1 << WGM01);
    PORTD &= ~(1 << PORTD6);

    while (duration_us >= 1000) {
        duration_us -= 1000;
    }

    while (duration_us >= 100) {
        duration_us -= 100;
    }
}

static void ir_send_bit(uint8_t bit)
{
    ir_mark(500);

    if (bit) {
        ir_space(1500);
    } else {
        ir_space(500);
    }
}

static void ir_send_byte(uint8_t value)
{
    for (uint8_t i = 0; i < 8; i++) {
        ir_send_bit((value & 0x80) != 0);
        value <<= 1;
    }
}

static void ir_send_position(uint16_t x, uint16_t y)
{
    uint8_t packet[5];

    packet[0] = (uint8_t)(x >> 8);
    packet[1] = (uint8_t)x;
    packet[2] = (uint8_t)(y >> 8);
    packet[3] = (uint8_t)y;

    packet[4] = 0xA7 ^ packet[0] ^
                packet[1] ^ packet[2] ^ packet[3];

    ir_mark(3000);
    ir_space(1500);

    ir_send_byte(0xA7);

    for (uint8_t i = 0; i < 5; i++) {
        ir_send_byte(packet[i]);
    }

    ir_mark(500);
    ir_space(3000);
}

// Main
int main(void)
{
    uint8_t joy_x;
    uint8_t joy_y;
    uint8_t loop_count = 0;

    uart_init();
    i2c_init();
    lcd_init();
    ir_init();

    lcd_draw_ball(ball_x, ball_y, RED);

    while (1) {
        int old_x = ball_x;
        int old_y = ball_y;

        if (nunchuck_read()) {
            joy_x = nunchuck_data[0];
            joy_y = nunchuck_data[1];

            update_ball(joy_x, joy_y);

            if (old_x != ball_x || old_y != ball_y) {
                lcd_draw_ball(old_x, old_y, BLACK);
                lcd_draw_ball(ball_x, ball_y, RED);
            }

            loop_count++;
            if (loop_count >= 5) {
                uart_print_joystick(joy_x, joy_y);

                ir_send_position((uint16_t)ball_x,
                                (uint16_t)ball_y);

                loop_count = 0;
            }
        }
    }

    return 0;
}