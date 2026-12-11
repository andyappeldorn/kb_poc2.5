/*******************************************************************************
  Touch Library 4.6.0 Release

  @Company
    Microchip Technology Inc.

  @File Name
    touch.h

  @Summary
    QTouch Modular Library

  @Description
    Provides configuation macros for touch library.
	
*******************************************************************************/
/*
    MICROCHIP SOFTWARE NOTICE AND DISCLAIMER:

    Subject to your compliance with the terms below and any license terms accompanying this software, you may use this software, and any derivatives created by any person or
    entity by or on your behalf, exclusively with Microchip's products.
    Microchip and its subsidiaries ("Microchip"), and its licensors, retain all
    ownership and intellectual property rights in the accompanying software and
    in all derivatives hereto.

    This software and any accompanying information is for suggestion only. It
    does not modify Microchip's standard warranty for its products.  You agree
    that you are solely responsible for testing the software and determining
    its suitability.  Microchip has no obligation to modify, test, certify, or
    support the software.

    THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS".  NO WARRANTIES, WHETHER
    EXPRESS, IMPLIED OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED
    WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A
    PARTICULAR PURPOSE APPLY TO THIS SOFTWARE, ITS INTERACTION WITH MICROCHIP'S
    PRODUCTS, COMBINATION WITH ANY OTHER PRODUCTS, OR USE IN ANY APPLICATION.

    IN NO EVENT, WILL MICROCHIP BE LIABLE, WHETHER IN CONTRACT, WARRANTY, TORT
    (INCLUDING NEGLIGENCE OR BREACH OF STATUTORY DUTY), STRICT LIABILITY,
    INDEMNITY, CONTRIBUTION, OR OTHERWISE, FOR ANY INDIRECT, SPECIAL, PUNITIVE,
    EXEMPLARY, INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, FOR COST OR EXPENSE OF
    ANY KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWSOEVER CAUSED, EVEN IF
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE
    FORESEEABLE.  TO THE FULLEST EXTENT ALLOWABLE BY LAW, MICROCHIP'S TOTAL
    LIABILITY ON ALL CLAIMS IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED
    THE AMOUNT OF FEES, IF ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.

    MICROCHIP PROVIDES THIS SOFTWARE CONDITIONALLY UPON YOUR ACCEPTANCE OF
    THESE TERMS.
*/

#ifndef TOUCH_H
#define TOUCH_H

// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility

    extern "C" {

#endif
// DOM-IGNORE-END

/*----------------------------------------------------------------------------
 *     include files
 *----------------------------------------------------------------------------*/

#include "include/touch_api_ptc.h"

/**********************************************************/
/******************* Acquisition controls *****************/
/**********************************************************/
/* Defines the Measurement Time in milli seconds.
 * Range: 1 to 255.
 * Default value: 20.
 */
#define DEF_TOUCH_MEASUREMENT_PERIOD_MS 20

/* Defines the Type of sensor
 * Default value: NODE_MUTUAL.
 */

#define DEF_SENSOR_TYPE NODE_SELFCAP
/* Set sensor calibration mode for charge share delay (CSD) ,Prescaler or series resistor.
 * Range: CAL_AUTO_TUNE_NONE / CAL_AUTO_TUNE_RSEL / CAL_AUTO_TUNE_PRSC / CAL_AUTO_TUNE_CSD
 * Default value: CAL_AUTO_TUNE_NONE.
 */

#define DEF_PTC_CAL_OPTION   CAL_AUTO_TUNE_NONE

/* Calibration option to ensure full charge transfer */
/* Bits 7:0 = XX | TT SELECT_TAU | X | CAL_OPTION */
#define DEF_PTC_TAU_TARGET CAL_CHRG_5TAU
#define DEF_PTC_CAL_AUTO_TUNE (uint8_t)((DEF_PTC_TAU_TARGET << CAL_CHRG_TIME_POS) | DEF_PTC_CAL_OPTION)

/* Set default bootup acquisition frequency.
 * Range: FREQ_SEL_0 - FREQ_SEL_15 , FREQ_SEL_SPREAD
 * Default value: FREQ_SEL_0.
 */
#define DEF_SEL_FREQ_INIT FREQ_SEL_0

/*----------------------------------------------------------------------------
 *     defines
 *----------------------------------------------------------------------------*/

/**********************************************************/
/***************** Node Params   ******************/
/**********************************************************/
/* Acquisition Set 1 */
/* Defines the number of sensor nodes in the acquisition set
 * Range: 1 to 65535.
 * Default value: 1
 */
#define DEF_NUM_CHANNELS (12)

/* Defines node parameter setting
 * {X-line, Y-line, Charge Share Delay(CSD), NODE_RSEL_PRSC(series resistor, prescaler), NODE_G(Analog Gain , Digital Gain),
 * filter level}
 */

#define NODE_0_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(3), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_1_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(4), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_2_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(5), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_3_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(6), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_4_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(7), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_5_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(48), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_6_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(49), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_7_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(50), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_8_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(51), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_9_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(16), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_10_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(17), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
#define NODE_11_PARAMS                                                                                               \
{                                                                                                                  \
   X_NONE,  Y(18), 10, PRSC_DIV_SEL_1, NODE_GAIN(GAIN_1, GAIN_1), FILTER_LEVEL_8                  \
}
/**********************************************************/
/***************** Key Params   ******************/
/**********************************************************/
/* Defines the number of key sensors
 * Range: 1 to 65535.
 * Default value: 1
 */
#define DEF_NUM_SENSORS (12)

/* Defines Key Sensor setting
 * {Sensor Threshold, Sensor Hysterisis, Sensor AKS}
 */
#define KEY_0_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_1_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_2_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_3_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_4_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_5_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_6_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_7_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_8_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_9_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_10_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}
#define KEY_11_PARAMS                                                                                            \
{                                                                                                              \
    40, HYST_25, NO_AKS_GROUP                       \
}

/* De-bounce counter for additional measurements to confirm touch detection
 * Range: 0 to 255.
 * Default value: 2.
 */
#define DEF_TOUCH_DET_INT 2

/* De-bounce counter for additional measurements to confirm away from touch signal
 * to initiate Away from touch re-calibration.
 * Range: 0 to 255.
 * Default value: 5.
 */
#define DEF_ANTI_TCH_DET_INT 5

/* Threshold beyond with automatic sensor recalibration is initiated.
 * Range: RECAL_100/ RECAL_50 / RECAL_25 / RECAL_12_5 / RECAL_6_25 / MAX_RECAL
 * Default value: RECAL_100.
 */
#define DEF_ANTI_TCH_RECAL_THRSHLD RECAL_50

/* Rate at which sensor reference value is adjusted towards sensor signal value
 * when signal value is greater than reference.
 * Units: 200ms
 * Range: 0-255
 * Default value: 20u = 4 seconds.
 */
#define DEF_TCH_DRIFT_RATE 20

/* Rate at which sensor reference value is adjusted towards sensor signal value
 * when signal value is less than reference.
 * Units: 200ms
 * Range: 0-255
 * Default value: 5u = 1 second.
 */
#define DEF_ANTI_TCH_DRIFT_RATE 5

/* Time to restrict drift on all sensor when one or more sensors are activated.
 * Units: 200ms
 * Range: 0-255
 * Default value: 20u = 4 seconds.
 */
#define DEF_DRIFT_HOLD_TIME 20

/* Set mode for additional sensor measurements based on touch activity.
 * Range: REBURST_NONE / REBURST_UNRESOLVED / REBURST_ALL
 * Default value: REBURST_UNRESOLVED
 */
#define DEF_REBURST_MODE REBURST_UNRESOLVED

/* Sensor maximum ON duration upon touch.
 * Range: 0-255
 * Default value: 0
 */
#define DEF_MAX_ON_DURATION 0

/* Set the ADC clock Pre scaler.
 * Range: ADC_PRSC_DIV_SEL_2 - ADC_PRSC_DIV_SEL_32
 * Default value: ADC_PRSC_DIV_SEL_2
 */
#define DEF_ADC_PRESCALER ADC_PRSC_DIV_SEL_2

/* Set calibration precision.
 * Range: 0u- 100u
 * Default value: 40u.
 */
#define DEF_CAL_PRCISION 10








/**********************************************************/
/***************** Communication - Data Streamer ******************/
/**********************************************************/
#define DEF_TOUCH_DATA_STREAMER_ENABLE 1u
#define DATA_STREAMER_BOARD_TYPE USER_BOARD

#include "datastreamer/tuner_avr.h"



/**********************************************************/


// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility

}

#endif
// DOM-IGNORE-END
#endif // TOUCH_H
