#include "cliente_info/cliente_info.h"

#include <stdio.h>
#include <stdlib.h>

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

int main(void) {
  Cliente baixa = {.prioridade = PRIORIDADE_BAIXA};
  Cliente alta = {.prioridade = PRIORIDADE_ALTA};

  // A prioridade alta usa metade da paciência configurada.
  VERIFICAR(paciencia_do_cliente(baixa, 1000) == 1000);
  VERIFICAR(paciencia_do_cliente(alta, 1000) == 500);
  VERIFICAR(paciencia_do_cliente(alta, 1) == 0);
  VERIFICAR(paciencia_do_cliente(baixa, 1) == 1);
  VERIFICAR(paciencia_do_cliente((Cliente){.prioridade = 7}, 1000) == -1);

  printf("teste_cliente_info: ok\n");
  return 0;
}
