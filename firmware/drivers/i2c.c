/**
 * @file    i2c.c
 * @brief   I2C1 mestre por polling, seguindo as sequências do RM0008 26.3.3
 *          (recepção de 1, 2 e N > 2 bytes) e as notas da errata ES096.
 *
 * Dimensionamento (RM0008 26.6.8 e 26.6.9):
 *   CR2.FREQ = 36           (PCLK1 = 36 MHz)
 *   CCR      = 36 MHz / (2 x 100 kHz) = 180   (Sm: Thigh = Tlow = CCR x Tpclk1)
 *   TRISE    = 1000 ns / 27,8 ns + 1 = 37     (tempo de subida máx. do Sm)
 */
#include "i2c.h"
#include "gpio.h"
#include "systick.h"
#include "config.h"
#include "stm32f103.h"

volatile i2c_estatisticas_t i2c_estat;

/* ------------------------------------------------------------------ */
/* Auxiliares                                                          */
/* ------------------------------------------------------------------ */

static void atraso_curto(void)
{
    /* ~5 us a 72 MHz: meio período de SCL na recuperação do barramento. */
    for (volatile uint32_t i = 0; i < 60U; i++) {
    }
}

/**
 * Se um escravo ficou segurando SDA em 0 (reset no meio de uma leitura),
 * gera até 9 pulsos de clock em SCL e uma condição de STOP manual.
 * Procedimento clássico da especificação I2C (UM10204, seção 3.1.16).
 */
static void recupera_barramento(void)
{
    gpio_liga(GPIOB, PINO_I2C_SCL);
    gpio_liga(GPIOB, PINO_I2C_SDA);
    gpio_configura(GPIOB, PINO_I2C_SCL, GPIO_SAIDA_OD_2MHZ);
    gpio_configura(GPIOB, PINO_I2C_SDA, GPIO_SAIDA_OD_2MHZ);
    atraso_curto();

    for (uint32_t i = 0; i < 9U && gpio_le(GPIOB, PINO_I2C_SDA) == 0U; i++) {
        gpio_desliga(GPIOB, PINO_I2C_SCL);
        atraso_curto();
        gpio_liga(GPIOB, PINO_I2C_SCL);
        atraso_curto();
    }

    /* STOP: SDA sobe enquanto SCL está em 1. */
    gpio_desliga(GPIOB, PINO_I2C_SDA);
    atraso_curto();
    gpio_liga(GPIOB, PINO_I2C_SCL);
    atraso_curto();
    gpio_liga(GPIOB, PINO_I2C_SDA);
    atraso_curto();
}

static i2c_status_t espera_sr1(uint32_t mascara)
{
    uint32_t inicio = systick_ms();

    while ((I2C1->SR1 & mascara) == 0U) {
        if (I2C1->SR1 & I2C_SR1_AF) {
            I2C1->SR1 &= ~I2C_SR1_AF;
            I2C1->CR1 |= I2C_CR1_STOP;
            i2c_estat.nacks++;
            return I2C_ERRO_NACK;
        }
        if (I2C1->SR1 & (I2C_SR1_BERR | I2C_SR1_ARLO)) {
            I2C1->SR1 &= ~(I2C_SR1_BERR | I2C_SR1_ARLO);
            return I2C_ERRO_BARRAMENTO;
        }
        if ((uint32_t)(systick_ms() - inicio) > I2C_TIMEOUT_MS) {
            I2C1->CR1 |= I2C_CR1_STOP;
            i2c_estat.timeouts++;
            return I2C_ERRO_TIMEOUT;
        }
    }
    return I2C_OK;
}

static i2c_status_t espera_livre(void)
{
    uint32_t inicio = systick_ms();

    while (I2C1->SR2 & I2C_SR2_BUSY) {
        if ((uint32_t)(systick_ms() - inicio) > I2C_TIMEOUT_MS) {
            i2c_estat.timeouts++;
            return I2C_ERRO_BARRAMENTO;
        }
    }
    return I2C_OK;
}

