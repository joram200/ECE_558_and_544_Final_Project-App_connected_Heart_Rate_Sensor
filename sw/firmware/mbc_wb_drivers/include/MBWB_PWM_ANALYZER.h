/**
 * @file	MBWB_PWM_ANALYZER.h
 * @brief	Header file for the API implementation for the PWM analyzer
 *
 * @author	Matthew Hardenburgh
 * @date	10/23/26
 * @version	1.0
 *
 */

#ifndef MBWB_PWMA_H
#define MBWB_PWMA_H

#include "MBWB_L.h"
#include "xil_types.h"
#include "xstatus.h"

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief user can use this enum to select red, green or blue PWM analyzer to get or set.
*/
typedef enum
{
    MBWB_PWMA_BLUE = 0,
    MBWB_PWMA_GREEN = 1,
    MBWB_PWMA_RED = 2
} MBWB_PWMA_pwmSel_t;

/**
 * @brief Fetches the peripheral ID from the peripheral ID register. Useful for debugging
 * @return 0xDEADBEEF
*/
uint32_t MBWB_PWMA_readIdReg();

/**
 * @brief Initialize the PWMA peripheral, enable inputs, set the base address
 * @param BaseAddress. Base addr of the peripheral
 * @return No return
*/
void MBWB_PWMA_initialize(UINTPTR BaseAddress);

/**
 * @brief Get the frequency (in clock cycles) of the PWM.
 * @param pwm. Select either R, G, or B to read value from.
 * @return Frequency of the PWM in clock cycles.
*/
uint32_t MBWB_PWMA_getFreq(MBWB_PWMA_pwmSel_t pwm);

/**
 * @brief Get the duty cycle (in clock cycles) of the PWM.
 * @param pwm. Select either R, G, or B to read value from.
 * @return Duty cycle of the PWM in clock cycles.
*/
uint32_t MBWB_PWMA_getDutyCycle(MBWB_PWMA_pwmSel_t pwm);

/**
 * @brief Get the raw input from the PWM. Should be used for debugging only.
 * @param pwm. Select either R, G, or B to read value from.
 * @return Raw state of the PWM signal. 
*/
uint32_t MBWB_PWMA_getInputStatus(MBWB_PWMA_pwmSel_t pwm);

/**
 * @brief Enable/disable input from PWM signal. 
 * @param pwm. Select either R, G, or B to set a value to.
 * @param enable. Use 0x1 to enable, 0x0 to disable.
 * @return No return. 
*/
void MBWB_PWMA_enableInput(MBWB_PWMA_pwmSel_t pwm, uint32_t enable);

/**
 * @brief Get if input from PWM signal is enabled. 
 * @return 1 if enabled, 0 if not. 
*/
uint32_t MBWB_PWMA_getInputEnabled();

/**
 * @brief Clear frequency counter register. 
 * @param pwm. Select either R, G, or B to clear.
 * @return No return. 
*/
void MBWB_PWMA_clearFreq(MBWB_PWMA_pwmSel_t pwm);

/**
 * @brief Clear duty cycle counter register. 
 * @param pwm. Select either R, G, or B to clear.
 * @return No return. 
*/
void MBWB_PWMA_clearDutyCycle(MBWB_PWMA_pwmSel_t pwm);

#endif //MBWB_PWMA_H