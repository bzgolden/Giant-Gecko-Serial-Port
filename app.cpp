/***************************************************************************//**
 * @file
 * @brief Top level application functions
 *******************************************************************************
 * # License
 * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * The licensor of this software is Silicon Laboratories Inc. Your use of this
 * software is governed by the terms of Silicon Labs Master Software License
 * Agreement (MSLA) available at
 * www.silabs.com/about-us/legal/master-software-license-agreement. This
 * software is distributed to you in Source Code format and is governed by the
 * sections of the MSLA applicable to Source Code.
 *
 ******************************************************************************/

#include "em_usart.h"
#include "em_cmu.h"
#include "em_gpio.h"

/***************************************************************************//**
 * Initialize application.
 ******************************************************************************/
void app_init(void)
{
    /* USART is a HFPERCLK peripheral. Enable HFPERCLK domain and USART0.
     * We also need to enable the clock for GPIO to configure pins. */
    CMU_ClockEnable(cmuClock_HFPER, true);
    CMU_ClockEnable(cmuClock_UART0, true);
    CMU_ClockEnable(cmuClock_GPIO, true);

    USART_InitAsync_TypeDef initAsync = USART_INITASYNC_DEFAULT;
    USART_InitAsync(UART0, &initAsync);

    //^ all from the usart emlib docs

    UART0->ROUTE = USART_ROUTE_RXPEN | USART_ROUTE_TXPEN | (0x1 << 8);

    GPIO->P[gpioPortE].DOUT  =  GPIO->P[gpioPortE].DOUT  | (0x1); //Configure PE0 as initial high
    GPIO->P[gpioPortE].MODEL = (GPIO->P[gpioPortE].MODEL & ~(0xFFF)) | (0x414); //PE0 output, PE1 input, PE2 LED

    //^ essentially from the usart emlib docs (except the PE2 part)

    GPIO_PinModeSet(gpioPortF, 7, gpioModePushPull, 1); //enable VCOM

    //^ specific for the board

    GPIO->P[1].MODEH = (GPIO->P[1].MODEH & ~(0xF << (1 * 4))) | (0x1 << (1 * 4)); //configure BTN0

    UART0->IEN  |=  (USART_IEN_RXDATAV);  //enable RXDATAV interrupt
    UART0->CTRL &= ~(USART_CTRL_TXBIL); //ensure TXBIL is cleared

    NVIC_EnableIRQ(UART0_RX_IRQn);
    NVIC_EnableIRQ(UART0_TX_IRQn);
}

char msgbuf[500]; //big buffer for messages
int rxindex;
int txindex; //indexes in the buffer

void UART0_RX_IRQHandler(void) { //Interrupt handler for reading data
  msgbuf[rxindex++] = UART0->RXDATA; //add data to buffer
}

void UART0_TX_IRQHandler(void) { //Interrupt handler for writing data
  if (txindex < rxindex) {
      UART0->TXDATA = (uint8_t)msgbuf[txindex++];
  } else {
      UART0->TXDATA = (uint8_t)'\n'; //add a newline at the end so pyserial can readline()
      UART0->IEN &= ~(1 << 1); //need to disable TXBL interrupt, otherwise it'll keep going with nothing to read
      txindex = 0;
      rxindex = 0; //reset indeces
  }
}
/***************************************************************************//**
 * App ticking function.
 ******************************************************************************/
void app_process_action(void)
{
  static int prevstate = 1;
    int curState = ( (GPIO->P[1].DIN >> 9) & 1 ) ^ 1;

    if (curState) { //I want to see an LED when I push a button
        GPIO->P[gpioPortE].DOUT |=  (1 << 2);
    } else {
        GPIO->P[gpioPortE].DOUT &= ~(1 << 2);
    }

    if((prevstate & curState) && (rxindex != 0)) { //Start transmitting
        //need to ensure there's actually data to transmit or you can break it
        //by pressing the button a bunch (twice)
        UART0->IEN |= (1 << 1); //enable txbl interrupt
        //the interrupt will trigger anytime the tx buffer is empty, meaning
        //it'll keep going until the buffer is empty
    }

    prevstate = curState ^ 1;
}
