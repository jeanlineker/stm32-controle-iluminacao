/**
 * @file    i2c.h
 * @brief   Driver do I2C1 (mestre, 7 bits, polling) por registradores.
 *
 * Pinos: PB6 = SCL, PB7 = SDA (função alternativa, open-drain).
 * Modo standard, 100 kHz, com PCLK1 = 36 MHz.
 */
#ifndef I2C_H
#define I2C_H

#include <stdint.h>

typedef enum {
    I2C_OK = 0,
    I2C_ERRO_TIMEOUT = -1,   /* flag esperada não veio a tempo          */
    I2C_ERRO_NACK    = -2,   /* escravo não respondeu (AF = 1)          */
    I2C_ERRO_BARRAMENTO = -3,/* BERR/ARLO ou BUSY preso                 */
    I2C_ERRO_PARAMETRO  = -4
} i2c_status_t;

/** Recupera o barramento, reseta e configura o I2C1 em 100 kHz. */
i2c_status_t i2c_inicia(void);

/** Escreve n bytes no escravo de 7 bits `endereco`. */
i2c_status_t i2c_escreve(uint8_t endereco, const uint8_t *dados, uint32_t n);

/** Lê n bytes (n >= 1) do escravo de 7 bits `endereco`. */
i2c_status_t i2c_le(uint8_t endereco, uint8_t *dados, uint32_t n);

/** Contadores para diagnóstico (inspecionáveis pelo GDB). */
typedef struct {
    uint32_t transacoes;
    uint32_t nacks;
    uint32_t timeouts;
    uint32_t reinicios;
} i2c_estatisticas_t;

extern volatile i2c_estatisticas_t i2c_estat;

#endif
