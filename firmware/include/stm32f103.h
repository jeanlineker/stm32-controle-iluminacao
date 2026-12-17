/**
 * @file    stm32f103.h
 * @brief   Mapa de registradores do STM32F103C8 usado neste projeto.
 *
 * Escrito à mão a partir do manual de referência RM0008 (rev. 21) e do
 * PM0056 (núcleo Cortex-M3). Contém apenas os periféricos usados pelo
 * firmware: RCC, FLASH, GPIOA/GPIOB, AFIO, I2C1, TIM2, TIM3, SysTick e NVIC.
 *
 * Não usa HAL, CubeMX nem os cabeçalhos CMSIS da ST: cada endereço e cada
 * bit abaixo tem a seção do RM0008 correspondente no comentário.
 */
#ifndef STM32F103_H
#define STM32F103_H

#include <stdint.h>

#define __IO volatile

/* ------------------------------------------------------------------ */
/* Endereços base (RM0008, seção 3.3 "Memory map")                    */
/* ------------------------------------------------------------------ */
#define PERIPH_BASE     0x40000000UL
#define APB1_BASE       (PERIPH_BASE + 0x00000UL)
#define APB2_BASE       (PERIPH_BASE + 0x10000UL)
#define AHB_BASE        (PERIPH_BASE + 0x20000UL)

#define TIM2_BASE       (APB1_BASE + 0x0000UL)   /* 0x4000 0000 */
#define TIM3_BASE       (APB1_BASE + 0x0400UL)   /* 0x4000 0400 */
#define I2C1_BASE       (APB1_BASE + 0x5400UL)   /* 0x4000 5400 */
#define AFIO_BASE       (APB2_BASE + 0x0000UL)   /* 0x4001 0000 */
#define GPIOA_BASE      (APB2_BASE + 0x0800UL)   /* 0x4001 0800 */
#define GPIOB_BASE      (APB2_BASE + 0x0C00UL)   /* 0x4001 0C00 */
#define RCC_BASE        (AHB_BASE  + 0x1000UL)   /* 0x4002 1000 */
#define FLASH_R_BASE    (AHB_BASE  + 0x2000UL)   /* 0x4002 2000 */

#define SCS_BASE        0xE000E000UL
#define SYSTICK_BASE    (SCS_BASE + 0x0010UL)    /* 0xE000 E010 */
#define NVIC_BASE       (SCS_BASE + 0x0100UL)    /* 0xE000 E100 */

/* ------------------------------------------------------------------ */
/* Estruturas de registradores                                        */
/* ------------------------------------------------------------------ */

/* RCC — RM0008 seção 7.3 */
typedef struct {
    __IO uint32_t CR;        /* 0x00 */
    __IO uint32_t CFGR;      /* 0x04 */
    __IO uint32_t CIR;       /* 0x08 */
    __IO uint32_t APB2RSTR;  /* 0x0C */
    __IO uint32_t APB1RSTR;  /* 0x10 */
    __IO uint32_t AHBENR;    /* 0x14 */
    __IO uint32_t APB2ENR;   /* 0x18 */
    __IO uint32_t APB1ENR;   /* 0x1C */
    __IO uint32_t BDCR;      /* 0x20 */
    __IO uint32_t CSR;       /* 0x24 */
} RCC_TypeDef;

/* FLASH — RM0008 seção 3.3.3 / PM0075 */
typedef struct {
    __IO uint32_t ACR;       /* 0x00 */
} FLASH_TypeDef;

/* GPIO — RM0008 seção 9.2 */
typedef struct {
    __IO uint32_t CRL;       /* 0x00: configuração dos pinos 0..7  */
    __IO uint32_t CRH;       /* 0x04: configuração dos pinos 8..15 */
    __IO uint32_t IDR;       /* 0x08: dados de entrada             */
    __IO uint32_t ODR;       /* 0x0C: dados de saída               */
    __IO uint32_t BSRR;      /* 0x10: set/reset atômico            */
    __IO uint32_t BRR;       /* 0x14: reset atômico                */
    __IO uint32_t LCKR;      /* 0x18 */
} GPIO_TypeDef;

/* AFIO — RM0008 seção 9.4 */
typedef struct {
    __IO uint32_t EVCR;      /* 0x00 */
    __IO uint32_t MAPR;      /* 0x04 */
    __IO uint32_t EXTICR[4]; /* 0x08..0x14 */
    uint32_t      RESERVED;  /* 0x18 */
    __IO uint32_t MAPR2;     /* 0x1C */
} AFIO_TypeDef;

