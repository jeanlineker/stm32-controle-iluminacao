/**
 * @file    app.c
 * @brief   Laço da aplicação (arquitetura super-loop + interrupções mínimas).
 *
 *  SysTick (1 ms) ──► amostragem/debounce dos botões, pisca do LED de status
 *  TIM3 (200 ms)  ──► leitura do BH1750 via I2C1 e atualização do controle
 *  TIM2 (1 kHz)   ──► PWM do LED de iluminação (hardware, sem CPU)
 */
#include "app.h"
#include "config.h"
#include "controle.h"
#include "debounce.h"
#include "gpio.h"
#include "i2c.h"
#include "bh1750.h"
#include "tim.h"
#include "systick.h"

volatile uint32_t     lux_atual;
volatile uint16_t     limite_lux;
volatile uint8_t      brilho_atual;
volatile app_estado_t estado_app = APP_INICIANDO;
volatile uint32_t     contagem_mais;
volatile uint32_t     contagem_menos;

static controle_t ctrl;
static debounce_t botao_mais;
static debounce_t botao_menos;
static uint32_t   ultimo_ms;
static uint32_t   ultimo_pisca_ms;
static uint8_t    descarta_proxima;   /* 1ª conversão após (re)iniciar */

/** 1 se o botão está apertado (o hardware é ativo em nível baixo: ver config.h). */
static uint8_t botao_apertado(uint32_t pino)
{
    return debounce_nivel_para_apertado((uint8_t)gpio_le(GPIOA, pino), BOTAO_NIVEL_ATIVO);
}

static void aplica_saidas(void)
{
    limite_lux   = ctrl.limite_lux;
    brilho_atual = ctrl.brilho_pct;
    tim2_pwm_brilho(ctrl.brilho_pct);
}

static void entra_em_erro(void)
{
    estado_app = APP_ERRO_SENSOR;
    controle_falha(&ctrl);
    aplica_saidas();
}

static void inicia_sensor(void)
{
    if (i2c_inicia() == I2C_OK && bh1750_inicia() == 0) {
        estado_app = APP_OK;
        descarta_proxima = 1;   /* a próxima leitura ainda é do registrador zerado */
    } else {
        entra_em_erro();
    }
}

void app_inicia(void)
{
    gpio_configura(GPIOA, PINO_BOTAO_MAIS,  GPIO_ENTRADA_FLUTUANTE);  /* pull-up externo (R3) */
    gpio_configura(GPIOA, PINO_BOTAO_MENOS, GPIO_ENTRADA_FLUTUANTE);
    gpio_desliga(GPIOA, PINO_LED_STATUS);
    gpio_configura(GPIOA, PINO_LED_STATUS, GPIO_SAIDA_PP_2MHZ);

    debounce_inicia(&botao_mais,  botao_apertado(PINO_BOTAO_MAIS));
    debounce_inicia(&botao_menos, botao_apertado(PINO_BOTAO_MENOS));

    controle_inicia(&ctrl);
    tim2_pwm_inicia();
    aplica_saidas();

    inicia_sensor();

    tim3_periodico_inicia(PERIODO_LEITURA_MS);
    ultimo_ms = systick_ms();
    ultimo_pisca_ms = ultimo_ms;
}

void app_processa_leitura(void)
{
    uint16_t bruto;

    if (estado_app == APP_ERRO_SENSOR) {
        inicia_sensor();          /* tenta de novo a cada período */
        return;
    }

    if (bh1750_le_bruto(&bruto) != 0) {
        entra_em_erro();
        return;
    }

    if (descarta_proxima) {
        descarta_proxima = 0;
        return;
    }

    lux_atual = bh1750_bruto_para_lux(bruto);
    controle_atualiza(&ctrl, lux_atual);
    aplica_saidas();
}

static void trata_botoes(void)
{
    if (debounce_atualiza(&botao_mais, botao_apertado(PINO_BOTAO_MAIS), DEBOUNCE_MS)) {
        contagem_mais++;
        controle_ajusta_limite(&ctrl, +1);
        if (estado_app == APP_OK) {
            controle_atualiza(&ctrl, lux_atual);   /* reage na hora, sem esperar o TIM3 */
        }
        aplica_saidas();
    }
    if (debounce_atualiza(&botao_menos, botao_apertado(PINO_BOTAO_MENOS), DEBOUNCE_MS)) {
        contagem_menos++;
        controle_ajusta_limite(&ctrl, -1);
        if (estado_app == APP_OK) {
            controle_atualiza(&ctrl, lux_atual);
        }
        aplica_saidas();
    }
}

static void pisca_status(uint32_t agora)
{
    uint32_t meio_periodo = (estado_app == APP_OK) ? STATUS_OK_MEIO_PERIODO_MS
                                                   : STATUS_ERRO_MEIO_PERIODO_MS;

    if ((uint32_t)(agora - ultimo_pisca_ms) >= meio_periodo) {
        ultimo_pisca_ms = agora;
        gpio_alterna(GPIOA, PINO_LED_STATUS);
    }
}

void app_executa(void)
{
    uint32_t agora = systick_ms();

    /* Tarefas de 1 ms: recupera ticks perdidos durante uma transação I2C. */
    while (ultimo_ms != agora) {
        ultimo_ms++;
        trata_botoes();
    }
    pisca_status(agora);

    if (tim3_consome_evento()) {
        app_processa_leitura();
    }
}
