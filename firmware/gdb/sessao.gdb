# =====================================================================
#  Sessão de depuração (requisito 3.6) — use com:  make debug-server
#  e, em outro terminal:                             make gdb
# =====================================================================
set pagination off
set print pretty on
target extended-remote :3333
monitor reset halt
load
monitor reset halt

# ---- Comandos auxiliares --------------------------------------------
define regs_gpio
  printf "GPIOA CRL  = 0x%08x  (PA0/PA1 entrada, PA2 AF-PP, PA3 saída)\n", *(unsigned int*)0x40010800
  printf "GPIOA IDR  = 0x%08x  (bit0 = botão +, bit1 = botão -; 1 em repouso, 0 apertado)\n",        *(unsigned int*)0x40010808
  printf "GPIOA ODR  = 0x%08x  (bit3 = LED de status)\n",                  *(unsigned int*)0x4001080C
  printf "GPIOB CRL  = 0x%08x  (PB6/PB7 = 0xE: AF open-drain)\n",         *(unsigned int*)0x40010C00
end
document regs_gpio
Mostra CRL, IDR e ODR das portas usadas.
end

define regs_i2c
  printf "I2C1 CR1   = 0x%08x  (bit0 PE)\n",              *(unsigned int*)0x40005400
  printf "I2C1 CR2   = 0x%08x  (FREQ esperado = 36)\n",   *(unsigned int*)0x40005404
  printf "I2C1 SR1   = 0x%08x\n",                         *(unsigned int*)0x40005414
  printf "I2C1 SR2   = 0x%08x  (bit1 BUSY)\n",            *(unsigned int*)0x40005418
  printf "I2C1 CCR   = %u      (esperado 180)\n",         *(unsigned int*)0x4000541C
  printf "I2C1 TRISE = %u      (esperado 37)\n",          *(unsigned int*)0x40005420
  print i2c_estat
end
document regs_i2c
Mostra os registradores do I2C1 e os contadores do driver.
end

define regs_tim
  printf "TIM2 PSC=%u ARR=%u CCR3=%u (PWM 1 kHz)\n", *(unsigned int*)0x40000028, *(unsigned int*)0x4000002C, *(unsigned int*)0x4000003C
  printf "TIM3 PSC=%u ARR=%u CNT=%u (200 ms)\n",     *(unsigned int*)0x40000428, *(unsigned int*)0x4000042C, *(unsigned int*)0x40000424
end
document regs_tim
Mostra a configuração do TIM2 (PWM) e do TIM3 (período de leitura).
end

define estado
  print lux_atual
  print limite_lux
  print brilho_atual
  print estado_app
  print contagem_mais
  print contagem_menos
end
document estado
Mostra as variáveis da aplicação.
end

# ---- Roteiro da demonstração ----------------------------------------
# 1) Para a cada leitura do sensor:
break app_processa_leitura
# 2) Para quando um botão for aceito pelo debounce:
break controle_ajusta_limite

echo \n>>> Pronto. Use: continue | estado | regs_gpio | regs_i2c | regs_tim | finish\n
echo >>> Para acender o LED de status à mão: set *(unsigned int*)0x40010810 = 0x8\n
