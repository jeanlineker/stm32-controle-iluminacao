/**
 * @file    main.c
 * @brief   Controle automático de iluminação — STM32F103C8T6 (Blue Pill).
 *
 * Firmware bare-metal: nenhum HAL/CubeMX. Toda a configuração de clock,
 * GPIO, I2C e timers é feita por acesso direto aos registradores
 * (ver include/stm32f103.h e drivers/).
 */
#include "stm32f103.h"
#include "clock.h"
#include "systick.h"
#include "gpio.h"
#include "app.h"

volatile int falha_hse;   /* 1 se o cristal não partiu (inspecionável no GDB) */

int main(void)
{
    falha_hse = (clock_inicia_72mhz() != 0);
    systick_inicia(clock_sysclk_hz());
    gpio_habilita_clocks();

    app_inicia();

    for (;;) {
        app_executa();
        espera_interrupcao();   /* dorme até o próximo SysTick/TIM3 */
    }
}
