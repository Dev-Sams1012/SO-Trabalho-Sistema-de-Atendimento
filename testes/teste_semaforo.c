#include "semaforo/semaforo.h"

#include <errno.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>

#define NOME_TESTE "/sem_teste_semaforo"

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

int main(void) {
  // Usa um nome próprio para não tocar nos semáforos do atendimento.
  semaforo_destruir(NOME_TESTE, SEM_FAILED);
  sem_t *a = semaforo_criar(NOME_TESTE);
  VERIFICAR(a != SEM_FAILED);
  VERIFICAR(sem_trywait(a) == 0);
  VERIFICAR(sem_trywait(a) == -1 && errno == EAGAIN);

  sem_t *b = semaforo_abrir(NOME_TESTE);
  // Os dois descritores enxergam o mesmo contador nomeado.
  VERIFICAR(b != SEM_FAILED);
  VERIFICAR(sem_post(b) == 0);
  VERIFICAR(sem_trywait(a) == 0);
  VERIFICAR(sem_post(a) == 0);
  sem_close(b);

  semaforo_destruir(NOME_TESTE, a);
  VERIFICAR(semaforo_abrir(NOME_TESTE) == SEM_FAILED);

  printf("teste_semaforo: ok\n");
  return 0;
}