static void limpa_addr(void)
{
    /* ADDR é limpo lendo SR1 seguido de SR2 (RM0008 26.6.6). */
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

/** START + endereço. Retorna com ADDR = 1 ainda não limpo. */
static i2c_status_t start_endereco(uint8_t endereco, uint8_t leitura)
{
    i2c_status_t st;

    I2C1->CR1 |= I2C_CR1_START;
    st = espera_sr1(I2C_SR1_SB);
    if (st != I2C_OK) {
        return st;
    }
    I2C1->DR = (uint32_t)((endereco << 1) | (leitura ? 1U : 0U));
    return espera_sr1(I2C_SR1_ADDR);
}

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */

i2c_status_t i2c_inicia(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    recupera_barramento();

    gpio_configura(GPIOB, PINO_I2C_SCL, GPIO_ALT_OD_2MHZ);
    gpio_configura(GPIOB, PINO_I2C_SDA, GPIO_ALT_OD_2MHZ);

    /* Reset completo do periférico pelo RCC. */
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    I2C1->CR1 = I2C_CR1_SWRST;   /* errata ES096: limpa BUSY preso */
    I2C1->CR1 = 0;

    I2C1->CR2   = PCLK1_HZ / 1000000UL;                    /* FREQ = 36  */
    I2C1->CCR   = PCLK1_HZ / (2UL * I2C_FREQ_HZ);          /* 180, Sm    */
    I2C1->TRISE = (PCLK1_HZ / 1000000UL) + 1UL;            /* 37         */
    I2C1->CR1   = I2C_CR1_PE;

    i2c_estat.reinicios++;
    return (I2C1->SR2 & I2C_SR2_BUSY) ? I2C_ERRO_BARRAMENTO : I2C_OK;
}

i2c_status_t i2c_escreve(uint8_t endereco, const uint8_t *dados, uint32_t n)
{
    i2c_status_t st;

    if (dados == 0 || n == 0U) {
        return I2C_ERRO_PARAMETRO;
    }
    i2c_estat.transacoes++;

    st = espera_livre();
    if (st != I2C_OK) {
        return st;
    }
    st = start_endereco(endereco, 0U);
    if (st != I2C_OK) {
        return st;
    }
    limpa_addr();

    for (uint32_t i = 0; i < n; i++) {
        st = espera_sr1(I2C_SR1_TXE);
        if (st != I2C_OK) {
            return st;
        }
        I2C1->DR = dados[i];
    }

    st = espera_sr1(I2C_SR1_BTF);          /* último byte saiu do shift */
    I2C1->CR1 |= I2C_CR1_STOP;
    return st;
}

i2c_status_t i2c_le(uint8_t endereco, uint8_t *dados, uint32_t n)
{
    i2c_status_t st;

    if (dados == 0 || n == 0U) {
        return I2C_ERRO_PARAMETRO;
    }
    i2c_estat.transacoes++;

    st = espera_livre();
    if (st != I2C_OK) {
        return st;
    }

    if (n == 1U) {
        /* RM0008 26.3.3, método 2 — caso de 1 byte. */
        I2C1->CR1 &= ~I2C_CR1_ACK;
        st = start_endereco(endereco, 1U);
        if (st != I2C_OK) {
            return st;
        }
        desabilita_irq();                   /* ADDR->STOP sem interrupção */
        limpa_addr();
        I2C1->CR1 |= I2C_CR1_STOP;
        habilita_irq();
        st = espera_sr1(I2C_SR1_RXNE);
        if (st == I2C_OK) {
            dados[0] = (uint8_t)I2C1->DR;
        }
        return st;
    }

    if (n == 2U) {
        /* Caso de 2 bytes: POS = 1 e NACK programado antes de limpar ADDR. */
        I2C1->CR1 |= I2C_CR1_ACK | I2C_CR1_POS;
        st = start_endereco(endereco, 1U);
        if (st != I2C_OK) {
            I2C1->CR1 &= ~I2C_CR1_POS;
            return st;
        }
        desabilita_irq();
        limpa_addr();
        I2C1->CR1 &= ~I2C_CR1_ACK;
        habilita_irq();
        st = espera_sr1(I2C_SR1_BTF);       /* byte 1 em DR, byte 2 no shift */
        if (st == I2C_OK) {
            desabilita_irq();
            I2C1->CR1 |= I2C_CR1_STOP;
            dados[0] = (uint8_t)I2C1->DR;
            habilita_irq();
            dados[1] = (uint8_t)I2C1->DR;
        }
        I2C1->CR1 &= ~I2C_CR1_POS;
        return st;
    }

    /* n > 2 */
    I2C1->CR1 |= I2C_CR1_ACK;
    st = start_endereco(endereco, 1U);
    if (st != I2C_OK) {
        return st;
    }
    limpa_addr();

    uint32_t i = 0;
    while (n - i > 3U) {
        st = espera_sr1(I2C_SR1_RXNE);
        if (st != I2C_OK) {
            return st;
        }
        dados[i++] = (uint8_t)I2C1->DR;
    }
    /* Restam 3: N-2 em DR e N-1 no shift quando BTF = 1. */
    st = espera_sr1(I2C_SR1_BTF);
    if (st != I2C_OK) {
        return st;
    }
    I2C1->CR1 &= ~I2C_CR1_ACK;
    dados[i++] = (uint8_t)I2C1->DR;
    st = espera_sr1(I2C_SR1_BTF);
    if (st != I2C_OK) {
        return st;
    }
    desabilita_irq();
    I2C1->CR1 |= I2C_CR1_STOP;
    dados[i++] = (uint8_t)I2C1->DR;
    habilita_irq();
    st = espera_sr1(I2C_SR1_RXNE);
    if (st == I2C_OK) {
        dados[i] = (uint8_t)I2C1->DR;
    }
    return st;
}