/* I2C — RM0008 seção 26.6 */
typedef struct {
    __IO uint32_t CR1;       /* 0x00 */
    __IO uint32_t CR2;       /* 0x04 */
    __IO uint32_t OAR1;      /* 0x08 */
    __IO uint32_t OAR2;      /* 0x0C */
    __IO uint32_t DR;        /* 0x10 */
    __IO uint32_t SR1;       /* 0x14 */
    __IO uint32_t SR2;       /* 0x18 */
    __IO uint32_t CCR;       /* 0x1C */
    __IO uint32_t TRISE;     /* 0x20 */
} I2C_TypeDef;

/* TIM2..TIM5 (general-purpose) — RM0008 seção 15.4 */
typedef struct {
    __IO uint32_t CR1;       /* 0x00 */
    __IO uint32_t CR2;       /* 0x04 */
    __IO uint32_t SMCR;      /* 0x08 */
    __IO uint32_t DIER;      /* 0x0C */
    __IO uint32_t SR;        /* 0x10 */
    __IO uint32_t EGR;       /* 0x14 */
    __IO uint32_t CCMR1;     /* 0x18 */
    __IO uint32_t CCMR2;     /* 0x1C */
    __IO uint32_t CCER;      /* 0x20 */
    __IO uint32_t CNT;       /* 0x24 */
    __IO uint32_t PSC;       /* 0x28 */
    __IO uint32_t ARR;       /* 0x2C */
    uint32_t      RESERVED1; /* 0x30 */
    __IO uint32_t CCR1;      /* 0x34 */
    __IO uint32_t CCR2;      /* 0x38 */
    __IO uint32_t CCR3;      /* 0x3C */
    __IO uint32_t CCR4;      /* 0x40 */
    uint32_t      RESERVED2; /* 0x44 */
    __IO uint32_t DCR;       /* 0x48 */
    __IO uint32_t DMAR;      /* 0x4C */
} TIM_TypeDef;

/* SysTick — PM0056 seção 4.5 */
typedef struct {
    __IO uint32_t CTRL;      /* 0x00 */
    __IO uint32_t LOAD;      /* 0x04 */
    __IO uint32_t VAL;       /* 0x08 */
    __IO uint32_t CALIB;     /* 0x0C */
} SysTick_TypeDef;

/* NVIC — PM0056 seção 4.3 */
typedef struct {
    __IO uint32_t ISER[8];   /* 0x000 */
    uint32_t      RESERVED0[24];
    __IO uint32_t ICER[8];   /* 0x080 */
    uint32_t      RESERVED1[24];
    __IO uint32_t ISPR[8];   /* 0x100 */
    uint32_t      RESERVED2[24];
    __IO uint32_t ICPR[8];   /* 0x180 */
    uint32_t      RESERVED3[24];
    __IO uint32_t IABR[8];   /* 0x200 */
    uint32_t      RESERVED4[56];
    __IO uint8_t  IP[240];   /* 0x300 */
} NVIC_TypeDef;

/* ------------------------------------------------------------------ */
/* Instâncias                                                         */
/* ------------------------------------------------------------------ */
#define RCC      ((RCC_TypeDef *)     RCC_BASE)
#define FLASH    ((FLASH_TypeDef *)   FLASH_R_BASE)
#define GPIOA    ((GPIO_TypeDef *)    GPIOA_BASE)
#define GPIOB    ((GPIO_TypeDef *)    GPIOB_BASE)
#define AFIO     ((AFIO_TypeDef *)    AFIO_BASE)
#define I2C1     ((I2C_TypeDef *)     I2C1_BASE)
#define TIM2     ((TIM_TypeDef *)     TIM2_BASE)
#define TIM3     ((TIM_TypeDef *)     TIM3_BASE)
#define SYSTICK  ((SysTick_TypeDef *) SYSTICK_BASE)
#define NVIC     ((NVIC_TypeDef *)    NVIC_BASE)

/* ------------------------------------------------------------------ */
/* Bits usados                                                        */
/* ------------------------------------------------------------------ */

/* RCC_CR */
#define RCC_CR_HSION        (1UL << 0)
#define RCC_CR_HSIRDY       (1UL << 1)
#define RCC_CR_HSEON        (1UL << 16)
#define RCC_CR_HSERDY       (1UL << 17)
#define RCC_CR_PLLON        (1UL << 24)
#define RCC_CR_PLLRDY       (1UL << 25)

