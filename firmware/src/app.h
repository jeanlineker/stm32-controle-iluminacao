/**
 * @file    app.h
 * @brief   Aplicação: integra botões (GPIO), sensor (I2C) e saídas (PWM/GPIO).
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>

typedef enum {
    APP_INICIANDO = 0,
    APP_OK,
    APP_ERRO_SENSOR
} app_estado_t;

/* Variáveis globais de propósito: inspecionadas no GDB durante a defesa. */
extern volatile uint32_t     lux_atual;     /* última leitura válida (lx)   */
extern volatile uint16_t     limite_lux;    /* limite configurado (lx)      */
extern volatile uint8_t      brilho_atual;  /* duty do PWM em %             */
extern volatile app_estado_t estado_app;
extern volatile uint32_t     contagem_mais; /* pressionamentos aceitos (T4) */
extern volatile uint32_t     contagem_menos;

void app_inicia(void);

/** Uma iteração do laço principal (não bloqueante). */
void app_executa(void);

/** Chamada a cada leitura do sensor (ponto de breakpoint sugerido). */
void app_processa_leitura(void);

#endif
