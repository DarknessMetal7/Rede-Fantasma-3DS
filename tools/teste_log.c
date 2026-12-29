/* Teste do log persistente no PC (2026-12-23): abertura,
 * tela, repetidos cortados, encerramento uma vez so,
 * sessao anterior sem encerramento, rotacao e log
 * quebrado sem fechar o jogo. Nao entra no build 3DS.
 * Uso: cc -O1 -Wall -Wextra -o /tmp/teste_log \
 *        tools/teste_log.c source/log_jogo.c */
#define _POSIX_C_SOURCE 200809L
#include "../source/log_jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas = 0;
static void conferir(int cond, const char *nome) {
  printf("%s %s\n", cond ? "OK  " : "FALHA", nome);
  if (!cond) falhas++;
}
static char *ler_tudo(const char *caminho) {
  FILE *f = fopen(caminho, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  long tam = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *buf = malloc((size_t)tam + 1);
  if (!buf) { fclose(f); return NULL; }
  size_t lido = fread(buf, 1, (size_t)tam, f);
  fclose(f);
  buf[lido] = 0;
  return buf;
}
static int contar(const char *texto, const char *trecho) {
  int n = 0;
  if (!texto) return 0;
  const char *p = texto;
  while ((p = strstr(p, trecho)) != NULL) { n++; p += strlen(trecho); }
  return n;
}
static void gravar(const char *caminho, const char *texto) {
  FILE *f = fopen(caminho, "wb");
  if (f) { fputs(texto, f); fclose(f); }
}

int main(void) {
  const char *caminho = "/tmp/rede-fantasma-teste.log";
  char caminho1[300];
  snprintf(caminho1, sizeof caminho1, "%s.1", caminho);
  remove(caminho); remove(caminho1);
  setenv("REDE_FANTASMA_LOG", caminho, 1);

  /* abertura + iniciar de novo nao duplica */
  logJogoIniciar(NULL, "teste-1");
  logJogoIniciar(NULL, "teste-1");
  conferir(!strcmp(logJogoCaminho(), caminho),
           "caminho do log respeita o ambiente (teste)");
  logJogoTela("TITULO");
  logJogoTela("TITULO"); /* repetida: ignorada */
  logJogoTela("LUTA");
  for (int i = 0; i < 10; i++)
    logJogo("ERRO", "erro_loop", "detalhe igual");
  logJogo("INFO", "detalhe_quebrado", "linha1\nlinha2\tfim");
  logJogoEncerrar("teste");
  logJogoEncerrar("teste"); /* uma vez so */
  logJogo("INFO", "depois_de_encerrar", "nao pode gravar");

  char *txt = ler_tudo(caminho);
  conferir(txt != NULL, "arquivo de log criado");
  conferir(contar(txt, "| app_iniciou |") == 1,
           "app_iniciou uma vez so (iniciar repetido nao duplica)");
  conferir(txt && strstr(txt, "versao=teste-1"),
           "app_iniciou grava a versao");
  conferir(contar(txt, "| tela |") == 2,
           "troca de tela grava, tela repetida nao");
  conferir(txt && strstr(txt, "TITULO -> LUTA"),
           "migalha de tela mostra de onde pra onde");
  conferir(contar(txt, "| erro_loop |") == 3,
           "erro repetido em loop cortado depois de 3");
  conferir(txt && strstr(txt, "linha1 linha2 fim"),
           "quebra de linha no detalhe vira espaco");
  conferir(contar(txt, "| encerramento_limpo |") == 1,
           "encerramento_limpo uma vez so");
  conferir(contar(txt, "depois_de_encerrar") == 0,
           "nada grava depois de encerrar");
  conferir(contar(txt, "sessao_anterior_sem_encerramento") == 0,
           "primeira abertura sem aviso de sessao anterior");
  free(txt);

  /* reabrir depois de encerramento limpo: sem aviso */
  logJogoIniciar(NULL, "teste-1");
  logJogoEncerrar("teste");
  txt = ler_tudo(caminho);
  conferir(contar(txt, "| app_iniciou |") == 2,
           "segunda abertura registrada");
  conferir(contar(txt, "sessao_anterior_sem_encerramento") == 0,
           "sessao anterior limpa nao gera aviso");
  free(txt);

  /* sessao anterior que fechou no meio (sem encerramento) */
  gravar(caminho,
         "2026-12-23 06:00:00 | 20261223-060000 | INFO | "
         "app_iniciou | versao=teste-1 | tela=-\n"
         "2026-12-23 06:01:00 | 20261223-060000 | INFO | "
         "tela | TITULO -> LUTA | tela=LUTA\n");
  logJogoIniciar(NULL, "teste-1");
  logJogoEncerrar("teste");
  txt = ler_tudo(caminho);
  conferir(contar(txt, "sessao_anterior_sem_encerramento") == 1,
           "sessao sem encerramento vira aviso na abertura");
  conferir(txt && strstr(txt, "tela=LUTA"),
           "aviso guarda a ultima tela da sessao que fechou");
  free(txt);

  /* rotacao: arquivo acima do teto vira .1 */
  {
    FILE *f = fopen(caminho, "wb");
    conferir(f != NULL, "prepara log grande pra rotacao");
    if (f) {
      char bloco[1024];
      memset(bloco, 'x', sizeof bloco - 1);
      bloco[sizeof bloco - 1] = '\n';
      for (int i = 0; i < 600; i++) fwrite(bloco, 1, sizeof bloco, f);
      fclose(f);
    }
  }
  remove(caminho1);
  logJogoIniciar(NULL, "teste-1");
  logJogo("INFO", "depois_da_rotacao", "ok");
  logJogoEncerrar("teste");
  FILE *velho = fopen(caminho1, "rb");
  conferir(velho != NULL, "log acima de 512 KiB gira pra .1");
  if (velho) fclose(velho);
  txt = ler_tudo(caminho);
  conferir(txt && strlen(txt) < 512 * 1024,
           "log novo recomeca abaixo do teto");
  free(txt);

  /* log quebrado (pasta inexistente) nunca fecha o jogo */
  setenv("REDE_FANTASMA_LOG", "/tmp/pasta-que-nao-existe-rf/x.log", 1);
  logJogoIniciar(NULL, "teste-1");
  logJogo("ERRO", "sem_pasta", "segue o jogo");
  logJogoTela("TITULO");
  logJogoEncerrar("teste");
  conferir(1, "log sem pasta nao quebra (processo segue)");

  remove(caminho); remove(caminho1);
  printf(falhas ? "TESTE LOG FALHOU (%d)\n" : "TESTE LOG OK\n", falhas);
  return falhas ? 1 : 0;
}
