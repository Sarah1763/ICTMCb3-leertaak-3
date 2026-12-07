#ifndef I2C_H
#define I2C_H
#include <stdint.h>
void i2c_init(void);
uint8_t i2c_start(uint8_t address);
uint8_t i2c_write(uint8_t value);
uint8_t i2c_read(uint8_t ack,uint8_t *value);
void i2c_stop(void);
#endif
