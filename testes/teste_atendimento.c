#include "analista/analista.h"
#include "atendimento/atendimento.h"
#include "lng/lng.h"
#include "semaforo/semaforo.h"

#include <semaphore.h>
#include <signal.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define BINARIO "./build/atendimento"
#define SAIDA "atendimento_saida.txt"

#define VERIFICAR(condicao)                                                    \
  do {                                                                         \
    if (!(condicao)) {                                                         \
      fprintf(stderr, "FALHOU %s:%d: %s\\n", __FILE__, __LINE__, #condicao);   \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

static pid_t iniciar(char *const argv[], int entrada) {
  pid_t pid = fork();
  VERIFICAR(pid >= 0);
  if (pid == 0) {
    int saida = open(SAIDA, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (saida < 0 || dup2(saida, STDOUT_FILENO) < 0) {
      perror("redirecionar stdout");
      _exit(127);
    }
    close(saida);

    if (entrada >= 0) {
      if (dup2(entrada, STDIN_FILENO) < 0) {
        perror("redirecionar stdin");
        _exit(127);
      }
      close(entrada);
    } else {
      int vazio = open("/dev/null", O_RDONLY);
      if (vazio < 0 || dup2(vazio, STDIN_FILENO) < 0) {
        perror("redirecionar stdin");
        _exit(127);
      }
      close(vazio);
    }

    execv(BINARIO, argv);
    perror("execv");
    _exit(127);
  }
  return pid;
}

static int esperar(pid_t pid) {
  int status;
  // Evita travar o teste caso o atendimento não consiga encerrar.
  for (int i = 0; i < 6000; i++) {
    if (waitpid(pid, &status, WNOHANG) == pid) {
      VERIFICAR(WIFEXITED(status));
      return WEXITSTATUS(status);
    }
    usleep(10 * 1000);
  }
  kill(pid, SIGKILL);
  waitpid(pid, NULL, 0);
  return -1;
}

static int atendidos(void) {
  FILE *arquivo = fopen(SAIDA, "r");
  VERIFICAR(arquivo != NULL);
  char linha[128];
  int satisfeito, total = 0;
  while (fgets(linha, sizeof linha, arquivo) != NULL)
    if (sscanf(linha, "Taxa de satisfação: %*f%% (%d de %d", &satisfeito,
               &total) == 2)
      break;
  fclose(arquivo);
  return total;
}

static void verificar_limpeza(void) {
  // O Atendimento deve remover seus arquivos e semáforos ao terminar.
  VERIFICAR(access(ATENDIMENTO_ARQUIVO_DEMANDA, F_OK) != 0);
  VERIFICAR(access(LNG_ARQUIVO, F_OK) != 0);
  VERIFICAR(access(ANALISTA_ARQUIVO_PID, F_OK) != 0);
  VERIFICAR(semaforo_abrir(SEMAFORO_NOME_ATEND) == SEM_FAILED);
  VERIFICAR(semaforo_abrir(SEMAFORO_NOME_BLOCK) == SEM_FAILED);
}

int main(void) {
  // Erro de entrada, execução finita e encerramento manual são os fluxos principais.
  char *invalido[] = {BINARIO, "-1", "10", NULL};
  VERIFICAR(esperar(iniciar(invalido, -1)) == 1);

  char *finito[] = {BINARIO, "25", "60000", NULL};
  VERIFICAR(esperar(iniciar(finito, -1)) == 0);
  VERIFICAR(atendidos() == 25);
  verificar_limpeza();

  int canal[2];
  VERIFICAR(pipe(canal) == 0);
  char *infinito[] = {BINARIO, "0", "500", NULL};
  pid_t pid = iniciar(infinito, canal[0]);
  close(canal[0]);
  usleep(100 * 1000);
  VERIFICAR(write(canal[1], "s", 1) == 1);
  close(canal[1]);
  VERIFICAR(esperar(pid) == 0);
  VERIFICAR(atendidos() > 0);
  verificar_limpeza();

  unlink(SAIDA);

  printf("teste_atendimento: ok\n");
  return 0;
}
