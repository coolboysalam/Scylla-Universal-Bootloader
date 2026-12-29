#include "board_io.h"
#include "stm32h723xx.h"

static bool wait_mask(volatile uint32_t *reg, uint32_t mask, uint32_t timeout) {
    while (timeout--) {
        if ((*reg & mask) == mask) return true;
    }
    return false;
}

/* HSI48 is the USB kernel source; USB PHY, CRS and CDC still need setup. */
bool scylla_prepare_usb_clock(uint32_t timeout) {
    RCC->CR |= RCC_CR_HSI48ON;
    if (!wait_mask(&RCC->CR, RCC_CR_HSI48RDY, timeout)) return false;
    RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_USBSEL_Msk) |
                     (3u << RCC_D2CCIP2R_USBSEL_Pos);
    return true;
}

/* PA2 = ESP-UTX, PA3 = ESP-URX; USART2 alternate function 7. */
bool scylla_uart2_init(uint32_t baud, uint32_t timeout) {
    if (baud < 9600u || baud > 921600u) return false;
    RCC->CR |= RCC_CR_HSION;
    if (!wait_mask(&RCC->CR, RCC_CR_HSIRDY, timeout)) return false;
    /* Only support undivided 64 MHz HSI in this prototype. */
    if (RCC->CR & RCC_CR_HSIDIV_Msk) return false;
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN;
    RCC->APB1LENR |= RCC_APB1LENR_USART2EN;
    (void)RCC->APB1LENR;
    USART2->CR1 = 0;
    RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_USART28SEL_Msk) |
                     (3u << RCC_D2CCIP2R_USART28SEL_Pos);
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~((15u<<8)|(15u<<12))) |
                     (7u<<8)|(7u<<12);
    GPIOA->OTYPER &= ~((1u<<2)|(1u<<3));
    GPIOA->PUPDR &= ~((3u<<4)|(3u<<6));
    GPIOA->MODER = (GPIOA->MODER & ~((3u<<4)|(3u<<6))) | (2u<<4)|(2u<<6);
    USART2->CR2 = 0;
    USART2->CR3 = 0;
    USART2->PRESC = 0;
    USART2->BRR = (64000000u + baud/2u)/baud;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    return wait_mask(&USART2->ISR, USART_ISR_TEACK|USART_ISR_REACK, timeout);
}
bool scylla_uart2_write(uint8_t byte, uint32_t timeout) {
    if (!wait_mask(&USART2->ISR, USART_ISR_TXE_TXFNF, timeout)) return false;
    USART2->TDR = byte;
    return true;
}
bool scylla_uart2_read(uint8_t *byte, uint32_t timeout) {
    if (!byte || !wait_mask(&USART2->ISR, USART_ISR_RXNE_RXFNE, timeout)) return false;
    *byte = (uint8_t)USART2->RDR;
    return true;
}
/* PE9 reaches ESP GPIO0 through R15. Never drive this strap high.
 * PE10 reset intentionally NOT touched: module symbol RT versus EN unresolved. */
void scylla_esp_boot_release(void) {
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    GPIOE->MODER &= ~(3u<<18);
    GPIOE->PUPDR &= ~(3u<<18);
}
void scylla_esp_boot_low(void) {
    scylla_esp_boot_release();
    GPIOE->BSRR = 1u<<(9+16);
    GPIOE->OTYPER |= 1u<<9;
    GPIOE->MODER = (GPIOE->MODER & ~(3u<<18)) | (1u<<18);
}

/* Report UART line/overrun faults rather than silently accepting corrupt data. */
bool scylla_uart2_error(void){return (USART2->ISR & (USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE|USART_ISR_PE))!=0;}
void scylla_uart2_close(void){
    USART2->CR1=0;
    GPIOA->MODER=(GPIOA->MODER & ~((3u<<4)|(3u<<6)));
    GPIOA->PUPDR &= ~((3u<<4)|(3u<<6));
}
