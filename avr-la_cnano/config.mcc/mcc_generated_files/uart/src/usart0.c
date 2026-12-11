/**
 * USART0 Generated Driver API Header File
 * 
 * @file usart0.c
 * 
 * @ingroup usart0
 * 
 * @brief This is the generated driver implementation file for the USART0 driver using the Universal Synchronous and Asynchronous Receiver and Transmitter (USART) module. 
 *
 * @version USART0 Driver Version 1.0.0
 *
 * @version Package Version 1.0.0
*/

/*
© [2026] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/

/**
  Section: Included Files
*/

#include "../usart0.h"

/**
  Section: Macro Declarations
*/

/**
  Section: Driver Interface
 */

const uart_drv_interface_t TouchUART = {
    .Initialize = &USART0_Initialize,
    .Deinitialize = &USART0_Deinitialize,
    .Read = &USART0_Read,
    .Write = &USART0_Write,
    .IsRxReady = &USART0_IsRxReady,
    .IsTxReady = &USART0_IsTxReady,
    .IsTxDone = &USART0_IsTxDone,
    .TransmitEnable = &USART0_TransmitEnable,
    .TransmitDisable = &USART0_TransmitDisable,
    .AutoBaudSet = &USART0_AutoBaudSet,
    .AutoBaudQuery = &USART0_AutoBaudQuery,
    .BRGCountSet = NULL,
    .BRGCountGet = NULL,
    .BaudRateSet = NULL,
    .BaudRateGet = NULL,
    .AutoBaudEventEnableGet = NULL,
    .ErrorGet = &USART0_ErrorGet,
    .TxCompleteCallbackRegister = NULL,
    .RxCompleteCallbackRegister = NULL,
    .TxCollisionCallbackRegister = &USART0_TxCollisionCallbackRegister,
    .FramingErrorCallbackRegister = &USART0_FramingErrorCallbackRegister,
    .OverrunErrorCallbackRegister = &USART0_OverrunErrorCallbackRegister,
    .ParityErrorCallbackRegister = &USART0_ParityErrorCallbackRegister,
    .EventCallbackRegister = NULL,
};

/**
  Section: USART0 variables
*/
 /* cppcheck-suppress misra-c2012-19.2 */
static volatile usart0_status_t usart0RxLastError;

/**
  Section: USART0 APIs
*/
static void (*USART0_FramingErrorHandler)(void);
static void (*USART0_OverrunErrorHandler)(void);
static void (*USART0_ParityErrorHandler)(void);
static void (*USART0_TxCollisionHandler)(void);

static void USART0_DefaultFramingErrorCallback(void);
static void USART0_DefaultOverrunErrorCallback(void);
static void USART0_DefaultParityErrorCallback(void);
static void USART0_DefaultTxCollisionCallback(void);



/**
  Section: USART0  APIs
*/

void USART0_Initialize(void)
{
    // Set the USART0 module to the options selected in the user interface.

    //BAUD 2083; 
    USART0.BAUD = (uint16_t)USART0_BAUD_RATE(38400UL);
	
    USART0.INTCTRL = (0 << USART_CTSIC_bp)   // CTSIC disabled
        | (0 << USART_DRE_bp)   // DRE disabled
        | (0 << USART_ERROR_bp)   // ERROR disabled
        | (0 << USART_RXBRK_bp)   // RXBRK disabled
        | (0 << USART_RXC_bp)   // RXC disabled
        | (0 << USART_RXS_bp)   // RXS disabled
        | (0 << USART_TXC_bp);  // TXC disabled

    USART0.CTRLA = (USART_CMODE_ASYNCHRONOUS_gc)   // CMODE Asynchronous Mode
        | (USART_CSIG_NORMAL_gc)   // CSIG NORMAL
        | (1 << USART_ENABLE_bp);  // ENABLE enabled

    USART0.CTRLB = (1 << USART_RXEN_bp)   // RXEN enabled
        | (1 << USART_TXEN_bp);  // TXEN enabled

    USART0.CTRLC = (USART_CPHA_LEADEDGE_gc)   // CPHA LEADEDGE
        | (USART_DORD_LSB_gc)   // DORD LSB
        | (USART_FORM_NORMAL_gc)   // FORM NORMAL
        | (USART_SAMPR_16X_gc);  // SAMPR 16X

    USART0.CTRLD = (USART_CHSIZE_8BIT_gc)   // CHSIZE Character size: 8 bit
        | (USART_PMODE_DISABLED_gc)   // PMODE No Parity
        | (USART_SBMODE_1BIT_gc);  // SBMODE 1 stop bit

    USART0.CTRLE = (0 << USART_COLDEN_bp)   // COLDEN disabled
        | (0 << USART_LBME_bp)   // LBME disabled
        | (0 << USART_MPCM_bp)   // MPCM disabled
        | (0 << USART_ODME_bp)   // ODME disabled
        | (0 << USART_SFDEN_bp);  // SFDEN disabled

    USART0.CTRLG = (USART_ABW_WDW0_gc)   // ABW WDW0
        | (0 << USART_ENC_bp)   // ENC disabled
        | (USART_PROTCONV_NONE_gc);  // PROTCONV NONE

    USART0.DBGCTRL = (0 << USART_DBGRUN_bp);  // DBGRUN disabled

    USART0.EVCTRL = (0 << USART_RXEI_bp);  // RXEI disabled

    USART0.AUXDATA0 = 0x0;  // AUXDATA0 0x0

    USART0.AUXDATA1 = 0x0;  // AUXDATA1 0x0

    USART0.AUXDATA2 = 0x0;  // AUXDATA2 0x0

    USART0_FramingErrorCallbackRegister(USART0_DefaultFramingErrorCallback);
    USART0_OverrunErrorCallbackRegister(USART0_DefaultOverrunErrorCallback);
    USART0_ParityErrorCallbackRegister(USART0_DefaultParityErrorCallback);
    USART0_TxCollisionCallbackRegister(USART0_DefaultTxCollisionCallback);
    usart0RxLastError.status = 0;  
}

