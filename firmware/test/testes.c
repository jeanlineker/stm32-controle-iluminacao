/**
 * @file    testes.c
 * @brief   Testes unitários da lógica pura, executados no PC (make test).
 *
 * Cobrem os critérios T4 (debounce), T9 (liga/desliga com histerese),
 * T10 (passo e saturação do limite) e a conversão do BH1750.
 */
#include <stdio.h>
#include "config.h"
#include "controle.h"
#include "debounce.h"
#include "../drivers/bh1750.h"

static int falhas;
static int total;

#define VERIFICA(cond) do {                                              \
        total++;                                                          \
        if (!(cond)) {                                                    \
            falhas++;                                                     \
            printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                 \
    } while (0)

static void teste_conversao_bh1750(void)
{
    VERIFICA(bh1750_bruto_para_lux(0) == 0);
    VERIFICA(bh1750_bruto_para_lux(120) == 100);      /* 120 / 1,2 */
    VERIFICA(bh1750_bruto_para_lux(360) == 300);
    VERIFICA(bh1750_bruto_para_lux(65535) == 54612);  /* fundo de escala */
}

static void teste_limite(void)
{
    controle_t c;
    controle_inicia(&c);
    VERIFICA(c.limite_lux == LIMITE_INICIAL_LUX);

    controle_ajusta_limite(&c, +1);
    VERIFICA(c.limite_lux == LIMITE_INICIAL_LUX + LIMITE_PASSO_LUX);
    controle_ajusta_limite(&c, -1);
    VERIFICA(c.limite_lux == LIMITE_INICIAL_LUX);

    for (int i = 0; i < 50; i++) {
        controle_ajusta_limite(&c, +1);
    }
    VERIFICA(c.limite_lux == LIMITE_MAX_LUX);

    for (int i = 0; i < 50; i++) {
        controle_ajusta_limite(&c, -1);
    }
    VERIFICA(c.limite_lux == LIMITE_MIN_LUX);
}

static void teste_histerese(void)
{
    controle_t c;
    controle_inicia(&c);                 /* limite = 300 lx */

    controle_atualiza(&c, 500);
    VERIFICA(!c.luz_ligada && c.brilho_pct == 0);

    controle_atualiza(&c, 299);          /* abaixo do limite: liga */
    VERIFICA(c.luz_ligada);
    VERIFICA(c.brilho_pct >= BRILHO_MIN_PCT);

    controle_atualiza(&c, 310);          /* dentro da histerese: continua */
    VERIFICA(c.luz_ligada && c.brilho_pct == BRILHO_MIN_PCT);

    controle_atualiza(&c, 320);          /* = limite + histerese: continua */
    VERIFICA(c.luz_ligada);

    controle_atualiza(&c, 321);          /* acima: desliga */
    VERIFICA(!c.luz_ligada && c.brilho_pct == 0);

    controle_atualiza(&c, 305);          /* desligada e acima do limite: fica */
    VERIFICA(!c.luz_ligada);
}

static void teste_brilho(void)
{
    controle_t c;
    controle_inicia(&c);

    controle_atualiza(&c, 0);            /* escuro total */
    VERIFICA(c.brilho_pct == 100);

    controle_atualiza(&c, 150);          /* metade do limite */
    VERIFICA(c.brilho_pct == BRILHO_MIN_PCT + (100 - BRILHO_MIN_PCT) / 2);

    uint8_t anterior = 101;
    for (uint32_t lux = 0; lux < 300; lux += 10) {   /* monotônico */
        controle_atualiza(&c, lux);
        VERIFICA(c.brilho_pct <= anterior);
        anterior = c.brilho_pct;
    }
}

static void teste_falha(void)
{
    controle_t c;
    controle_inicia(&c);
    controle_falha(&c);
    VERIFICA(c.falha_sensor && c.brilho_pct == BRILHO_FALHA_PCT);

    controle_atualiza(&c, 1000);         /* sensor voltou: sai do modo seguro */
    VERIFICA(!c.falha_sensor && !c.luz_ligada);
}

