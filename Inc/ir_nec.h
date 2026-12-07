#ifndef IR_NEC_H
#define IR_NEC_H

#include <stdint.h>

typedef void (*ir_nec_callback_t)(uint16_t addr, uint16_t cmd, uint8_t repeat);
void IR_NEC_Init(ir_nec_callback_t callback);
void IR_NEC_Poll(void);
void IR_NEC_Deinit(void);

#endif /* IR_NEC_H */
