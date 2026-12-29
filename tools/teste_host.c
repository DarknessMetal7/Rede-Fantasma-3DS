/* Teste do motor no PC: joga de verdade com entradas simuladas,
   confere estados e grava renders PPM das cenas principais. */
#include "../source/motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas = 0;
static void conferir(int cond, const char *nome) {
  printf("%s %s\n", cond ? "OK  " : "FALHA", nome);
  if (!cond) falhas++;
}
static void quadros(int n, Entrada in) {
  for (int i = 0; i < n; i++) motor_frame(in);
}
static void apertar(int campo) {
  Entrada in = {0};
  if (campo == 0) in.a = 1; else if (campo == 1) in.b = 1;
  else if (campo == 2) in.x = 1; else if (campo == 3) in.y = 1;
  else if (campo == 4) in.start = 1; else if (campo == 5) in.dir = 1;
  else if (campo == 6) in.baixo = 1; else if (campo == 7) in.cima = 1;
  else if (campo == 8) in.esq = 1;
  else if (campo == 9) in.l = 1; else if (campo == 10) in.r = 1;
  else if (campo == 11) in.select = 1;
  motor_frame(in);
  Entrada vazio = {0};
  motor_frame(vazio);
}
static void gravar_ppm(const char *caminho) {
  FILE *f = fopen(caminho, "wb");
  if (!f) { printf("FALHA gravar %s\n", caminho); falhas++; return; }
  fprintf(f, "P6\n%d %d\n255\n", FB_W, FB_H);
  uint32_t *fb = motor_fb();
  for (int i = 0; i < FB_W * FB_H; i++) {
    unsigned char rgb[3] = {(fb[i] >> 24) & 255, (fb[i] >> 16) & 255,
                            (fb[i] >> 8) & 255};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}
static int debug_campo(const char *nome) {
  char buf[512]; motor_debug(buf, sizeof buf);
  const char *p = strstr(buf, nome);
  return p ? atoi(p + strlen(nome)) : -999;
}

int main(void) {
  /* save ANTIGO (4 inteiros) tem que abrir sem quebrar:
     recorde e fase vem dele, moedas 0 e os 12 chips iniciais */
  {
    FILE *f = fopen("/tmp/rede-fantasma-save.bin", "wb");
    int dados[4] = {0x52465031, 1234, 3, 0};
    dados[3] = dados[0] ^ dados[1] ^ dados[2];
    fwrite(dados, sizeof(int), 4, f); fclose(f);
  }
  motor_iniciar("/tmp");
  conferir(debug_campo("recorde=") == 1234, "save antigo: recorde lido");
  conferir(debug_campo("moedas=") == 0, "save antigo: comeca com 0 moedas");
  conferir(debug_campo("chips=") == 12, "save antigo: 12 chips iniciais");
  remove("/tmp/rede-fantasma-save.bin");
  motor_iniciar("/tmp");
  quadros(30, (Entrada){0});
  conferir(debug_campo("estado=") == 0, "abre no titulo");
  gravar_ppm("renders/01-titulo.ppm");
  quadros(37, (Entrada){0});
  gravar_ppm("renders/07-titulo-novo.ppm");

  /* loja pelo menu: ja tem / sem dinheiro nao compra */
  apertar(6); apertar(6); apertar(6); /* desce ate LOJA DE CHIPS */
  apertar(0);
  conferir(debug_campo("estado=") == 7, "titulo -> loja de chips");
  conferir(debug_campo("chips=") == 12, "loja mostra pasta com 12 chips");
  apertar(0); /* chip 0 ja e da pasta */
  conferir(debug_campo("estado=") == 7 && debug_campo("chips=") == 12,
           "comprar chip que ja tem: nao compra");
  apertar(10); apertar(10); /* R: pagina ate o chip 12 (300 moedas) */
  conferir(debug_campo("loja_sel=") == 12, "L/R pagina na loja");
  apertar(0); /* sem moedas: nao entra na confirmacao nem compra */
  conferir(debug_campo("estado=") == 7 && debug_campo("chips=") == 12 &&
           debug_campo("moedas=") == 0, "sem dinheiro: nao compra");
  gravar_ppm("renders/27-loja.ppm");
  apertar(1); /* B volta ao titulo */
  conferir(debug_campo("estado=") == 0, "loja -> volta ao titulo");
  apertar(7); apertar(7); apertar(7); /* menu de volta ao NOVO JOGO */

  /* ajuda: desce ate COMO JOGAR, abre e volta */
  apertar(6); apertar(6); apertar(0);
  conferir(debug_campo("estado=") == 1, "titulo -> como jogar");
  quadros(10, (Entrada){0});
  gravar_ppm("renders/12-ajuda.ppm");
  apertar(1); /* B volta */
  conferir(debug_campo("estado=") == 0, "ajuda -> volta ao titulo");
  apertar(7); apertar(7); /* menu de volta ao NOVO JOGO */

  apertar(0); /* A: novo jogo -> selecao */
  conferir(debug_campo("estado=") == 2, "titulo -> selecao de personagem");
  gravar_ppm("renders/02-selecao.ppm");
  /* Darkness e o primeiro dos 6 lutadores (indice 0) */
  quadros(14, (Entrada){0});
  gravar_ppm("renders/08-selecao-darkness.ppm");
  apertar(5); /* Batuta */
  apertar(6); /* Piu (grade 3x2) */
  apertar(7); /* volta ao Batuta */
  apertar(8); /* Darkness de novo */
  conferir(debug_campo("estado=") == 2, "navega na selecao sem sair");
  apertar(0); /* confirma personagem -> luta */
  conferir(debug_campo("estado=") == 3, "selecao -> luta");
  conferir(debug_campo("hp=") > 0, "jogador com HP");
  conferir(debug_campo("pers=") == 0, "Darkness e o primeiro lutador");
  quadros(28, (Entrada){0});
  gravar_ppm("renders/09-faixa-da-fase.ppm");
  quadros(212, (Entrada){0});
  conferir(debug_campo("vivos=") > 0, "fantasmas nascem em ondas");
  gravar_ppm("renders/03-luta-fantasmas.ppm");
  quadros(23, (Entrada){0});
  gravar_ppm("renders/10-luta-detalhada.ppm");

  /* move nos paineis e atira buster (toque) */
  apertar(5); apertar(6); apertar(7); apertar(8);
  Entrada tiro = {0}; tiro.b = 1;
  quadros(3, tiro);
  quadros(30, (Entrada){0});
  /* tiro carregado: segurar B */
  quadros(70, tiro);
  quadros(40, (Entrada){0});
  conferir(debug_campo("estado=") == 3, "buster e carga sem travar");

  /* espera o Custom encher e abre a tela de chips */
  for (int i = 0; i < 900 && debug_campo("custom=") < 720; i++) {
    /* desvia para nao morrer parado: alterna linhas */
    if (i % 90 == 0) apertar(i % 180 == 0 ? 6 : 7);
    Entrada t = {0}; t.b = (i % 20 < 3);
    motor_frame(t);
  }
  conferir(debug_campo("custom=") >= 720, "Custom Gauge enche");
  apertar(2); /* X abre custom */
  conferir(debug_campo("estado=") == 4, "X abre a tela Custom");
  gravar_ppm("renders/04-custom-chips.ppm");
  /* marca chips validos e confirma */
  for (int i = 0; i < 5; i++) {
    apertar(0);
    if (i == 1) gravar_ppm("renders/11-custom-marcado.ppm");
    apertar(5);
  }
  apertar(4); /* START confirma */
  conferir(debug_campo("estado=") == 3, "START confirma chips e volta a luta");
  if (debug_campo("fila=") > 0) {
    apertar(0); /* usa chip */
    quadros(30, (Entrada){0});
    conferir(1, "chip usado com A");
  } else conferir(0, "pelo menos um chip na fila");

  /* pausa e volta */
  apertar(4);
  conferir(debug_campo("estado=") == 5, "START pausa");
  gravar_ppm("renders/05-pausa.ppm");
  quadros(9, (Entrada){0});
  gravar_ppm("renders/13-pausa-nova.ppm");
  apertar(4);
  conferir(debug_campo("estado=") == 3, "START retoma");

  /* joga um tempo longo atirando e se movendo (sem crash/softlock) */
  for (int i = 0; i < 3600; i++) {
    Entrada in = {0};
    in.b = (i % 16 < 2);
    if (i % 70 == 0) in.baixo = 1;
    if (i % 70 == 35) in.cima = 1;
    if (i % 200 == 0) in.a = 1;
    if (i % 500 == 0) in.y = 1;
    motor_frame(in);
    if (i == 1500) gravar_ppm("renders/14-virus-e-efeitos.ppm");
    if (debug_campo("estado=") == 4) { /* custom abriu sozinho? nao deve */
      conferir(0, "custom nao abre sozinho");
      apertar(4);
    }
    if (debug_campo("estado=") == 6) break; /* morreu: fim valido */
  }
  int estado_final = debug_campo("estado=");
  conferir(estado_final == 3 || estado_final == 6,
           "sessao longa termina em luta ou fim, sem travar");
  conferir(debug_campo("pontos=") > 0, "derrotou inimigos na sessao");
  conferir(debug_campo("moedas=") > 0,
           "ganhou Moedas de Dados derrotando inimigos");
  gravar_ppm("renders/06-sessao-longa.ppm");

  /* compra de verdade: save novo com 20000 moedas, compra os
     chips 12..23 na loja (confirmacao A + A) e usa um chip novo */
  {
    FILE *f = fopen("/tmp/rede-fantasma-save.bin", "wb");
    int dados[8];
    dados[0] = 0x52465031; dados[1] = 0; dados[2] = 1;
    dados[3] = dados[0] ^ dados[1] ^ dados[2];
    dados[4] = 20000; dados[5] = 0xFFF; dados[6] = 0;
    dados[7] = dados[0] ^ dados[4] ^ dados[5] ^ dados[6] ^ 0x4C4F4A41;
    fwrite(dados, sizeof(int), 8, f); fclose(f);
  }
  motor_iniciar("/tmp");
  conferir(debug_campo("moedas=") == 20000, "save novo: moedas lidas");
  quadros(5, (Entrada){0});
  apertar(6); apertar(6); apertar(6); apertar(0); /* loja */
  conferir(debug_campo("estado=") == 7, "loja de novo p/ comprar");
  conferir(debug_campo("loja_sel=") == 12, "cursor continua no chip 12");
  for (int i = 0; i < 12; i++) {
    apertar(0); /* abre confirmacao */
    if (i == 0) gravar_ppm("renders/28-loja-confirmacao.ppm");
    apertar(0); /* confirma a compra */
    apertar(6); /* proximo chip */
  }
  conferir(debug_campo("chips=") == 24, "comprou 12 chips novos (24 na pasta)");
  conferir(debug_campo("moedas=") < 20000, "saldo caiu com as compras");
  apertar(1); /* volta ao titulo */
  apertar(7); apertar(7); apertar(7); /* NOVO JOGO */
  apertar(0); /* selecao */
  apertar(0); /* luta */
  conferir(debug_campo("estado=") == 3, "nova luta apos comprar chips");
  for (int i = 0; i < 1200 && debug_campo("custom=") < 720; i++) {
    if (i % 90 == 0) apertar(i % 180 == 0 ? 6 : 7);
    Entrada t = {0}; t.b = (i % 20 < 3);
    motor_frame(t);
    if (debug_campo("estado=") != 3) break;
  }
  conferir(debug_campo("custom=") >= 720, "barra de chips enche de novo");
  apertar(2); /* X: tela de chips */
  conferir(debug_campo("estado=") == 4, "tela de chips com pasta nova");
  gravar_ppm("renders/29-custom-chips-novos.ppm");
  {
    int pos = -1;
    const char *nomes[5] = {"mao0=", "mao1=", "mao2=", "mao3=", "mao4="};
    for (int i = 0; i < 5; i++)
      if (debug_campo(nomes[i]) >= 12) { pos = i; break; }
    conferir(pos >= 0, "chip comprado aparece na Tela de Chips");
    for (int i = 0; i < pos; i++) apertar(5);
    apertar(0); /* marca o chip novo */
    apertar(4); /* START confirma */
    conferir(debug_campo("fila=") > 0 && debug_campo("fila0=") >= 12,
             "chip novo entra na fila");
    apertar(0); /* A usa o chip novo */
    quadros(60, (Entrada){0});
    conferir(debug_campo("estado=") == 3, "chip novo usado sem travar");
  }
  char buf[512]; motor_debug(buf, sizeof buf);
  printf("debug: %s\n", buf);
  printf(falhas ? "TESTE HOST: %d FALHAS\n" : "TESTE HOST OK\n", falhas);
  return falhas ? 1 : 0;
}
