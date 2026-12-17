/**
 * @file    bh1750.h
 * @brief   Driver do sensor de luminosidade BH1750FVI (ROHM) via I2C.
 *
 * Endereço 0x23 (ADDR = 0). Modo usado: Continuously H-Resolution Mode
 * (0x10), resolução de 1 lx, tempo de conversão típico de 120 ms
 * (máximo de 180 ms).
 */
#ifndef BH1750_H
#define BH1750_H

#include <stdint.h>

#define BH1750_CMD_POWER_DOWN   0x00U
#define BH1750_CMD_POWER_ON     0x01U
#define BH1750_CMD_RESET        0x07U
#define BH1750_CMD_CONT_HRES    0x10U

/** Liga o sensor e inicia a medição contínua em alta resolução. 0 = OK. */
int bh1750_inicia(void);

/** Lê o valor bruto de 16 bits (MSB primeiro). 0 = OK. */
int bh1750_le_bruto(uint16_t *bruto);

/**
 * Converte o valor bruto em lux: lux = bruto / 1,2 (datasheet, p. 7,
 * com MTreg padrão = 69). Feito em inteiros: bruto x 5 / 6.
 * Função pura, testada no host (firmware/test).
 */
static inline uint32_t bh1750_bruto_para_lux(uint16_t bruto)
{
    return ((uint32_t)bruto * 5UL) / 6UL;
}

#endif
