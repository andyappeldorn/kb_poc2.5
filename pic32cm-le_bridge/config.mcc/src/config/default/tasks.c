/*******************************************************************************
 System Tasks File

  File Name:
    tasks.c

  Summary:
    This file contains source code necessary to maintain system's polled tasks.

  Description:
    This file contains source code necessary to maintain system's polled tasks.
    It implements the "SYS_Tasks" function that calls the individual "Tasks"
    functions for all polled MPLAB Harmony modules in the system.

  Remarks:
    This file requires access to the systemObjects global data structure that
    contains the object handles to all MPLAB Harmony module objects executing
    polled in the system.  These handles are passed into the individual module
    "Tasks" functions to identify the instance of the module to maintain.
 *******************************************************************************/

// DOM-IGNORE-BEGIN
/*******************************************************************************
* Copyright (C) 2018 Microchip Technology Inc. and its subsidiaries.
*
* Subject to your compliance with these terms, you may use Microchip software
* and any derivatives exclusively with Microchip products. It is your
* responsibility to comply with third party license terms applicable to your
* use of third party software (including open source software) that may
* accompany Microchip software.
*
* THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS". NO WARRANTIES, WHETHER
* EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED
* WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A
* PARTICULAR PURPOSE.
*
* IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
* INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND
* WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP HAS
* BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE. TO THE
* FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL CLAIMS IN
* ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES, IF ANY,
* THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
 *******************************************************************************/
// DOM-IGNORE-END

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include "configuration.h"
#include "definitions.h"
#include "sys_tasks.h"
#include "avr_cap_touch.h"


// *****************************************************************************
// *****************************************************************************
// Section: RTOS "Tasks" Routine
// *****************************************************************************
// *****************************************************************************
static void F_USB_DEVICE_Tasks(  void *pvParameters  )
{
    while(true)
    {
                /* USB Device layer tasks routine */
        USB_DEVICE_Tasks(sysObj.usbDevObject0);
        vTaskDelay(10U / portTICK_PERIOD_MS);
    }
}

static void F_DRV_USBFSV1_Tasks(  void *pvParameters  )
{
    while(true)
    {
                 /* USB FS Driver Task Routine */
        DRV_USBFSV1_Tasks(sysObj.drvUSBFSV1Object);
        vTaskDelay(10U / portTICK_PERIOD_MS);
    }
}


static void F_I2C_EnablePullUps(void)
{
    /* Enable internal pull-ups on all I2C SDA/SCL pins (no external pull-ups on board) */
    /* SERCOM2: PA08 (SDA), PA09 (SCL) — AVR1, AVR2 */
    PORT_REGS->GROUP[0].PORT_PINCFG[8] |= PORT_PINCFG_PULLEN_Msk;
    PORT_REGS->GROUP[0].PORT_PINCFG[9] |= PORT_PINCFG_PULLEN_Msk;
    /* SERCOM4: PA12 (SDA), PA13 (SCL) — AVR3, AVR4 */
    PORT_REGS->GROUP[0].PORT_PINCFG[12] |= PORT_PINCFG_PULLEN_Msk;
    PORT_REGS->GROUP[0].PORT_PINCFG[13] |= PORT_PINCFG_PULLEN_Msk;
    /* SERCOM1: PA16 (SDA), PA17 (SCL) — AVR5, AVR6 */
    PORT_REGS->GROUP[0].PORT_PINCFG[16] |= PORT_PINCFG_PULLEN_Msk;
    PORT_REGS->GROUP[0].PORT_PINCFG[17] |= PORT_PINCFG_PULLEN_Msk;
    /* SERCOM0: PA22 (SDA), PA23 (SCL) — AVR7, AVR8 */
    PORT_REGS->GROUP[0].PORT_PINCFG[22] |= PORT_PINCFG_PULLEN_Msk;
    PORT_REGS->GROUP[0].PORT_PINCFG[23] |= PORT_PINCFG_PULLEN_Msk;
    /* Set OUT bits high to select pull-UP (not pull-down) */
    PORT_REGS->GROUP[0].PORT_OUTSET = (1U << 8) | (1U << 9)
                                    | (1U << 12) | (1U << 13)
                                    | (1U << 16) | (1U << 17)
                                    | (1U << 22) | (1U << 23);
}

static void F_AVR_CAP_TOUCH_Tasks(void *pvParameters)
{
    F_I2C_EnablePullUps();
    AVR_CAP_TOUCH_Initialize();
    AVR_CAP_TOUCH_SetTaskHandle(xTaskGetCurrentTaskHandle());
    AVR_CAP_TOUCH_EIC_Initialize();

    while (true)
    {
        /* 100ms polling fallback until full EIC interrupt support is added */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));

        /* Read all 8 AVRs whose INT pin is asserted (active low) */
        for (uint8_t i = 0; i < AVR_NUM_INSTANCES; i++)
        {
            if (AVR_CAP_TOUCH_IntPinLow((AVR_INSTANCE)i))
            {
                AVR_CAP_TOUCH_ReadDeltas((AVR_INSTANCE)i);
            }
        }

        /* Service identity read requests from the APP task.
         * I2C handles are task-bound, so reads must happen here. */
        AVR_CAP_TOUCH_ServiceIdentityRead();
    }
}

/* Handle for the APP_Tasks. */
TaskHandle_t xAPP_Tasks;



static void lAPP_Tasks(  void *pvParameters  )
{   
    while(true)
    {
        APP_Tasks();
    }
}




// *****************************************************************************
// *****************************************************************************
// Section: System "Tasks" Routine
// *****************************************************************************
// *****************************************************************************

/*******************************************************************************
  Function:
    void SYS_Tasks ( void )

  Remarks:
    See prototype in system/common/sys_module.h.
*/
void SYS_Tasks ( void )
{
    /* Maintain system services */
    

    /* Maintain Device Drivers */
    

    /* Maintain Middleware & Other Libraries */
        /* Create OS Thread for USB_DEVICE_Tasks. */
    (void) xTaskCreate( F_USB_DEVICE_Tasks,
        "USB_DEVICE_TASKS",
        1024,
        (void*)NULL,
        1,
        (TaskHandle_t*)NULL
    );

    /* Create OS Thread for USB Driver Tasks. */
    (void) xTaskCreate( F_DRV_USBFSV1_Tasks,
        "DRV_USBFSV1_TASKS",
        1024,
        (void*)NULL,
        1,
        (TaskHandle_t*)NULL
    );



    /* Create OS Thread for AVR Cap Touch I2C reading. */
    (void) xTaskCreate(
           F_AVR_CAP_TOUCH_Tasks,
           "AVR_I2C_Tasks",
           512,
           NULL,
           2U,
           (TaskHandle_t*)NULL
    );

    /* Maintain the application's state machine. */

    /* Create OS Thread for APP_Tasks. */
    (void) xTaskCreate(
           (TaskFunction_t) lAPP_Tasks,
           "APP_Tasks",
           512,
           NULL,
           1U ,
           &xAPP_Tasks);



    /* Start RTOS Scheduler. */
    
     /**********************************************************************
     * Create all Threads for APP Tasks before starting FreeRTOS Scheduler *
     ***********************************************************************/
    vTaskStartScheduler(); /* This function never returns. */

}

/*******************************************************************************
 End of File
 */