/* Hardware real: pull-up externo, botão ao GND -> pino em 1 solto e 0 apertado. */
static void teste_polaridade_ativo_baixo(void)
{
    debounce_t d;
    int eventos = 0;
    const uint8_t nivel_ativo = 0;

    VERIFICA(debounce_nivel_para_apertado(1, nivel_ativo) == 0);   /* repouso */
    VERIFICA(debounce_nivel_para_apertado(0, nivel_ativo) == 1);   /* apertado */

    debounce_inicia(&d, debounce_nivel_para_apertado(1, nivel_ativo));
    for (int ms = 0; ms < 50; ms++) {     /* repouso: nada */
        eventos += debounce_atualiza(&d, debounce_nivel_para_apertado(1, nivel_ativo), DEBOUNCE_MS);
    }
    VERIFICA(eventos == 0);
    for (int ms = 0; ms < 50; ms++) {     /* aperta (pino vai a 0): 1 evento, na descida */
        eventos += debounce_atualiza(&d, debounce_nivel_para_apertado(0, nivel_ativo), DEBOUNCE_MS);
    }
    VERIFICA(eventos == 1);
    for (int ms = 0; ms < 50; ms++) {     /* solta (pino volta a 1): sem novo evento */
        eventos += debounce_atualiza(&d, debounce_nivel_para_apertado(1, nivel_ativo), DEBOUNCE_MS);
    }
    VERIFICA(eventos == 1);
}

static void teste_debounce(void)
{
    debounce_t d;
    int eventos = 0;

    debounce_inicia(&d, 0);

    /* Pressionamento com trepidação de 6 ms (sequência 1010110...) e depois 1 estável. */
    const uint8_t trepida[] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1};
    for (unsigned i = 0; i < sizeof trepida; i++) {
        eventos += debounce_atualiza(&d, trepida[i], DEBOUNCE_MS);
    }
    VERIFICA(eventos == 0);

    for (int ms = 0; ms < 100; ms++) {
        eventos += debounce_atualiza(&d, 1, DEBOUNCE_MS);
    }
    VERIFICA(eventos == 1);              /* exatamente um evento */

    /* Soltar com trepidação não gera evento. */
    for (unsigned i = 0; i < sizeof trepida; i++) {
        eventos += debounce_atualiza(&d, (uint8_t)!trepida[i], DEBOUNCE_MS);
    }
    for (int ms = 0; ms < 100; ms++) {
        eventos += debounce_atualiza(&d, 0, DEBOUNCE_MS);
    }
    VERIFICA(eventos == 1);

    /* Pulso de ruído mais curto que DEBOUNCE_MS é ignorado. */
    for (unsigned ms = 0; ms + 1U < DEBOUNCE_MS; ms++) {
        eventos += debounce_atualiza(&d, 1, DEBOUNCE_MS);
    }
    eventos += debounce_atualiza(&d, 0, DEBOUNCE_MS);
    VERIFICA(eventos == 1);

    /* 20 pressionamentos limpos -> 20 eventos (critério do T4). */
    eventos = 0;
    for (int p = 0; p < 20; p++) {
        for (int ms = 0; ms < 60; ms++) {
            eventos += debounce_atualiza(&d, 1, DEBOUNCE_MS);
        }
        for (int ms = 0; ms < 60; ms++) {
            eventos += debounce_atualiza(&d, 0, DEBOUNCE_MS);
        }
    }
    VERIFICA(eventos == 20);
}

int main(void)
{
    teste_conversao_bh1750();
    teste_limite();
    teste_histerese();
    teste_brilho();
    teste_falha();
    teste_debounce();
    teste_polaridade_ativo_baixo();

    printf("%d verificações, %d falha(s)\n", total, falhas);
    return falhas ? 1 : 0;
}
