#ifndef NUNCHUCK_H
#define NUNCHUCK_H
#include <stdint.h>
typedef struct { uint8_t joy_x,joy_y,button_z,button_c; } NunchuckData;
uint8_t nunchuck_init(void);
uint8_t nunchuck_read(NunchuckData *data);
#endif
