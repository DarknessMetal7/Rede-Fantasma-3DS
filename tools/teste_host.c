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
  char buf[256]; motor_debug(buf, sizeof buf);
  const char *p = strstr(buf, nome);
  return p ? atoi(p + strlen(nome)) : -999;
}

int main(void) {
  motor_iniciar("/tmp");
  quadros(30, (Entrada){0});
  conferir(debug_campo("estado=") == 0, "abre no titulo");
  gravar_ppm("renders/01-titulo.ppm");
  quadros(37, (Entrada){0});
  gravar_ppm("renders/07-titulo-novo.ppm");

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
  apertar(5); /* Darkness (indice 1) */
  quadros(14, (Entrada){0});
  gravar_ppm("renders/08-selecao-darkness.ppm");
  apertar(5);
  apertar(8);
  conferir(debug_campo("estado=") == 2, "navega na selecao sem sair");
  apertar(0); /* confirma personagem -> luta */
  conferir(debug_campo("estado=") == 3, "selecao -> luta");
  conferir(debug_campo("hp=") > 0, "jogador com HP");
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
  gravar_ppm("renders/06-sessao-longa.ppm");
  char buf[256]; motor_debug(buf, sizeof buf);
  printf("debug: %s\n", buf);
  printf(falhas ? "TESTE HOST: %d FALHAS\n" : "TESTE HOST OK\n", falhas);
  return falhas ? 1 : 0;
}
