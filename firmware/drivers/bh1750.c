/**
 * @file    bh1750.c
 * @brief   Comandos do BH1750 sobre o driver de I2C.
 *
 * Quadros no barramento:
 *   Escrita : S | 0x46 (0x23<<1 | W) | A | CMD | A | P
 *   Leitura : S | 0x47 (0x23<<1 | R) | A | MSB | A | LSB | N | P
 */
#include "bh1750.h"
#include "i2c.h"
#include "config.h"

static int envia_comando(uint8_t cmd)
{
    return (i2c_escreve(BH1750_ENDERECO, &cmd, 1U) == I2C_OK) ? 0 : -1;
}

int bh1750_inicia(void)
{
    if (envia_comando(BH1750_CMD_POWER_ON) != 0) {
        return -1;
    }
    if (envia_comando(BH1750_CMD_RESET) != 0) {   /* zera o registrador de dados */
        return -1;
    }
    return envia_comando(BH1750_CMD_CONT_HRES);
}

int bh1750_le_bruto(uint16_t *bruto)
{
    uint8_t buf[2];

    if (i2c_le(BH1750_ENDERECO, buf, 2U) != I2C_OK) {
        return -1;
    }
    *bruto = (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    return 0;
}
