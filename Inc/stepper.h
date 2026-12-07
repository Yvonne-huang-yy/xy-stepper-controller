/* Two DRV8825 outputs at 1/16 microstepping and 800 STEP pulses/mm. */
#ifndef STEPPER_H
#define STEPPER_H

#include <stdint.h>

#define STEPPER_M1          0
#define STEPPER_M2          1

#define STEPPER_DIR_FWD     0
#define STEPPER_DIR_REV     1

#define STEPPER_FREQ_MIN        500
#define STEPPER_FREQ_MAX        4000
#define STEPPER_FREQ_HIGH_SPEED 4000

#define STEPPER_PULSES_PER_MM   800UL

#define STEPPER_ACCEL_STEPS     10

/* Use this sentinel to run without a finite pulse count. */
#define STEPPER_MODE_CONTINUOUS  ((int32_t)-1)

/** Configure STEP, DIR and enable pins, then initialize TIM2 and TIM3. */
void STEPPER_Init(void);

/** Start a fixed-length move at the requested frequency in hertz. */
void STEPPER_Move(uint8_t motor, uint8_t dir, uint32_t pulses, uint16_t freq_hz);

/** Run until STEPPER_Stop is called. */
void STEPPER_MoveContinuous(uint8_t motor, uint8_t dir, uint16_t freq_hz);

/** Queue a frequency change for the next timer update. */
void STEPPER_SetFrequency(uint8_t motor, uint16_t freq_hz);

/** Start a finite move with a pulse-count-based ramp from 500 to 1500 Hz. */
void STEPPER_MoveAccel(uint8_t motor, uint8_t dir, uint32_t pulses);

/** Extend an active finite move and queue a frequency change. */
void STEPPER_AddPulses(uint8_t motor, uint32_t add_pulses, uint16_t freq_hz);

/** Stop the selected motor and disable its driver. */
void STEPPER_Stop(uint8_t motor);

/** Return whether the selected motor is running. */
uint8_t STEPPER_IsBusy(uint8_t motor);

/* ========================= Position Tracking ========================= */
/** Return signed STEP pulses relative to the software origin. */
int32_t STEPPER_GetPosition(uint8_t motor);

/** Reset the selected motor's software position to zero. */
void STEPPER_ResetPosition(uint8_t motor);

/** Return the commanded pulse frequency, or zero when stopped. */
uint16_t STEPPER_GetFrequency(uint8_t motor);

/* ========================= Stall Detection ========================= */
/** Return and clear the pulses dispatched since the last sample. */
uint32_t STEPPER_GetAndClearDispatched(uint8_t motor);

/** Read the selected motor's stall flag. */
uint8_t STEPPER_IsStalled(uint8_t motor);

/** Set the selected motor's stall flag. */
void STEPPER_SetStall(uint8_t motor);

/** Clear the selected motor's stall flag. */
void STEPPER_ClearStall(uint8_t motor);

/** Stop both motors. */
void STEPPER_StopAll(void);

#endif /* STEPPER_H */
