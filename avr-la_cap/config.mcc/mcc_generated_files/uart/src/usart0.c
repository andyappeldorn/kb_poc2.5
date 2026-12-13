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

#define USART0_TX_BUFFER_SIZE (64U) //buffer size should be 2^n
#define USART0_TX_BUFFER_MASK (USART0_TX_BUFFER_SIZE - 1U) 

#define USART0_RX_BUFFER_SIZE (64U) //buffer size should be 2^n
#define USART0_RX_BUFFER_MASK (USART0_RX_BUFFER_SIZE - 1U)

/**
  Section: Driver Interface
 */

const uart_drv_interface_t UART0 = {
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
    .TxCompleteCallbackRegister = &USART0_TxCompleteCallbackRegister,
    .RxCompleteCallbackRegister = &USART0_RxCompleteCallbackRegister,
    .TxCollisionCallbackRegister = &USART0_TxCollisionCallbackRegister,
    .FramingErrorCallbackRegister = &USART0_FramingErrorCallbackRegister,
    .OverrunErrorCallbackRegister = &USART0_OverrunErrorCallbackRegister,
    .ParityErrorCallbackRegister = &USART0_ParityErrorCallbackRegister,
    .EventCallbackRegister = NULL,
};

/**
  Section: USART0 variables
*/
static volatile uint8_t usart0TxHead = 0;
static volatile uint8_t usart0TxTail = 0;
static volatile uint8_t usart0TxBufferRemaining;
static volatile uint8_t usart0TxBuffer[USART0_TX_BUFFER_SIZE];
static volatile bool usart0IsTxComplete;
static volatile uint8_t usart0RxHead = 0;
static volatile uint8_t usart0RxTail = 0;
static volatile uint8_t usart0RxCount;
static volatile uint8_t usart0RxBuffer[USART0_RX_BUFFER_SIZE];
/**
 * @misradeviation{@advisory,19.2}
 * The UART error status needs checking the bit field and accessing the status within the group byte, therefore the use of a union is essential.
 */
  /* cppcheck-suppress misra-c2012-19.2 */
static volatile usart0_status_t usart0RxStatusBuffer[USART0_RX_BUFFER_SIZE];
 /* cppcheck-suppress misra-c2012-19.2 */
static volatile usart0_status_t usart0RxLastError;

/**
  Section: USART0 APIs
*/
static void (*USART0_FramingErrorHandler)(void);
static void (*USART0_OverrunErrorHandler)(void);
static void (*USART0_ParityErrorHandler)(void);
static void (*USART0_TxCollisionHandler)(void);
/* cppcheck-suppress misra-c2012-8.9 */
static void (*USART0_TxCompleteInterruptHandler)(void) = NULL;
static void (*USART0_RxCompleteInterruptHandler)(void) = NULL;

static void USART0_DefaultFramingErrorCallback(void);
static void USART0_DefaultOverrunErrorCallback(void);
static void USART0_DefaultParityErrorCallback(void);
static void USART0_DefaultTxCollisionCallback(void);
void USART0_TransmitISR (void);
void USART0_ReceiveISR(void);
void USART0_ErrorISR(void);



/**
  Section: USART0  APIs
*/

#if defined(__GNUC__)

/* cppcheck-suppress misra-c2012-2.7 */
int USART0_printCHAR(char character, FILE *stream)
{
    while(!(USART0_IsTxReady()))
    {

    }
    USART0_Write(character);
    return 0;
}

/* cppcheck-suppress misra-c2012-8.4 */
FILE USART0_stream = FDEV_SETUP_STREAM(USART0_printCHAR, NULL, _FDEV_SETUP_WRITE);

#elif defined(__ICCAVR__)

/* cppcheck-suppress misra-c2012-8.4 */
/* cppcheck-suppress misra-c2012-21.2 */
int putchar (int outChar)
{
    while(!(USART0_IsTxReady()))
    {

    }
    USART0_Write(outChar);
    return outChar;
}
#endif

