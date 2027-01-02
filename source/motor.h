/* Rede Fantasma - Caçador de Virus (3DS)
   Jogo original em pt-BR, EMBUTIDO no executavel, inspirado nas
   mecanicas classicas de batalha em grade 6x3 com chips (estilo
   Mega Man Battle Network, do qual o Guigo e fa) e no homebrew
   de caca a fantasmas/virus em ondas. Personagens, arte, nomes,
   musicas e textos 100% nossos - nada copiado da Capcom nem de
   outro homebrew. Framebuffer 400x240 (tela cheia do 3DS).
   O mesmo motor roda no 3DS e no teste de PC. */
#pragma once
#include <stdint.h>
#define FB_W 400
#define FB_H 240
typedef struct {
  int esq, dir, cima, baixo;   /* D-pad / Circle Pad */
  int a, b, x, y;              /* A chip, B buster, X custom, Y especial */
  int l, r;                    /* troca o chip selecionado */
  int start, select;           /* pausa / voltar */
} Entrada;
int motor_iniciar(const char *dir); /* dir: pasta do save (ou NULL) */
void motor_encerrar(void); /* HOME/fechar: guarda moedas/recorde */
void motor_frame(Entrada in);
uint32_t *motor_fb(void);
const char *motor_status(void);     /* texto da tela de baixo */
int motor_musica_pedido(void);      /* tema 0..2 ou -1 */
int motor_som_pedido(void);         /* efeito 0..9 ou -1 */
void motor_debug(char *buf, int cap);
