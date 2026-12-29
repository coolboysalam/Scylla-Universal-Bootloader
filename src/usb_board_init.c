#include "stm32h723xx.h"
#include "board_io.h"

/* Compile-only candidate. USB supply topology and VBUS policy must be
 * verified on the actual board. No actuator GPIO is modified here.
 * IRQ remains disabled until vector table and HAL timebase are installed. */
bool scylla_usb_board_prepare(void)
{
    NVIC_DisableIRQ(OTG_HS_IRQn);
    /* H723VG LQFP100: USB supply tied internally to VDD.
     * Do not enable internal 5 V USB regulator. AN5419.
     * Bench only: verify 3.3 V rail and USB bus-powered topology. */
    PWR->CR3 &= ~PWR_CR3_USBREGEN;
    PWR->CR3 |= PWR_CR3_USB33DEN;
    (void)PWR->CR3;
    if (!scylla_prepare_usb_clock(1000000u)) return false;
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_USB1OTGHSEN;
    RCC->APB1HENR |= RCC_APB1HENR_CRSEN;
    (void)RCC->AHB4ENR;
    (void)RCC->AHB1ENR;
    (void)RCC->APB1HENR;
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~((15u<<12)|(15u<<16))) |
                     (10u<<12)|(10u<<16);
    GPIOA->OTYPER &= ~((1u<<11)|(1u<<12));
    GPIOA->PUPDR &= ~((3u<<22)|(3u<<24));
    GPIOA->OSPEEDR |= (3u<<22)|(3u<<24);
    GPIOA->MODER = (GPIOA->MODER & ~((3u<<22)|(3u<<24))) |
                    (2u<<22)|(2u<<24);
    /* USB SOF sync, nominal 48 MHz / 1 kHz. */
    CRS->CR &= ~(CRS_CR_CEN|CRS_CR_AUTOTRIMEN);
    CRS->CFGR = 47999u | (34u<<CRS_CFGR_FELIM_Pos) |
                 (2u<<CRS_CFGR_SYNCSRC_Pos);
    CRS->CR |= CRS_CR_AUTOTRIMEN|CRS_CR_CEN;
    NVIC_ClearPendingIRQ(OTG_HS_IRQn);
    NVIC_SetPriority(OTG_HS_IRQn, 5u);
    return true;
}
