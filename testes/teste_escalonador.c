#include "escalonador/escalonador.h"

#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

static char ordem[16];
static int posicao;
static sem_t semaforo;
static pid_t filho;
static int estado;
static int executou;

static void registrar(void *argumento) {
  for (int i = 0; i < 3; i++) {
    ordem[posicao++] = *(char *)argumento;
    escalonador_ceder();
  }
}

static void esperar_sem(void *argumento) {
  (void)argumento;
  escalonador_esperar_semaforo(&semaforo);
  executou = 1;
}

static void liberar_sem(void *argumento) {
  (void)argumento;
  escalonador_ceder();
  sem_post(&semaforo);
}

static void esperar_filho(void *argumento) {
  (void)argumento;
  VERIFICAR(escalonador_esperar_processo(filho, &estado, WUNTRACED) == filho);
}

int main(void) {
  char a = 'A', b = 'B';
  // Cada cessão deve entregar a CPU à próxima thread pronta.
  escalonador_iniciar();
  VERIFICAR(escalonador_criar_thread(registrar, &a) >= 0);
  VERIFICAR(escalonador_criar_thread(registrar, &b) >= 0);
  escalonador_executar();
  ordem[posicao] = '\0';
  VERIFICAR(strcmp(ordem, "ABABAB") == 0);

  VERIFICAR(sem_init(&semaforo, 0, 0) == 0);
  executou = 0;
  escalonador_iniciar();
  VERIFICAR(escalonador_criar_thread(esperar_sem, NULL) >= 0);
  VERIFICAR(escalonador_criar_thread(liberar_sem, NULL) >= 0);
  escalonador_executar();
  VERIFICAR(executou);
  sem_destroy(&semaforo);

  filho = fork();
  VERIFICAR(filho >= 0);
  if (filho == 0) {
    usleep(10 * 1000);
    raise(SIGSTOP);
    _exit(7);
  }
  // waitpid não pode bloquear o escalonador enquanto o filho está parado.
  escalonador_iniciar();
  VERIFICAR(escalonador_criar_thread(esperar_filho, NULL) >= 0);
  escalonador_executar();
  VERIFICAR(WIFSTOPPED(estado));
  VERIFICAR(kill(filho, SIGCONT) == 0);
  VERIFICAR(escalonador_esperar_processo(filho, &estado, 0) == filho);
  VERIFICAR(WIFEXITED(estado) && WEXITSTATUS(estado) == 7);

  printf("teste_escalonador: ok\n");
  return 0;
}
