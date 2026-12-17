/**
 * @file    config.h
 * @brief   Mapa de pinos e parâmetros da aplicação (fonte única).
 *
 * Qualquer mudança de pino ou de parâmetro deve ser feita aqui e refletida
 * no mapa de pinos do README e no esquemático (hardware/cad).
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ------------------------------------------------------------------ */
/* Clocks (definidos em drivers/clock.c)                              */
/* ------------------------------------------------------------------ */
#define SYSCLK_HZ           72000000UL  /* HSE 8 MHz x PLL 9           */
#define PCLK1_HZ            36000000UL  /* APB1 = SYSCLK / 2           */
#define TIMCLK_APB1_HZ      72000000UL  /* TIM2/TIM3: PCLK1 x 2 (RM0008 7.2) */

/* ------------------------------------------------------------------ */
/* Mapa de pinos — shield do Blue Pill                                */
/* ------------------------------------------------------------------ */
/* Entradas: pull-up externo de 10 kΩ ao 3V3 (R3/R4) e botão ligado ao GND.
 * O nível é 1 em repouso e 0 com o botão apertado (ativo em nível baixo). */
#define BOTAO_NIVEL_ATIVO   0U   /* nível lido em PA0/PA1 quando apertado */
#define PINO_BOTAO_MAIS     0U   /* PA0 — SW1 "Aumenta" (R3 10k)       */
#define PINO_BOTAO_MENOS    1U   /* PA1 — SW2 "Reduz"   (R4 10k)       */

/* Saídas */
#define PINO_LED_LUZ        2U   /* PA2 — D1 branco, TIM2_CH3 (PWM), R5 330 Ω */
#define PINO_LED_STATUS     3U   /* PA3 — D2 verde, GPIO, R6 1 kΩ      */

/* I2C1 (sem remapeamento) */
#define PINO_I2C_SCL        6U   /* PB6 — R1 4,7 kΩ pull-up            */
#define PINO_I2C_SDA        7U   /* PB7 — R2 4,7 kΩ pull-up            */

/* ------------------------------------------------------------------ */
/* I2C e sensor                                                        */
/* ------------------------------------------------------------------ */
#define I2C_FREQ_HZ         100000UL    /* Standard mode               */
#define I2C_TIMEOUT_MS      5U          /* Espera máxima por flag      */
#define BH1750_ENDERECO     0x23U       /* Pino ADDR em nível baixo    */

/* ------------------------------------------------------------------ */
/* Temporização                                                        */
/* ------------------------------------------------------------------ */
#define PERIODO_LEITURA_MS  200U        /* TIM3: > 180 ms (tempo máx. de conversão H-Res) */
#define PWM_FREQ_HZ         1000U       /* TIM2: acima da percepção de cintilação */
#define DEBOUNCE_MS         20U         /* Amostras estáveis exigidas  */
#define STATUS_OK_MEIO_PERIODO_MS    500U   /* 1 Hz */
#define STATUS_ERRO_MEIO_PERIODO_MS  100U   /* 5 Hz */

/* ------------------------------------------------------------------ */
/* Parâmetros da aplicação                                             */
/* ------------------------------------------------------------------ */
#define LIMITE_INICIAL_LUX  300U
#define LIMITE_PASSO_LUX    50U
#define LIMITE_MIN_LUX      50U
#define LIMITE_MAX_LUX      1000U
#define HISTERESE_LUX       20U
#define BRILHO_MIN_PCT      20U   /* Brilho logo abaixo do limite      */
#define BRILHO_FALHA_PCT    100U  /* Falha do sensor: luz acesa (modo seguro) */

#endif /* CONFIG_H */
