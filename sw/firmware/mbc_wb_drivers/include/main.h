/**
 * @file	main.h
 * @brief	header for main application
 *
 * @author	Matthew Hardenburgh
 * @date	10/23/26
 * @version	1.0
 *
 */

#ifndef MAIN_H
#define MAIN_H
#include "MBWB_BIO.h"
#include "MBWB_SSEG.h"
#include "MBWB_PWM_ANALYZER.h"
#include "sleep.h"
#include "xil_printf.h"
#include "xil_types.h"

#include <stddef.h>
#include <stdint.h>

 /*
 * The following defines and interrupt functions are from From Roy Kravitz, in
 * test_mbwb_timer_boardio_irq.c 
 * IRQ_ENABLE and IRQ_STATUS use the same bit positions as BOARD_IN:
 *   buttons  -> bits [31:27]
 *   switches -> bits [15:0]
 */
#define BOARDIO_BUTTON_IRQ_MASK          0xF8000000U
#define BOARDIO_SWITCH_IRQ_MASK          0x0000FFFFU
#define BOARDIO_INPUT_IRQ_MASK           (BOARDIO_BUTTON_IRQ_MASK | BOARDIO_SWITCH_IRQ_MASK)
#define MBWB_BIO_INTERRUPT_PARENT    XPAR_XTMRCTR_1_INTERRUPT_PARENT
/**
 * @brief Board IO handler based on the ISR handler from Roy Kravitz's examples
 * @param CallBackRef used to integrate into the interrupt system
 * @return No return
*/
static void BoardIoIntrHandler(void *CallBackRef);
/**
 * @brief Initialize board io interrupt. Copied directly from the example provided
 * by Roy Kravitz
*/
static XStatus InitBoardIoInterrupt(void);

/**
 * Everything below I made
*/

/**
 * enums to ID which RGB to increment. Eliminates magic numbers.
*/
typedef enum
{
    red,
    green,
    blue
} rgb_t;

/**
 * Map buttons to their colors.
 * BTNR = 0x1
 * BTNL = 0x2
 * BTND = 0x4
 * BTNU = 0x8
 * BTNC = 0x10
*/
typedef enum
{
    btnl_red = 0x2,
    btnu_green = 0x8,
    btnr_blue = 0x1,
    btnc_reset = 0x10

} btn_colors_t;

/**
 * Mailbox variables to pass messages from ISR to main program
*/
static volatile bool g_MBWB_BIO_mailbox_flag;
static volatile uint32_t g_MBWB_BIO_button_mailbox;

/**
 * @brief power on self-test to verify hardware operation and init peripherals
 * @return No return.
*/
bool post();
/**
 * @brief function to call the Roy's board IO interrupt init function. If the
 * Board IO function doesnt return success, POST fails.
 * @return true if bad post, false if not
*/
static bool initInterrupts();

/**
 * @brief Check interrupt mailbox. If there is nothing, return early, if there
 * is something, update LEDs and seven segment accordingly. 
 * @return No return.
*/
static void checkBoardIoMailbox();

/**
 * @brief Increment by 16 or wrap around to 1 red, green, or blue value in struct used to hold RGB1 (RGB0 if zero indexing) values.
 * @param whichRgb: Which red, green or blue value to increment.
 * @return No return.
*/
static void incrementRgb(rgb_t whichRgb);

/**
 * @brief Push updated values to RGB1 (RGB0 if zero indexing) hardware
 * @return No return.
*/
static void updateRgb0();

/**
 * @brief Fetch frequency (really its period) and duty cycle counter values from
 * registers and calculate the % duty cycle.
 * @return No return.
*/
static void calculateRgb0Pwm();

/**
 * @brief Convert % duty cycle in uint32 form to BCD form that the seven segments can use
 * @return No return.
*/
static void convertToBcd();

/**
 * @brief Push updated BCD converted % duty cycle to seven segment display.
 * @return No return.
*/
static void updateSevenSeg();

/**
 * @brief Convert % duty cycle to fraction of 256 and push to RGB2 (RGB1 if zero indexing)
*/
static void driveRgb1();

/**
 * struct to hold RGB value
*/
typedef struct
{
    uint32_t red;
    uint32_t green;
    uint32_t blue;
} rgbLed_t;

static uint32_t redFreq = 0;
static uint32_t greenFreq = 0;
static uint32_t blueFreq = 0;

static rgbLed_t g_myLed = {.red = 1, .green = 1, .blue = 1};
static uint32_t pwmaRed = 0;
static uint32_t pwmaGreen = 0;
static uint32_t pwmaBlue = 0;

/**
 * These ints are to hold the BCD converted value
*/
static uint32_t redUpper = 0;
static uint32_t redLower = 0;
static uint32_t greenUpper = 0;
static uint32_t greenLower = 0;
static uint32_t blueUpper = 0;
static uint32_t blueLower = 0;

#endif //MAIN_H