void USART0_Deinitialize(void)
{
    USART0.BAUD = 0x00;	
    USART0.INTCTRL = 0x00;
    USART0.CTRLA = 0x00;	
    USART0.CTRLB = 0x00;	
    USART0.CTRLC = 0x00;	
    USART0.CTRLD = 0x00;	
    USART0.CTRLE = 0x00;	
    USART0.CTRLG = 0x00;	
    USART0.DBGCTRL = 0x00;	
    USART0.EVCTRL = 0x00;	
    USART0.AUXDATA0 = 0x00;
    USART0.AUXDATA1 = 0x00;
    USART0.AUXDATA2 = 0x00;
}

void USART0_Enable(void)
{
    USART0.CTRLA |= USART_ENABLE_bm;
}

void USART0_Disable(void)
{
    USART0.CTRLA &= ~(USART_ENABLE_bm); 
}

void USART0_TransmitEnable(void)
{
    USART0.CTRLB |= USART_TXEN_bm; 
}

void USART0_TransmitDisable(void)
{
    USART0.CTRLB &= ~(USART_TXEN_bm); 
}

void USART0_ReceiveEnable(void)
{
    USART0.CTRLB |= USART_RXEN_bm ; 
}

void USART0_ReceiveDisable(void)
{
    USART0.CTRLB &= ~(USART_RXEN_bm); 
}

void USART0_AutoBaudSet(bool enable)
{
    if(enable)
    {
        USART0.CTRLC |= USART_FORM_gm & (0x01 << USART_FORM_gp); 
        USART0.COMMAND |= USART_WFBRK_bm ; 
    }
    else
    {
       USART0.CTRLC &= ~(USART_FORM_gm); 
       USART0.INTFLAGS &= ~(USART_RXBRK_bm);  
    }
}

bool USART0_AutoBaudQuery(void)
{
     return (bool)(USART0.INTFLAGS & USART_RXBRK_bm) ; 
}

bool USART0_IsAutoBaudDetectError(void)
{
     return (bool)(USART0.STATUS & USART_ISF_bm) ; 
}

void USART0_AutoBaudDetectErrorReset(void)
{
    USART0.STATUS |= USART_ISF_bm ;
	USART0_AutoBaudSet(false);
    USART0_ReceiveDisable();
    asm("nop");
    asm("nop");
    asm("nop");
    asm("nop");
    USART0_ReceiveEnable();
    USART0_AutoBaudSet(true);
}

void USART0_TxCollisionDetectionEnable(void)
{
    USART0.CTRLE |= USART_COLDEN_bm ; 
}

void USART0_TxCollisionDetectionDisable(void)
{ 
    USART0.CTRLE &= ~(USART_COLDEN_bm); 
}

bool USART0_IsRxReady(void)
{
    return (bool)(USART0.INTFLAGS & USART_RXC_bm);
}

bool USART0_IsTxReady(void)
{
    return (bool)(USART0.INTFLAGS & USART_DRE_bm);
}

bool USART0_IsTxDone(void)
{
    bool usart0TxCompleteStatus = false;
    usart0TxCompleteStatus = (bool)(USART0.INTFLAGS & USART_TXC_bm);
    return usart0TxCompleteStatus;
}

size_t USART0_ErrorGet(void)
{
    usart0RxLastError.status = 0;
    
    if(USART_FERR_bm == (USART0.RXDATAH & USART_FERR_bm))
    {
        usart0RxLastError.ferr = 1;
        if(NULL != USART0_FramingErrorHandler)
        {
            USART0_FramingErrorHandler();
        }  
    }
    if(USART_PERR_bm == (USART0.RXDATAH & USART_PERR_bm))
    {
        usart0RxLastError.perr = 1;
        if(NULL != USART0_ParityErrorHandler)
        {
            USART0_ParityErrorHandler();
        }  
    }
    if(USART_BUFOVF_bm == (USART0.RXDATAH & USART_BUFOVF_bm))
    {
        usart0RxLastError.oerr = 1;
        if(NULL != USART0_OverrunErrorHandler)
        {
            USART0_OverrunErrorHandler();
        }   
    }
    if(USART_COLL_bm == (USART0.STATUS & USART_COLL_bm))
    {
        if(NULL != USART0_TxCollisionHandler)
        {
            USART0_TxCollisionHandler();
        }   
    }  
    return usart0RxLastError.status;
}

uint8_t USART0_Read(void)
{
    return USART0.RXDATAL;
}


void USART0_Write(uint8_t txData)
{
    USART0.TXDATAL = txData;    // Write the data byte to the USART.
}
static void USART0_DefaultFramingErrorCallback(void)
{
    
}

static void USART0_DefaultOverrunErrorCallback(void)
{
    
}

static void USART0_DefaultParityErrorCallback(void)
{
    
}

static void USART0_DefaultTxCollisionCallback(void)
{
    
}

void USART0_FramingErrorCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
        USART0_FramingErrorHandler = callbackHandler;
    }
}

void USART0_OverrunErrorCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
        USART0_OverrunErrorHandler = callbackHandler;
    }    
}

void USART0_ParityErrorCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
        USART0_ParityErrorHandler = callbackHandler;
    } 
}

void USART0_TxCollisionCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
        USART0_TxCollisionHandler = callbackHandler;
    } 
}




