#include "relogio/relogio.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

int main(void) {
  relogio_iniciar();
  VERIFICAR(relogio_atual_ms() < 50);

  usleep(80 * 1000);
  long long anterior = relogio_atual_ms();
  // CLOCK_MONOTONIC não deve recuar entre leituras.
  VERIFICAR(anterior >= 80 && anterior < 400);
  for (int i = 0; i < 1000; i++) {
    long long agora = relogio_atual_ms();
    VERIFICAR(agora >= anterior);
    anterior = agora;
  }

  relogio_iniciar();
  // Reiniciar troca o ponto de referência.
  long long inicio = relogio_atual_ms();
  usleep(50 * 1000);
  VERIFICAR(relogio_atual_ms() - inicio >= 49);

  printf("teste_relogio: ok\n");
  return 0;
}