void USART0_Initialize(void)
{
    // Set the USART0 module to the options selected in the user interface.

    //BAUD 694; 
    USART0.BAUD = (uint16_t)USART0_BAUD_RATE(115200UL);
	
    USART0.INTCTRL = (0 << USART_CTSIC_bp)   // CTSIC disabled
        | (0 << USART_DRE_bp)   // DRE disabled
        | (1 << USART_ERROR_bp)   // ERROR enabled
        | (0 << USART_RXBRK_bp)   // RXBRK disabled
        | (1 << USART_RXC_bp)   // RXC enabled
        | (1 << USART_RXS_bp)   // RXS enabled
        | (1 << USART_TXC_bp);  // TXC enabled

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
    usart0TxHead = 0;
    usart0TxTail = 0;
    usart0TxBufferRemaining = sizeof(usart0TxBuffer);
    usart0IsTxComplete = true;
    usart0RxHead = 0;
    usart0RxTail = 0;
    usart0RxCount = 0;
    USART0.INTCTRL |= USART_RXC_bm; 

#if defined(__GNUC__)
    stdout = &USART0_stream;
#endif
}

void USART0_Deinitialize(void)
{
    USART0.INTCTRL &= ~(USART_RXC_bm);    
    USART0.INTCTRL &= ~(USART_DRE_bm);  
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

void USART0_TransmitInterruptEnable(void)
{
    USART0.INTCTRL |= USART_DRE_bm ; 
}

void USART0_TransmitInterruptDisable(void)
{ 
    USART0.INTCTRL &= ~(USART_DRE_bm); 
}

void USART0_ReceiveInterruptEnable(void)
{
    USART0.INTCTRL |= USART_RXC_bm ; 
}

void USART0_ReceiveInterruptDisable(void)
{
    USART0.INTCTRL &= ~(USART_RXC_bm); 
}

void USART0_ErrorInterruptEnable(void)
{
    USART0.INTCTRL |= USART_ERROR_bm ; 
}

void USART0_ErrorInterruptDisable(void)
{
    USART0.INTCTRL &= ~(USART_ERROR_bm); 
}

bool USART0_IsRxReady(void)
{
    return (usart0RxCount ? true : false);
}

bool USART0_IsTxReady(void)
{
    return (usart0TxBufferRemaining ? true : false);
}

bool USART0_IsTxDone(void)
{
    bool usart0TxCompleteStatus = false;
    usart0TxCompleteStatus = usart0IsTxComplete;
    usart0IsTxComplete = false;
    return usart0TxCompleteStatus;
}

size_t USART0_ErrorGet(void)
{
    usart0RxLastError.status = usart0RxStatusBuffer[usart0RxTail & USART0_RX_BUFFER_MASK].status;
    return usart0RxLastError.status;
}

uint8_t USART0_Read(void)
{
    uint8_t readValue  = 0;
    uint8_t tempRxTail;
    
    readValue = usart0RxBuffer[usart0RxTail];
    tempRxTail = (usart0RxTail + 1U) & USART0_RX_BUFFER_MASK; // Buffer size of RX should be in the 2^n  
    usart0RxTail = tempRxTail;
    USART0.INTCTRL &= ~(USART_RXC_bm); 
    if(0U != usart0RxCount)
    {
        usart0RxCount--;
    }
    USART0.INTCTRL |= USART_RXC_bm; 

    return readValue;
}

/* Interrupt service routine for RX complete */
/* cppcheck-suppress misra-c2012-2.7 */
/* cppcheck-suppress misra-c2012-8.4 */
ISR(USART0_RXC_vect)
/* cppcheck-suppress misra-c2012-5.5 */
{
    USART0_ReceiveISR();
}

void USART0_ReceiveISR(void)
{
    uint8_t regValue;
    uint8_t tempRxHead;
    
    if (USART_RXC_bm == (USART0.RXDATAH & USART_RXC_bm))
    {
        usart0RxStatusBuffer[usart0RxHead].status = 0;

        if(USART_FERR_bm == (USART0.RXDATAH & USART_FERR_bm))
        {
            usart0RxStatusBuffer[usart0RxHead].ferr = 1;
            if(NULL != USART0_FramingErrorHandler)
            {
                USART0_FramingErrorHandler();
            } 
        }
        if(USART_PERR_bm == (USART0.RXDATAH & USART_PERR_bm))
        {
            usart0RxStatusBuffer[usart0RxHead].perr = 1;
            if(NULL != USART0_ParityErrorHandler)
            {
                USART0_ParityErrorHandler();
            }  
        }
        if(USART_BUFOVF_bm == (USART0.RXDATAH & USART_BUFOVF_bm))
        {
            usart0RxStatusBuffer[usart0RxHead].oerr = 1;
            if(NULL != USART0_OverrunErrorHandler)
            {
                USART0_OverrunErrorHandler();
            }   
        }  

        regValue = USART0.RXDATAL;
    
        tempRxHead = (usart0RxHead + 1U) & USART0_RX_BUFFER_MASK;// Buffer size of RX should be in the 2^n
        if (tempRxHead == usart0RxTail) {
		    // ERROR! Receive buffer overflow 
	    } 
        else
        {
            // Store received data in buffer 
		    usart0RxBuffer[usart0RxHead] = regValue;
		    usart0RxHead = tempRxHead;

		    usart0RxCount++;
	    }
        if (NULL != USART0_RxCompleteInterruptHandler)
        {
            (*USART0_RxCompleteInterruptHandler)();
        }
    
    }    
    else {
        // Do Nothing. Added for MISRA C Compliant.
    }
}

void USART0_Write(uint8_t txData)
{
    uint8_t tempTxHead;
    
    if(0U < usart0TxBufferRemaining) // check if at least one byte place is available in TX buffer
    {
       usart0TxBuffer[usart0TxHead] = txData;
       tempTxHead = (usart0TxHead + 1U) & USART0_TX_BUFFER_MASK;// Buffer size of TX should be in the 2^n
       
       usart0TxHead = tempTxHead;
       USART0.INTCTRL &= ~(USART_DRE_bm);  //Critical value decrement
       usart0TxBufferRemaining--;  // one less byte remaining in TX buffer
    }
    else
    {
        //overflow condition; TX buffer is full
    }

    USART0.INTCTRL |= USART_DRE_bm;  
}

/* Interrupt service routine for Data Register Empty */
/* cppcheck-suppress misra-c2012-2.7 */
/* cppcheck-suppress misra-c2012-8.4 */
ISR(USART0_DRE_vect)
/* cppcheck-suppress misra-c2012-5.5 */
{
    USART0_TransmitISR();
}

/* Interrupt service routine for shift register and data register empty */
/* cppcheck-suppress misra-c2012-2.7 */
/* cppcheck-suppress misra-c2012-8.4 */
ISR(USART0_TXC_vect)
/* cppcheck-suppress misra-c2012-5.5 */
{
    usart0IsTxComplete = (bool)(USART0.INTFLAGS & USART_TXC_bm);

    if (NULL != USART0_TxCompleteInterruptHandler)
    {
        (*USART0_TxCompleteInterruptHandler)();
    }

    USART0.INTFLAGS |= USART_TXC_bm;
}

void USART0_TransmitISR(void)
{
    uint8_t tempTxTail;

    // use this default transmit interrupt handler code
    if(sizeof(usart0TxBuffer) > usart0TxBufferRemaining) // check if all data is transmitted
    {
       USART0.TXDATAL = usart0TxBuffer[usart0TxTail];

       tempTxTail = (usart0TxTail + 1U) & USART0_TX_BUFFER_MASK;// Buffer size of TX should be in the 2^n
       
       usart0TxTail = tempTxTail;

       usart0TxBufferRemaining++; // one byte sent, so 1 more byte place is available in TX buffer
    }
    else
    {
        USART0.INTCTRL &= ~(USART_DRE_bm); 
    }
}


/* Interrupt service routine for Error detection */
/* cppcheck-suppress misra-c2012-2.7 */
/* cppcheck-suppress misra-c2012-8.4 */
ISR(USART0_ERROR_vect)
/* cppcheck-suppress misra-c2012-5.5 */
{
    USART0_ErrorISR();
}

void USART0_ErrorISR(void)
{
    if(USART_ISF_bm == (USART0.STATUS & USART_ISF_bm))
    {
        USART0.STATUS |= USART_ISF_bm;
	    USART0_AutoBaudSet(false);
        USART0_ReceiveDisable();
        asm("nop");
        asm("nop");
        asm("nop");
        asm("nop");
        USART0_ReceiveEnable();
        USART0_AutoBaudSet(true);
    }
    if(USART_COLL_bm == (USART0.STATUS & USART_COLL_bm))
    {
        USART0.STATUS |= USART_COLL_bm;
        if(NULL != USART0_TxCollisionHandler)
        {
            USART0_TxCollisionHandler();
        }   
    }  
    USART0.INTFLAGS |= USART_ERROR_bm;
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

void USART0_RxCompleteCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
       USART0_RxCompleteInterruptHandler = callbackHandler; 
    }   
}

void USART0_TxCompleteCallbackRegister(void (* callbackHandler)(void))
{
    if(NULL != callbackHandler)
    {
       USART0_TxCompleteInterruptHandler = callbackHandler;
    }   
}