/* RCC_CFGR */
#define RCC_CFGR_SW_Pos     0U
#define RCC_CFGR_SW_PLL     (2UL << 0)
#define RCC_CFGR_SWS_Msk    (3UL << 2)
#define RCC_CFGR_SWS_PLL    (2UL << 2)
#define RCC_CFGR_HPRE_DIV1  (0UL << 4)
#define RCC_CFGR_PPRE1_DIV2 (4UL << 8)
#define RCC_CFGR_PPRE2_DIV1 (0UL << 11)
#define RCC_CFGR_PLLSRC_HSE (1UL << 16)
#define RCC_CFGR_PLLXTPRE   (1UL << 17)
#define RCC_CFGR_PLLMUL_Pos 18U
#define RCC_CFGR_PLLMUL9    (7UL << 18)   /* PLLMUL = 0111 -> x9 */

/* RCC_APB2ENR */
#define RCC_APB2ENR_AFIOEN  (1UL << 0)
#define RCC_APB2ENR_IOPAEN  (1UL << 2)
#define RCC_APB2ENR_IOPBEN  (1UL << 3)

/* RCC_APB1ENR / RCC_APB1RSTR */
#define RCC_APB1ENR_TIM2EN  (1UL << 0)
#define RCC_APB1ENR_TIM3EN  (1UL << 1)
#define RCC_APB1ENR_I2C1EN  (1UL << 21)
#define RCC_APB1RSTR_I2C1RST (1UL << 21)

/* FLASH_ACR */
#define FLASH_ACR_LATENCY_2 (2UL << 0)
#define FLASH_ACR_PRFTBE    (1UL << 4)

/* AFIO_MAPR */
#define AFIO_MAPR_SWJ_CFG_Msk     (7UL << 24)
#define AFIO_MAPR_SWJ_CFG_JTAGDIS (2UL << 24)  /* SWD ativo, JTAG desligado */

/* I2C_CR1 */
#define I2C_CR1_PE          (1UL << 0)
#define I2C_CR1_START       (1UL << 8)
#define I2C_CR1_STOP        (1UL << 9)
#define I2C_CR1_ACK         (1UL << 10)
#define I2C_CR1_POS         (1UL << 11)
#define I2C_CR1_SWRST       (1UL << 15)

/* I2C_SR1 */
#define I2C_SR1_SB          (1UL << 0)
#define I2C_SR1_ADDR        (1UL << 1)
#define I2C_SR1_BTF         (1UL << 2)
#define I2C_SR1_RXNE        (1UL << 6)
#define I2C_SR1_TXE         (1UL << 7)
#define I2C_SR1_BERR        (1UL << 8)
#define I2C_SR1_ARLO        (1UL << 9)
#define I2C_SR1_AF          (1UL << 10)

/* I2C_SR2 */
#define I2C_SR2_BUSY        (1UL << 1)

/* TIMx */
#define TIM_CR1_CEN         (1UL << 0)
#define TIM_CR1_ARPE        (1UL << 7)
#define TIM_DIER_UIE        (1UL << 0)
#define TIM_SR_UIF          (1UL << 0)
#define TIM_EGR_UG          (1UL << 0)
#define TIM_CCMR2_OC3PE     (1UL << 3)
#define TIM_CCMR2_OC3M_PWM1 (6UL << 4)
#define TIM_CCMR2_OC3M_Msk  (7UL << 4)
#define TIM_CCER_CC3E       (1UL << 8)

/* SysTick_CTRL */
#define SYSTICK_CTRL_ENABLE    (1UL << 0)
#define SYSTICK_CTRL_TICKINT   (1UL << 1)
#define SYSTICK_CTRL_CLKSOURCE (1UL << 2)   /* 1 = HCLK */

/* Números de interrupção (RM0008, tabela 63) */
#define TIM2_IRQn   28
#define TIM3_IRQn   29

static inline void nvic_habilita(uint32_t irq)
{
    NVIC->ISER[irq >> 5] = 1UL << (irq & 0x1FU);
}

static inline void nvic_prioridade(uint32_t irq, uint8_t prio)
{
    /* O STM32F103 implementa 4 bits de prioridade (os mais significativos). */
    NVIC->IP[irq] = (uint8_t)(prio << 4);
}

static inline void habilita_irq(void)  { __asm volatile ("cpsie i" ::: "memory"); }
static inline void desabilita_irq(void) { __asm volatile ("cpsid i" ::: "memory"); }
static inline void espera_interrupcao(void) { __asm volatile ("wfi"); }

#endif /* STM32F103_H */
