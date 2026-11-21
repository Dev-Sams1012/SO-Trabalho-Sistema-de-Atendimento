#include "fila/fila.h"

#include <stdio.h>
#include <stdlib.h>

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

static Fila fila;

static Cliente cliente(int pid, PRIORIDADE prioridade) {
  return (Cliente){.pid = pid, .prioridade = prioridade};
}

static int retirar(void) {
  Cliente *proximo = fila_espiar(&fila);
  if (proximo == NULL)
    return -1;
  int pid = proximo->pid;
  VERIFICAR(fila_remover(&fila) == 0);
  return pid;
}

int main(void) {
  fila_iniciar(&fila);
  VERIFICAR(fila_vazia(&fila));
  VERIFICAR(fila_espiar(&fila) == NULL);
  VERIFICAR(fila_remover(&fila) == -1);

  // Clientes de prioridade alta passam na frente, sem quebrar o FIFO da baixa.
  VERIFICAR(fila_inserir(&fila, cliente(1, PRIORIDADE_BAIXA)) == 0);
  VERIFICAR(fila_inserir(&fila, cliente(2, PRIORIDADE_BAIXA)) == 0);
  VERIFICAR(fila_inserir(&fila, cliente(3, PRIORIDADE_ALTA)) == 0);
  VERIFICAR(retirar() == 3);
  VERIFICAR(retirar() == 1);
  VERIFICAR(retirar() == 2);

  fila_iniciar(&fila);
  // A capacidade é global, não uma capacidade por prioridade.
  for (int i = 0; i < FILA_CAPACIDADE; i++)
    VERIFICAR(fila_inserir(&fila, cliente(i, PRIORIDADE_BAIXA)) == 0);
  VERIFICAR(fila_cheia(&fila));
  VERIFICAR(fila_inserir(&fila, cliente(100, PRIORIDADE_ALTA)) == -1);
  for (int i = 0; i < FILA_CAPACIDADE; i++)
    VERIFICAR(retirar() == i);

  for (int i = 0; i < 2 * FILA_CAPACIDADE; i++) {
    // Exercita o retorno ao início do vetor circular.
    VERIFICAR(fila_inserir(&fila, cliente(i, PRIORIDADE_BAIXA)) == 0);
    VERIFICAR(retirar() == i);
  }
  VERIFICAR(fila_vazia(&fila));

  printf("teste_fila: ok\n");
  return 0;
}
