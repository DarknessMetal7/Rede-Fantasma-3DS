/* Rede Fantasma - Caca-Virus: motor original em pt-BR.
   Batalha em grade 6x3 fiel ao estilo Battle Network: paineis
   azuis/vermelhos, mover painel a painel, buster com carga,
   medidor de chips com tela de selecao e codigos, roubo de area, paineis
   rachados/buraco/lava, chips que surgem na arena, ondas de
   fantasmas e depois virus (como no homebrew de caca-fantasmas),
   modo infinito e pontuacao. 7 personagens jogaveis originais.
   Arte, nomes, musicas e textos 100% nossos. */
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static uint32_t fb[FB_W * FB_H];
static int abalo_x, abalo_y, abalo_ativo; /* tremor de impacto (so visual) */
#define COR(r, g, b) (((uint32_t)((r) & 255) << 24) | \
                      ((uint32_t)((g) & 255) << 16) | \
                      ((uint32_t)((b) & 255) << 8) | 255u)
static void px(int x, int y, uint32_t c) {
  if (abalo_ativo) { x += abalo_x; y += abalo_y; }
  if (x >= 0 && x < FB_W && y >= 0 && y < FB_H) fb[y * FB_W + x] = c;
}
static void ret(int x, int y, int w, int h, uint32_t c) {
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, c);
}
static void ret_alpha(int x, int y, int w, int h, uint32_t c, int a) {
  if (abalo_ativo) { x += abalo_x; y += abalo_y; }
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) {
    if (i < 0 || i >= FB_W || j < 0 || j >= FB_H) continue;
    uint32_t d = fb[j * FB_W + i];
    int r = (int)((c >> 24) & 255), g = (int)((c >> 16) & 255), b = (int)((c >> 8) & 255);
    int dr = (int)((d >> 24) & 255), dg = (int)((d >> 16) & 255), db = (int)((d >> 8) & 255);
    fb[j * FB_W + i] = COR(dr + (r - dr) * a / 255, dg + (g - dg) * a / 255,
                           db + (b - db) * a / 255);
  }
}
static void circ(int cx, int cy, int r, uint32_t c) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
    if (i * i + j * j <= r * r) px(cx + i, cy + j, c);
}
static void linha(int x0, int y0, int x1, int y1, uint32_t c) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1,
      sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    px(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}
static void linha_grossa(int x0, int y0, int x1, int y1, uint32_t c) {
  linha(x0, y0, x1, y1, c); linha(x0, y0 + 1, x1, y1 + 1, c);
  linha(x0 + 1, y0, x1 + 1, y1, c);
}

/* ---------- ajudantes de arte detalhada (tudo por codigo) ---------- */
static uint32_t clarear(uint32_t c, int q) {
  int r = (int)((c >> 24) & 255) + q, g = (int)((c >> 16) & 255) + q,
      b = (int)((c >> 8) & 255) + q;
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  return COR(r, g, b);
}
static uint32_t escurecer(uint32_t c, int q) {
  int r = (int)((c >> 24) & 255) - q, g = (int)((c >> 16) & 255) - q,
      b = (int)((c >> 8) & 255) - q;
  if (r < 0) r = 0;
  if (g < 0) g = 0;
  if (b < 0) b = 0;
  return COR(r, g, b);
}
static void ret_grad(int x, int y, int w, int h, uint32_t topo, uint32_t base) {
  int r1 = (topo >> 24) & 255, g1 = (topo >> 16) & 255, b1 = (topo >> 8) & 255;
  int r2 = (base >> 24) & 255, g2 = (base >> 16) & 255, b2 = (base >> 8) & 255;
  for (int j = 0; j < h; j++) {
    int t = h > 1 ? j * 255 / (h - 1) : 0;
    ret(x, y + j, w, 1, COR(r1 + (r2 - r1) * t / 255,
                            g1 + (g2 - g1) * t / 255,
                            b1 + (b2 - b1) * t / 255));
  }
}
static void moldura(int x, int y, int w, int h, uint32_t c) {
  ret(x, y, w, 1, c); ret(x, y + h - 1, w, 1, c);
  ret(x, y, 1, h, c); ret(x + w - 1, y, 1, h, c);
}
static void cantos(int x, int y, int w, int h, int tam, uint32_t c) {
  ret(x, y, tam, 2, c); ret(x, y, 2, tam, c);
  ret(x + w - tam, y, tam, 2, c); ret(x + w - 2, y, 2, tam, c);
  ret(x, y + h - 2, tam, 2, c); ret(x, y + h - tam, 2, tam, c);
  ret(x + w - tam, y + h - 2, tam, 2, c); ret(x + w - 2, y + h - tam, 2, tam, c);
}
static void circ_contorno(int cx, int cy, int r, uint32_t c) {
  for (int a = 0; a < 360; a += 3) {
    float rad = a * 3.14159f / 180.0f;
    px(cx + (int)(cosf(rad) * r), cy + (int)(sinf(rad) * r), c);
    px(cx + (int)(cosf(rad) * (r - 1)), cy + (int)(sinf(rad) * (r - 1)), c);
  }
}
static void elipse(int cx, int cy, int rx, int ry, uint32_t c) {
  for (int j = -ry; j <= ry; j++) for (int i = -rx; i <= rx; i++)
    if (i * i * ry * ry + j * j * rx * rx <= rx * rx * ry * ry)
      px(cx + i, cy + j, c);
}
static void triangulo(int x0, int y0, int x1, int y1, int x2, int y2,
                      uint32_t c) {
  int ymin = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
  int ymax = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
  for (int y = ymin; y <= ymax; y++) {
    int xs[3], n = 0;
    const int vx[3] = {x0, x1, x2}, vy[3] = {y0, y1, y2};
    for (int e = 0; e < 3; e++) {
      int f = (e + 1) % 3;
      if ((vy[e] <= y && vy[f] > y) || (vy[f] <= y && vy[e] > y))
        xs[n++] = vx[e] + (y - vy[e]) * (vx[f] - vx[e]) / (vy[f] - vy[e]);
    }
    if (n >= 2) {
      int a = xs[0] < xs[1] ? xs[0] : xs[1];
      int b = xs[0] < xs[1] ? xs[1] : xs[0];
      ret(a, y, b - a + 1, 1, c);
    }
  }
}
static void losango(int cx, int cy, int r, uint32_t c) {
  for (int j = -r; j <= r; j++) {
    int w = r - abs(j);
    ret(cx - w, cy + j, w * 2 + 1, 1, c);
  }
}
static void estrela4(int cx, int cy, int r, uint32_t c) {
  for (int i = -r; i <= r; i++) {
    int w = (r - abs(i)) / 3;
    ret(cx + i, cy - w, 1, w * 2 + 1, c);
    ret(cx - w, cy + i, w * 2 + 1, 1, c);
  }
}

/* ---------- fonte pixel 5x7 (maiusculas, acentos por cima) ---------- */
static const uint8_t FONTE[][7] = {
 /* A */ {14,17,17,31,17,17,17}, /* B */ {30,17,17,30,17,17,30},
 /* C */ {14,17,16,16,16,17,14}, /* D */ {30,17,17,17,17,17,30},
 /* E */ {31,16,16,30,16,16,31}, /* F */ {31,16,16,30,16,16,16},
 /* G */ {14,17,16,23,17,17,15}, /* H */ {17,17,17,31,17,17,17},
 /* I */ {14,4,4,4,4,4,14},      /* J */ {7,2,2,2,2,18,12},
 /* K */ {17,18,20,24,20,18,17}, /* L */ {16,16,16,16,16,16,31},
 /* M */ {17,27,21,21,17,17,17}, /* N */ {17,25,21,19,17,17,17},
 /* O */ {14,17,17,17,17,17,14}, /* P */ {30,17,17,30,16,16,16},
 /* Q */ {14,17,17,17,21,18,13}, /* R */ {30,17,17,30,20,18,17},
 /* S */ {15,16,16,14,1,1,30},   /* T */ {31,4,4,4,4,4,4},
 /* U */ {17,17,17,17,17,17,14}, /* V */ {17,17,17,17,17,10,4},
 /* W */ {17,17,17,21,21,27,17}, /* X */ {17,10,4,4,4,10,17},
 /* Y */ {17,10,4,4,4,4,4},      /* Z */ {31,1,2,4,8,16,31},
 /* 0 */ {14,17,19,21,25,17,14}, /* 1 */ {4,12,4,4,4,4,14},
 /* 2 */ {14,17,1,2,4,8,31},     /* 3 */ {31,2,4,2,1,17,14},
 /* 4 */ {2,6,10,18,31,2,2},     /* 5 */ {31,16,30,1,1,17,14},
 /* 6 */ {6,8,16,30,17,17,14},   /* 7 */ {31,1,2,4,8,8,8},
 /* 8 */ {14,17,17,14,17,17,14}, /* 9 */ {14,17,17,15,1,2,12},
};
static int largura_texto(const char *s, int esc) {
  int n = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++)
    if ((*p & 0xC0) != 0x80) n++;
  return n * 6 * esc - esc;
}
static void texto(int x, int y, int esc, uint32_t c, const char *s) {
  int cx = x;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    int ch = *p, acento = 0;
    if (ch == 0xC3 && p[1]) { /* UTF-8: letras acentuadas do pt-BR */
      int b = p[1]; p++;
      if (b >= 0x80 && b <= 0x84) { ch = 'A'; acento = b == 0x83 ? 3 : b == 0x82 ? 2 : 1; }
      else if (b >= 0x88 && b <= 0x8B) { ch = 'E'; acento = b == 0x8A ? 2 : 1; }
      else if (b >= 0x8C && b <= 0x8F) { ch = 'I'; acento = 1; }
      else if (b >= 0x92 && b <= 0x96) { ch = 'O'; acento = b == 0x95 ? 3 : b == 0x94 ? 2 : 1; }
      else if (b >= 0x99 && b <= 0x9C) { ch = 'U'; acento = 1; }
      else if (b == 0x87) { ch = 'C'; acento = 4; }
      else if (b >= 0xA0 && b <= 0xA4) { ch = 'A'; acento = b == 0xA3 ? 3 : b == 0xA2 ? 2 : 1; }
      else if (b >= 0xA8 && b <= 0xAB) { ch = 'E'; acento = b == 0xAA ? 2 : 1; }
      else if (b >= 0xAC && b <= 0xAF) { ch = 'I'; acento = 1; }
      else if (b >= 0xB2 && b <= 0xB6) { ch = 'O'; acento = b == 0xB5 ? 3 : b == 0xB4 ? 2 : 1; }
      else if (b >= 0xB9 && b <= 0xBC) { ch = 'U'; acento = 1; }
      else if (b == 0xA7) { ch = 'C'; acento = 4; }
      else ch = '?';
    }
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    const uint8_t *g = NULL;
    if (ch >= 'A' && ch <= 'Z') g = FONTE[ch - 'A'];
    else if (ch >= '0' && ch <= '9') g = FONTE[26 + ch - '0'];
    if (g) {
      for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
        if (g[j] & (16 >> i)) ret(cx + i * esc, y + j * esc, esc, esc, c);
      if (acento == 1) ret(cx + 3 * esc, y - 2 * esc, esc, esc, c);
      if (acento == 2) { ret(cx + esc, y - 2 * esc, esc, esc, c);
                         ret(cx + 3 * esc, y - 2 * esc, esc, esc, c); }
      if (acento == 3) ret(cx + esc, y - 2 * esc, 3 * esc, esc, c);
      if (acento == 4) ret(cx + 2 * esc, y + 7 * esc, esc, esc, c);
    } else if (ch == '!') ret(cx + 2 * esc, y, esc, 5 * esc, c),
                           ret(cx + 2 * esc, y + 6 * esc, esc, esc, c);
    else if (ch == '?') { ret(cx + esc, y, 3 * esc, esc, c);
      ret(cx + 3 * esc, y + esc, esc, 2 * esc, c);
      ret(cx + 2 * esc, y + 3 * esc, esc, 2 * esc, c);
      ret(cx + 2 * esc, y + 6 * esc, esc, esc, c); }
    else if (ch == '-') ret(cx + esc, y + 3 * esc, 3 * esc, esc, c);
    else if (ch == '+') { ret(cx + 2 * esc, y + esc, esc, 5 * esc, c);
                          ret(cx, y + 3 * esc, 5 * esc, esc, c); }
    else if (ch == '/') for (int j = 0; j < 7; j++)
      ret(cx + (6 - j) * esc * 2 / 3, y + j * esc, esc, esc, c);
    else if (ch == ':') { ret(cx + 2 * esc, y + esc, esc, esc, c);
                          ret(cx + 2 * esc, y + 5 * esc, esc, esc, c); }
    else if (ch == '.') ret(cx + 2 * esc, y + 6 * esc, esc, esc, c);
    else if (ch == ',') { ret(cx + 2 * esc, y + 5 * esc, esc, esc, c);
                           ret(cx + esc, y + 6 * esc, esc, esc, c); }
    else if (ch == '(') { ret(cx + 3 * esc, y, esc, esc, c);
      ret(cx + 2 * esc, y + esc, esc, 5 * esc, c);
      ret(cx + 3 * esc, y + 6 * esc, esc, esc, c); }
    else if (ch == ')') { ret(cx + esc, y, esc, esc, c);
      ret(cx + 2 * esc, y + esc, esc, 5 * esc, c);
      ret(cx + esc, y + 6 * esc, esc, esc, c); }
    else if (ch == '*') { linha(cx, y, cx + 4 * esc, y + 6 * esc, c);
      linha(cx + 4 * esc, y, cx, y + 6 * esc, c);
      ret(cx + 2 * esc, y, esc, 7 * esc, c); }
    else if (ch == '>') { linha(cx, y, cx + 4 * esc, y + 3 * esc, c);
                          linha(cx + 4 * esc, y + 3 * esc, cx, y + 6 * esc, c); }
    else if (ch == '<') { linha(cx + 4 * esc, y, cx, y + 3 * esc, c);
                          linha(cx, y + 3 * esc, cx + 4 * esc, y + 6 * esc, c); }
    cx += 6 * esc;
  }
}
static void texto_c(int y, int esc, uint32_t c, const char *s) {
  texto((FB_W - largura_texto(s, esc)) / 2, y, esc, c, s);
}
static void texto_contorno(int x, int y, int esc, uint32_t c, uint32_t cont,
                           const char *s) {
  for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
    if (dx || dy) texto(x + dx * esc, y + dy * esc, esc, cont, s);
  texto(x, y, esc, c, s);
}
static void texto_c_contorno(int y, int esc, uint32_t c, uint32_t cont,
                             const char *s) {
  texto_contorno((FB_W - largura_texto(s, esc)) / 2, y, esc, c, cont, s);
}

/* ---------- dados do jogo ---------- */
enum { T_TITULO, T_AJUDA, T_SELECAO, T_LUTA, T_CUSTOM, T_PAUSA, T_FIM };
enum { P_NORMAL, P_RACHADO, P_BURACO, P_LAVA, P_GELO };
enum { E_FANTASMA, E_SOMBRA, E_CAPACETE, E_CANHAO, E_ESPADA, E_BOMBA,
       E_CURANDEIRO, E_REI };

typedef struct {
  const char *nome, *titulo, *especial;
  int hp, velocidade, buster, carga_dano, carga_tempo;
  uint32_t cor, cor2, pele, cabelo;
  int visual; /* 0 ceifador 1 darkness 2 batuta 3 nuscas 4 piu 5 mushi 6 alex */
} Personagem;
static const Personagem PERSONAGENS[7] = {
 {"CEIFADOR", "CAÇA-FANTASMAS", "RAIO DELEÇÃO", 500, 9, 6, 60, 55,
  COR(70, 60, 120), COR(180, 220, 255), COR(235, 220, 200), COR(40, 35, 70), 0},
 {"DARKNESS", "GARRAS DAS TREVAS", "GARRAS SOMBRIA", 450, 7, 5, 55, 45,
  COR(60, 30, 110), COR(160, 60, 220), COR(240, 205, 180), COR(90, 40, 160), 1},
 {"BATUTA", "PUNHO SÍSMICO", "ONDA SÍSMICA", 650, 12, 8, 80, 70,
  COR(35, 35, 40), COR(220, 90, 40), COR(235, 195, 165), COR(30, 25, 25), 2},
 {"NUSCAS", "CURTO-CIRCUITO", "APAGÃO TOTAL", 420, 6, 5, 45, 35,
  COR(40, 110, 60), COR(120, 230, 140), COR(240, 210, 185), COR(45, 35, 30), 3},
 {"PIU", "RITMO DA REDE", "NOTAS GUIADAS", 430, 7, 5, 50, 45,
  COR(35, 80, 200), COR(255, 210, 60), COR(240, 205, 180), COR(30, 25, 25), 4},
 {"MUSHI", "JUDÔ DIGITAL", "ARREMESSO FATAL", 580, 10, 7, 70, 60,
  COR(190, 40, 45), COR(255, 150, 90), COR(235, 195, 165), COR(60, 55, 55), 5},
 {"ALEX", "SOMBRA VELOZ", "ATAQUE PELAS COSTAS", 440, 6, 6, 50, 40,
  COR(25, 25, 35), COR(70, 160, 255), COR(240, 205, 180), COR(20, 20, 25), 6},
};

typedef struct { const char *nome; int dano; } ChipDef;
static const ChipDef CHIPS[12] = {
 {"CANHÃO", 40}, {"ESPADA LARGA", 80}, {"ESPADA LONGA", 80},
 {"BOMBA", 60}, {"RECUPERA", 0}, {"TROVÃO", 50}, {"FOGO", 70},
 {"GELO", 60}, {"ÁREA", 0}, {"ESCUDO", 0}, {"MÍSSIL", 50},
 {"QUEBRA", 90},
};

typedef struct {
  int ativo, tipo, col, lin, hp, hp_max, timer, estado, flash, congela;
  float x, y; /* posicao suave em pixels */
} Inimigo;
typedef struct {
  int ativo, dono, col, lin, dano, tipo; float x, y, vx, vy;
  int alvo; /* indice do inimigo (missil/nota) */
} Tiro;
typedef struct { int ativo; float x, y, vx, vy; int vida; uint32_t cor; } Particula;
typedef struct { int ativo, col, lin, chip; } Item; /* chip -1 = bugfrag */
typedef struct { int ativo, valor, vida; float x, y; uint32_t cor; } Numero;
enum { EF_ANEL, EF_CORTE, EF_RAIO, EF_CRUZ, EF_FLASH };
typedef struct { int ativo, tipo, vida, max; float x, y; uint32_t cor; } Efeito;

static int estado, quadro;
static Entrada ant;
static unsigned rng_estado = 22222;
static unsigned rnd(void) {
  rng_estado = rng_estado * 1664525u + 1013904223u;
  return (rng_estado >> 16) & 0x7FFF;
}
static int rnd_n(int n) { return n > 0 ? (int)(rnd() % (unsigned)n) : 0; }

static int menu_sel, modo_infinito, pers_sel;
static int fase, pontuacao, recorde, fase_liberada;
static int jogador, j_col, j_lin, j_hp, j_hp_max, j_flash, j_invuln;
static float j_x, j_y;
static int mover_cd, tiro_cd, carregando, carga, especial_medidor;
static int paineis[6][3], painel_timer[6][3], area_extra, area_timer;
static Inimigo inimigos[8];
static Tiro tiros[32];
static Particula particulas[96];
static Numero numeros[24];
static Efeito efeitos[24];
static int j_ataque, j_movendo, tremor, faixa_timer;
static char faixa_txt[48];
static Item itens[6];
static int cota_fantasmas, cota_virus, abatidos_f, abatidos_v, etapa; /* 0 fantasmas 1 virus */
static int spawn_timer, custom_medidor, escudo_timer, fim_timer, vitoria;
static int fila_chips[5], fila_n;            /* chips prontos p/ usar (A) */
static int mao_chip[5], mao_codigo[5], mao_sel[5], mao_cursor;
static int aviso_timer; static char aviso[48];
static char status_txt[256];
static char dir_save[256];
static int musica_pedida = -1, som_fila[16], som_n;
static void som(int id) { if (som_n < 16) som_fila[som_n++] = id; }
static void avisar(const char *s) {
  snprintf(aviso, sizeof aviso, "%s", s); aviso_timer = 110;
}

/* ---------- geometria da grade 6x3 ---------- */
static int painel_x(int col) { return 50 + col * 50; }
static int painel_y(int lin) { return 104 + lin * 40; }
static int centro_x(int col) { return painel_x(col) + 25; }
static int centro_y(int lin) { return painel_y(lin) + 30; } /* pes */
static int limite_col_jogador(void) { return area_extra ? 3 : 2; }

static void explodir(float x, float y, uint32_t c, int n) {
  for (int i = 0; i < 96 && n > 0; i++) if (!particulas[i].ativo) {
    particulas[i].ativo = 1; particulas[i].x = x; particulas[i].y = y;
    particulas[i].vx = (rnd_n(41) - 20) / 10.0f;
    particulas[i].vy = (rnd_n(41) - 26) / 10.0f;
    particulas[i].vida = 18 + rnd_n(18); particulas[i].cor = c; n--;
  }
}

static void numero_flutuante(float x, float y, int valor, uint32_t cor) {
  for (int i = 0; i < 24; i++) if (!numeros[i].ativo) {
    numeros[i].ativo = 1; numeros[i].valor = valor;
    numeros[i].x = x + (rnd_n(13) - 6); numeros[i].y = y;
    numeros[i].vida = 46; numeros[i].cor = cor;
    return;
  }
}
static void efeito(int tipo, float x, float y, uint32_t cor, int vida) {
  for (int i = 0; i < 24; i++) if (!efeitos[i].ativo) {
    efeitos[i].ativo = 1; efeitos[i].tipo = tipo;
    efeitos[i].x = x; efeitos[i].y = y; efeitos[i].cor = cor;
    efeitos[i].vida = efeitos[i].max = vida;
    return;
  }
}
static void mostrar_faixa(const char *txt) {
  snprintf(faixa_txt, sizeof faixa_txt, "%s", txt);
  faixa_timer = 85;
}

/* ---------- save: recorde + fase liberada ---------- */
static void caminho_save(char *buf, int cap) {
  if (dir_save[0]) snprintf(buf, cap, "%s/rede-fantasma-save.bin", dir_save);
  else snprintf(buf, cap, "sdmc:/rede-fantasma-save.bin");
}
static void salvar(void) {
  char caminho[320]; caminho_save(caminho, sizeof caminho);
  FILE *f = fopen(caminho, "wb");
  if (!f) return;
  int dados[4] = {0x52465031, recorde, fase_liberada, 0};
  dados[3] = dados[0] ^ dados[1] ^ dados[2];
  fwrite(dados, sizeof(int), 4, f); fclose(f);
}
static void carregar(void) {
  recorde = 0; fase_liberada = 1;
  char caminho[320]; caminho_save(caminho, sizeof caminho);
  FILE *f = fopen(caminho, "rb");
  if (!f) return;
  int dados[4] = {0, 0, 0, 0};
  size_t lidos = fread(dados, sizeof(int), 4, f); fclose(f);
  if (lidos == 4 && dados[0] == 0x52465031 &&
      dados[3] == (dados[0] ^ dados[1] ^ dados[2]) &&
      dados[1] >= 0 && dados[1] < 10000000 &&
      dados[2] >= 1 && dados[2] <= 5) {
    recorde = dados[1]; fase_liberada = dados[2];
  }
}

/* ---------- batalha ---------- */
static int inimigos_vivos(void) {
  int n = 0; for (int i = 0; i < 8; i++) if (inimigos[i].ativo) n++;
  return n;
}
static void iniciar_fase(int f) {
  fase = f; etapa = 0; abatidos_f = 0; abatidos_v = 0;
  cota_fantasmas = modo_infinito ? 9999 : 8 + f * 4;
  cota_virus = modo_infinito ? 9999 : 5 + f * 3;
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
  }
  /* perigos da fase, como nos paineis especiais do Battle Network */
  if (f >= 2) paineis[4][1] = P_LAVA;
  if (f >= 3) { paineis[1][0] = P_RACHADO; paineis[5][2] = P_LAVA; }
  if (f >= 4) { paineis[2][2] = P_GELO; paineis[3][0] = P_RACHADO; }
  if (f >= 5) { paineis[0][1] = P_RACHADO; paineis[4][0] = P_LAVA; }
  memset(inimigos, 0, sizeof inimigos);
  memset(tiros, 0, sizeof tiros);
  memset(itens, 0, sizeof itens);
  area_extra = 0; area_timer = 0; escudo_timer = 0;
  custom_medidor = 0; spawn_timer = 40;
  j_col = 1; j_lin = 1;
  j_x = centro_x(j_col); j_y = centro_y(j_lin);
  char buf[48];
  snprintf(buf, sizeof buf, "FASE %d - CACE %d FANTASMAS!", f, cota_fantasmas);
  if (modo_infinito) snprintf(buf, sizeof buf, "MODO INFINITO - SOBREVIVA!");
  avisar(buf);
  if (modo_infinito) mostrar_faixa("MODO INFINITO!");
  else { char fb2[48]; snprintf(fb2, sizeof fb2, "FASE %d", f);
         mostrar_faixa(fb2); }
  memset(numeros, 0, sizeof numeros);
  memset(efeitos, 0, sizeof efeitos);
  j_ataque = 0; j_movendo = 0; tremor = 0;
  musica_pedida = (f >= 5 && !modo_infinito) ? 2 : 1;
}
static void iniciar_jogo(void) {
  jogador = pers_sel;
  j_hp_max = PERSONAGENS[jogador].hp; j_hp = j_hp_max;
  pontuacao = 0; especial_medidor = 0; fila_n = 0;
  j_flash = 0; j_invuln = 0; carregando = 0; carga = 0;
  iniciar_fase(1);
  estado = T_LUTA;
}
static void nascer_inimigo(void) {
  int slot = -1;
  for (int i = 0; i < 8; i++) if (!inimigos[i].ativo) { slot = i; break; }
  if (slot < 0) return;
  int tipo;
  if (etapa == 0) {
    tipo = (fase >= 2 && rnd_n(4) == 0) ? E_SOMBRA : E_FANTASMA;
  } else if (!modo_infinito && fase >= 5 && abatidos_v == cota_virus - 1 &&
             !inimigos_vivos()) {
    tipo = E_REI;
  } else {
    static const int tipos[6] = {E_CAPACETE, E_CANHAO, E_ESPADA,
                                 E_BOMBA, E_CURANDEIRO, E_FANTASMA};
    int maximo = fase + 2; if (maximo > 6) maximo = 6;
    if (modo_infinito) maximo = 6;
    tipo = tipos[rnd_n(maximo)];
  }
  int col = 3 + rnd_n(3), lin = rnd_n(3);
  for (int t = 0; t < 12; t++) {
    int ocupado = 0;
    for (int i = 0; i < 8; i++)
      if (inimigos[i].ativo && inimigos[i].col == col && inimigos[i].lin == lin)
        ocupado = 1;
    if (!ocupado && paineis[col][lin] != P_BURACO) break;
    col = 3 + rnd_n(3); lin = rnd_n(3);
  }
  Inimigo *e = &inimigos[slot];
  memset(e, 0, sizeof *e);
  e->ativo = 1; e->tipo = tipo; e->col = col; e->lin = lin;
  e->x = centro_x(col); e->y = centro_y(lin);
  int base = tipo == E_FANTASMA ? 40 : tipo == E_SOMBRA ? 60 :
             tipo == E_CAPACETE ? 90 : tipo == E_CANHAO ? 80 :
             tipo == E_ESPADA ? 100 : tipo == E_BOMBA ? 70 :
             tipo == E_CURANDEIRO ? 80 : 900;
  e->hp_max = e->hp = base + (fase - 1) * 15 +
                      (modo_infinito ? pontuacao / 4000 * 10 : 0);
  e->timer = 50 + rnd_n(70);
  explodir(e->x, e->y - 16, COR(170, 220, 255), 8);
}
static void dano_inimigo(int i, int dano, int corpo_a_corpo) {
  Inimigo *e = &inimigos[i];
  if (!e->ativo || dano <= 0) return;
  if (e->tipo == E_SOMBRA && !corpo_a_corpo) { /* sombra: so lamina */
    avisar("SOMBRA: SÓ ESPADA/GARRA/FOICE!"); som(8); return;
  }
  if (e->tipo == E_CAPACETE && e->estado == 0) { som(8); return; }
  e->hp -= dano; e->flash = 6;
  especial_medidor += 4; if (especial_medidor > 100) especial_medidor = 100;
  numero_flutuante(e->x, e->y - 52, dano,
                   dano >= 80 ? COR(255, 190, 60) : COR(255, 255, 255));
  efeito(EF_ANEL, e->x, e->y - 20, COR(255, 230, 140), 12);
  if (dano >= 80 && tremor < 5) tremor = 5;
  explodir(e->x, e->y - 18, COR(255, 220, 90), 5);
  som(2);
  if (e->hp <= 0) {
    e->ativo = 0;
    int pontos = e->tipo == E_REI ? 5000 : e->tipo == E_SOMBRA ? 300 :
                 e->tipo >= E_CAPACETE ? 200 : 100;
    pontuacao += pontos;
    if (etapa == 0 && (e->tipo == E_FANTASMA || e->tipo == E_SOMBRA)) abatidos_f++;
    else abatidos_v++;
    explodir(e->x, e->y - 16, COR(190, 240, 255), 22);
    efeito(EF_FLASH, e->x, e->y - 18, COR(200, 245, 255), 14);
    efeito(EF_ANEL, e->x, e->y - 18, COR(160, 235, 255), 18);
    if (tremor < 4) tremor = 4;
    som(3);
    /* drops: chip ou bugfrag, como no caca-fantasmas */
    int sorte = rnd_n(10);
    if (sorte < 3) {
      for (int k = 0; k < 6; k++) if (!itens[k].ativo) {
        itens[k].ativo = 1; itens[k].col = rnd_n(limite_col_jogador() + 1);
        itens[k].lin = rnd_n(3);
        itens[k].chip = sorte == 0 ? -1 : rnd_n(12);
        break;
      }
    }
  }
}
static void dano_jogador(int dano) {
  if (j_invuln > 0 || escudo_timer > 0 || estado != T_LUTA) return;
  j_hp -= dano; j_flash = 8; j_invuln = 45; carregando = 0; carga = 0;
  numero_flutuante(j_x, j_y - 56, dano, COR(255, 110, 110));
  if (tremor < 6) tremor = 6;
  explodir(j_x, j_y - 18, COR(255, 90, 90), 8);
  som(4);
  if (j_hp <= 0) {
    j_hp = 0; vitoria = 0; fim_timer = 0; estado = T_FIM;
    if (pontuacao > recorde) { recorde = pontuacao; salvar(); }
    musica_pedida = 0;
  }
}
static void atirar(int dono, int col, int lin, int dano, int tipo, int alvo) {
  for (int i = 0; i < 32; i++) if (!tiros[i].ativo) {
    Tiro *t = &tiros[i]; memset(t, 0, sizeof *t);
    t->ativo = 1; t->dono = dono; t->col = col; t->lin = lin;
    t->dano = dano; t->tipo = tipo; t->alvo = alvo;
    t->x = centro_x(col) + (dono == 0 ? 16 : -16);
    t->y = centro_y(lin) - 22;
    t->vx = dono == 0 ? 5.2f : -4.2f;
    if (tipo == 3) t->vx = dono == 0 ? 8.0f : -6.0f;      /* canhao */
    if (tipo == 4) { t->vx = 3.2f; t->vy = -3.4f; }       /* bomba */
    return;
  }
}
static int inimigo_na_frente(int col, int lin) {
  int melhor = -1, melhor_col = 99;
  for (int i = 0; i < 8; i++)
    if (inimigos[i].ativo && inimigos[i].lin == lin &&
        inimigos[i].col > col && inimigos[i].col < melhor_col) {
      melhor = i; melhor_col = inimigos[i].col;
    }
  return melhor;
}
static void usar_chip(int chip) {
  int dano = CHIPS[chip].dano;
  som(5);
  switch (chip) {
    case 0: atirar(0, j_col, j_lin, dano, 3, -1); break;
    case 1: /* espada larga: coluna da frente, 3 linhas */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col == j_col + 1)
          dano_inimigo(i, dano, 1);
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 20, COR(160, 240, 255), 14);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(190, 250, 255), 13);
      break;
    case 2: /* espada longa: 2 paineis na linha */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].lin == j_lin &&
            inimigos[i].col > j_col && inimigos[i].col <= j_col + 2)
          dano_inimigo(i, dano, 1);
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 20, COR(160, 240, 255), 12);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(190, 250, 255), 13);
      break;
    case 3: atirar(0, j_col, j_lin, dano, 4, -1); break;
    case 4: j_hp += 80; if (j_hp > j_hp_max) j_hp = j_hp_max;
      explodir(j_x, j_y - 24, COR(120, 255, 150), 14); avisar("+80 HP");
      numero_flutuante(j_x, j_y - 56, 80, COR(130, 255, 160));
      for (int k = 0; k < 4; k++)
        efeito(EF_CRUZ, j_x - 14 + k * 9, j_y - 12 - k * 3,
               COR(140, 255, 170), 30 + k * 5);
      break;
    case 5: for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        efeito(EF_RAIO, inimigos[i].x, inimigos[i].y - 24,
               COR(255, 240, 130), 16);
        dano_inimigo(i, dano, 0);
      }
      avisar("TROVÃO EM TODOS!"); break;
    case 6: atirar(0, j_col, j_lin, dano, 5, -1); break; /* fogo perfura */
    case 7: for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        inimigos[i].congela = 130; dano_inimigo(i, dano, 0); }
      avisar("GELO: INIMIGOS CONGELADOS!"); break;
    case 8: area_extra = 1; area_timer = 600;
      avisar("ÁREA ROUBADA! +1 COLUNA"); break;
    case 9: escudo_timer = 260; avisar("ESCUDO ATIVO!"); break;
    case 10: { int alvo = -1, maior = -1;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].hp > maior) {
          maior = inimigos[i].hp; alvo = i; }
      atirar(0, j_col, j_lin, dano, 6, alvo); } break;
    case 11: { int alvo = inimigo_na_frente(j_col, j_lin);
      if (alvo >= 0) {
        paineis[inimigos[alvo].col][inimigos[alvo].lin] = P_RACHADO;
        dano_inimigo(alvo, dano, 1);
      } } break;
  }
}
static void usar_especial(void) {
  if (especial_medidor < 100) { avisar("ESPECIAL AINDA CARREGANDO..."); som(8); return; }
  especial_medidor = 0; som(6);
  j_ataque = 16; tremor = 7;
  efeito(EF_FLASH, j_x + 30, j_y - 24, PERSONAGENS[jogador].cor2, 16);
  avisar(PERSONAGENS[jogador].especial);
  switch (jogador) {
    case 0: /* ceifador: raio na coluna da frente */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col == j_col + 1)
          dano_inimigo(i, 160, 1);
      explodir(centro_x(j_col + 1), centro_y(1) - 30, COR(200, 240, 255), 30);
      efeito(EF_RAIO, centro_x(j_col + 1), centro_y(1) - 30,
             COR(210, 245, 255), 20);
      break;
    case 1: /* darkness: garras em 2 colunas */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col > j_col &&
            inimigos[i].col <= j_col + 2)
          dano_inimigo(i, 120, 1);
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 22, COR(180, 80, 255), 26);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(215, 160, 255), 15);
      break;
    case 2: /* batuta: onda sismica na linha + racha paineis */
      for (int c = j_col + 1; c < 6; c++)
        if (paineis[c][j_lin] == P_NORMAL) paineis[c][j_lin] = P_RACHADO;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].lin == j_lin)
          dano_inimigo(i, 130, 0);
      break;
    case 3: /* nuscas: apaga e congela todos */
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        inimigos[i].congela = 200; dano_inimigo(i, 70, 0); }
      break;
    case 4: /* piu: 3 notas guiadas */
      for (int k = 0; k < 3; k++) {
        int alvo = -1, menor = 9999;
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo && inimigos[i].hp < menor) {
            menor = inimigos[i].hp; alvo = i; }
        atirar(0, j_col, j_lin, 55, 6, alvo);
      }
      break;
    case 5: { /* mushi: puxa o mais perto e arremessa */
      int alvo = -1, dist = 99;
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        int d = abs(inimigos[i].col - j_col) + abs(inimigos[i].lin - j_lin);
        if (d < dist) { dist = d; alvo = i; }
      }
      if (alvo >= 0) {
        inimigos[alvo].col = j_col + 1; inimigos[alvo].lin = j_lin;
        dano_inimigo(alvo, 150, 1);
      } } break;
    case 6: { /* alex: ataca pelas costas do mais forte */
      int alvo = -1, maior = -1;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].hp > maior) {
          maior = inimigos[i].hp; alvo = i; }
      if (alvo >= 0) dano_inimigo(alvo, 140, 1);
      explodir(j_x, j_y - 20, COR(120, 200, 255), 20);
      } break;
  }
}

static void abrir_custom(void) {
  for (int i = 0; i < 5; i++) {
    mao_chip[i] = rnd_n(12);
    mao_codigo[i] = rnd_n(6); /* 0..4 = A..E, 5 = * */
    mao_sel[i] = 0;
  }
  mao_cursor = 0; estado = T_CUSTOM; som(7);
}
static int selecao_valida(int indice) {
  /* regra do Battle Network: mesmo codigo, mesmo chip ou * */
  for (int i = 0; i < 5; i++) if (mao_sel[i] && i != indice) {
    if (mao_codigo[i] == 5 || mao_codigo[indice] == 5) continue;
    if (mao_codigo[i] == mao_codigo[indice]) continue;
    if (mao_chip[i] == mao_chip[indice]) continue;
    return 0;
  }
  return 1;
}
static void confirmar_custom(void) {
  fila_n = 0;
  for (int i = 0; i < 5; i++) if (mao_sel[i]) fila_chips[fila_n++] = mao_chip[i];
  custom_medidor = 0; estado = T_LUTA; som(7);
  if (fila_n) avisar("CHIPS PRONTOS! APERTE A");
}

static void atualizar_luta(Entrada in) {
  const Personagem *p = &PERSONAGENS[jogador];
  if (mover_cd > 0) mover_cd--;
  if (tiro_cd > 0) tiro_cd--;
  if (j_flash > 0) j_flash--;
  if (j_invuln > 0) j_invuln--;
  if (escudo_timer > 0) escudo_timer--;
  if (area_timer > 0 && --area_timer == 0) {
    area_extra = 0;
    if (j_col > 2) j_col = 2;
    avisar("A ÁREA VOLTOU AO NORMAL");
  }
  if (custom_medidor < 720) custom_medidor++;
  /* paineis: rachado vira buraco, buraco se recupera, lava queima */
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    if (paineis[c][l] == P_BURACO && ++painel_timer[c][l] > 480) {
      paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
    }
  }
  if (paineis[j_col][j_lin] == P_LAVA && quadro % 45 == 0) dano_jogador(8);

  /* mover painel a painel (fiel ao Battle Network) */
  int dc = (in.dir && !ant.dir) - (in.esq && !ant.esq);
  int dl = (in.baixo && !ant.baixo) - (in.cima && !ant.cima);
  if ((dc || dl) && mover_cd == 0) {
    int nc = j_col + dc, nl = j_lin + dl;
    if (nc >= 0 && nc <= limite_col_jogador() && nl >= 0 && nl < 3 &&
        paineis[nc][nl] != P_BURACO) {
      if (paineis[j_col][j_lin] == P_RACHADO) {
        paineis[j_col][j_lin] = P_BURACO; painel_timer[j_col][j_lin] = 0;
      }
      j_col = nc; j_lin = nl;
      mover_cd = p->velocidade; j_movendo = 12;
      if (paineis[j_col][j_lin] == P_GELO) { /* gelo escorrega */
        int gc = j_col + dc;
        if (gc >= 0 && gc <= limite_col_jogador() && paineis[gc][j_lin] != P_BURACO)
          j_col = gc;
      }
      som(0);
      for (int k = 0; k < 6; k++)
        if (itens[k].ativo && itens[k].col == j_col && itens[k].lin == j_lin) {
          itens[k].ativo = 0;
          if (itens[k].chip < 0) {
            j_hp += 30; if (j_hp > j_hp_max) j_hp = j_hp_max;
            numero_flutuante(j_x, j_y - 56, 30, COR(130, 255, 160));
            efeito(EF_CRUZ, j_x, j_y - 16, COR(140, 255, 170), 28);
            avisar("FRAGMENTO +30 HP");
          } else if (fila_n < 5) {
            fila_chips[fila_n++] = itens[k].chip;
            char buf[48];
            snprintf(buf, sizeof buf, "CHIP %s! APERTE A", CHIPS[itens[k].chip].nome);
            avisar(buf);
          }
          som(7);
        }
    }
  }
  j_x += (centro_x(j_col) - j_x) * 0.45f;
  j_y += (centro_y(j_lin) - j_y) * 0.45f;

  /* buster: toque atira, segurar carrega o tiro forte */
  if (in.b) {
    carregando = 1;
    if (carga < p->carga_tempo) carga++;
  } else if (carregando) {
    carregando = 0;
    if (tiro_cd == 0) {
      if (carga >= p->carga_tempo) {
        atirar(0, j_col, j_lin, p->carga_dano, 2, -1); /* perfura */
        som(6);
      } else {
        atirar(0, j_col, j_lin, p->buster, 0, -1);
        som(1);
      }
      tiro_cd = 9; j_ataque = 9;
    }
    carga = 0;
  }
  if (in.a && !ant.a) {
    if (fila_n > 0) {
      j_ataque = 12;
      usar_chip(fila_chips[0]);
      for (int i = 1; i < fila_n; i++) fila_chips[i - 1] = fila_chips[i];
      fila_n--;
    } else avisar("SEM CHIP! ESPERE A BARRA (X)");
  }
  if ((in.l && !ant.l) || (in.r && !ant.r)) {
    if (fila_n > 1) { /* gira a fila de chips */
      int primeiro = fila_chips[0];
      for (int i = 1; i < fila_n; i++) fila_chips[i - 1] = fila_chips[i];
      fila_chips[fila_n - 1] = primeiro;
      som(0);
    }
  }
  if (in.y && !ant.y) usar_especial();
  if (in.x && !ant.x) {
    if (custom_medidor >= 720) abrir_custom();
    else avisar("BARRA AINDA CARREGANDO...");
  }
  if (in.start && !ant.start) { estado = T_PAUSA; return; }

  /* nascimento em ondas */
  int restantes = etapa == 0 ? cota_fantasmas - abatidos_f
                             : cota_virus - abatidos_v;
  if (restantes > inimigos_vivos() && inimigos_vivos() < 4) {
    if (--spawn_timer <= 0) { nascer_inimigo(); spawn_timer = 75; }
  }
  if (etapa == 0 && abatidos_f >= cota_fantasmas && !inimigos_vivos()) {
    etapa = 1; spawn_timer = 60;
    mostrar_faixa("AGORA OS VÍRUS!");
    avisar("AGORA OS VÍRUS! CUIDADO!");
    som(6);
  } else if (etapa == 1 && abatidos_v >= cota_virus && !inimigos_vivos() &&
             !modo_infinito) {
    pontuacao += 1000 * fase;
    if (fase >= 5) {
      vitoria = 1; fim_timer = 0; estado = T_FIM;
      if (pontuacao > recorde) recorde = pontuacao;
      fase_liberada = 5; salvar(); musica_pedida = 0;
    } else {
      if (fase + 1 > fase_liberada) fase_liberada = fase + 1;
      salvar();
      j_hp += j_hp_max / 3; if (j_hp > j_hp_max) j_hp = j_hp_max;
      iniciar_fase(fase + 1);
    }
    return;
  }

  /* inimigos */
  for (int i = 0; i < 8; i++) {
    Inimigo *e = &inimigos[i];
    if (!e->ativo) continue;
    if (e->flash > 0) e->flash--;
    e->x += (centro_x(e->col) - e->x) * 0.18f;
    e->y += (centro_y(e->lin) - e->y) * 0.18f;
    if (paineis[e->col][e->lin] == P_LAVA && quadro % 60 == 0 &&
        e->tipo != E_FANTASMA && e->tipo != E_SOMBRA)
      dano_inimigo(i, 6, 0);
    if (e->congela > 0) { e->congela--; continue; }
    if (--e->timer > 0) continue;
    switch (e->tipo) {
      case E_FANTASMA: case E_SOMBRA: {
        int nc = e->col + (rnd_n(3) - 1), nl = e->lin + (rnd_n(3) - 1);
        if (nc < 2) nc = 2;
        if (nc > 5) nc = 5;
        if (nl < 0) nl = 0;
        if (nl > 2) nl = 2;
        e->col = nc; e->lin = nl; e->timer = 55 + rnd_n(50);
        if (e->col <= limite_col_jogador() && e->lin == j_lin &&
            abs(e->col - j_col) <= 1) dano_jogador(18);
        } break;
      case E_CAPACETE:
        if (e->estado == 0) { e->estado = 1; e->timer = 55; }
        else {
          e->estado = 0; e->timer = 110;
          atirar(1, e->col, e->lin, 22, 7, -1); /* onda no chao */
        }
        break;
      case E_CANHAO:
        if (e->lin == j_lin) atirar(1, e->col, e->lin, 20, 0, -1);
        else e->lin += j_lin > e->lin ? 1 : -1;
        e->timer = 95;
        break;
      case E_ESPADA:
        if (e->estado == 0) {
          e->estado = 1; e->timer = 34;
          e->col = j_col + 1 > 5 ? 5 : j_col + 1; e->lin = j_lin;
        } else {
          e->estado = 0; e->timer = 120;
          if (e->lin == j_lin && e->col == j_col + 1) dano_jogador(30);
          explodir(centro_x(j_col + 1), centro_y(j_lin) - 20,
                   COR(255, 160, 120), 10);
          e->col = 4 + rnd_n(2);
        }
        break;
      case E_BOMBA:
        atirar(1, e->col, e->lin, 26, 4, -1);
        e->lin = rnd_n(3); e->timer = 130;
        break;
      case E_CURANDEIRO: {
        int alvo = -1;
        for (int k = 0; k < 8; k++)
          if (k != i && inimigos[k].ativo &&
              inimigos[k].hp < inimigos[k].hp_max) alvo = k;
        if (alvo >= 0) {
          inimigos[alvo].hp += 40;
          if (inimigos[alvo].hp > inimigos[alvo].hp_max)
            inimigos[alvo].hp = inimigos[alvo].hp_max;
          explodir(inimigos[alvo].x, inimigos[alvo].y - 24,
                   COR(120, 255, 150), 8);
        }
        e->timer = 140;
        } break;
      case E_REI: {
        int golpe = rnd_n(3);
        if (golpe == 0) { atirar(1, e->col, j_lin, 30, 3, -1); }
        else if (golpe == 1) {
          for (int l = 0; l < 3; l++) atirar(1, e->col, l, 22, 0, -1);
        } else if (inimigos_vivos() < 4) {
          etapa = 1; nascer_inimigo();
        }
        e->lin = rnd_n(3); e->timer = 85;
        } break;
    }
  }

  /* tiros */
  for (int i = 0; i < 32; i++) {
    Tiro *t = &tiros[i];
    if (!t->ativo) continue;
    if (t->tipo == 6 && t->alvo >= 0 && inimigos[t->alvo].ativo) {
      float dx = inimigos[t->alvo].x - t->x;
      float dy = (inimigos[t->alvo].y - 20) - t->y;
      float d = sqrtf(dx * dx + dy * dy) + 0.01f;
      t->vx = dx / d * 4.6f; t->vy = dy / d * 4.6f;
    }
    if (t->tipo == 4) t->vy += 0.22f; /* bomba em arco */
    t->x += t->vx; t->y += t->vy;
    int col = (int)((t->x - 50) / 50);
    if (t->x < 30 || t->x > 385 || t->y > 235) {
      if (t->tipo == 4 && t->y > 200) { /* explosao em cruz */
        int bc = col < 0 ? 0 : col > 5 ? 5 : col;
        if (abs(bc - j_col) + abs(t->lin - j_lin) <= 1 && t->dono == 1)
          dano_jogador(t->dano);
        if (t->dono == 0)
          for (int k = 0; k < 8; k++)
            if (inimigos[k].ativo &&
                abs(inimigos[k].col - bc) + abs(inimigos[k].lin - t->lin) <= 1)
              dano_inimigo(k, t->dano, 0);
        explodir(t->x, centro_y(t->lin) - 8, COR(255, 170, 70), 18);
        som(3);
      }
      t->ativo = 0; continue;
    }
    if (t->dono == 0) {
      for (int k = 0; k < 8; k++) {
        Inimigo *e = &inimigos[k];
        if (!e->ativo) continue;
        if (fabsf(t->x - e->x) < 20 && fabsf(t->y - (e->y - 20)) < 26) {
          int lamina = t->tipo == 2 && jogador != 3 && jogador != 4;
          dano_inimigo(k, t->dano, lamina);
          if (t->tipo != 2 && t->tipo != 5) t->ativo = 0; /* carga/fogo perfuram */
          break;
        }
      }
    } else if (fabsf(t->x - j_x) < 17 && fabsf(t->y - (j_y - 20)) < 26) {
      dano_jogador(t->dano);
      t->ativo = 0;
    }
  }
  for (int i = 0; i < 96; i++) if (particulas[i].ativo) {
    particulas[i].x += particulas[i].vx;
    particulas[i].y += particulas[i].vy;
    particulas[i].vy += 0.08f;
    if (--particulas[i].vida <= 0) particulas[i].ativo = 0;
  }
  /* animacao visual: numeros, efeitos, pose, tremor, faixa */
  if (j_ataque > 0) j_ataque--;
  if (j_movendo > 0) j_movendo--;
  if (tremor > 0) tremor--;
  if (faixa_timer > 0) faixa_timer--;
  for (int i = 0; i < 24; i++) if (numeros[i].ativo) {
    numeros[i].y -= 0.75f;
    if (--numeros[i].vida <= 0) numeros[i].ativo = 0;
  }
  for (int i = 0; i < 24; i++) if (efeitos[i].ativo) {
    if (efeitos[i].tipo == EF_CRUZ) efeitos[i].y -= 0.9f;
    if (--efeitos[i].vida <= 0) efeitos[i].ativo = 0;
  }
  for (int i = 0; i < 32; i++) if (tiros[i].ativo && quadro % 2 == 0) {
    uint32_t cor_rastro = tiros[i].tipo == 5 ? COR(255, 150, 60) :
                          tiros[i].dono == 0 ? COR(120, 220, 255)
                                             : COR(255, 140, 140);
    for (int k = 0; k < 96; k++) if (!particulas[k].ativo) {
      particulas[k].ativo = 1;
      particulas[k].x = tiros[i].x - tiros[i].vx * 1.6f;
      particulas[k].y = tiros[i].y + (rnd_n(5) - 2);
      particulas[k].vx = -tiros[i].vx * 0.12f;
      particulas[k].vy = (rnd_n(5) - 2) / 8.0f;
      particulas[k].vida = 9; particulas[k].cor = cor_rastro;
      break;
    }
  }
}

/* ---------- desenho detalhado estilo GBA (tudo por codigo) ---------- */
static void fundo_rede(void) {
  /* ceu da rede: degrade profundo com brilho no horizonte */
  ret_grad(0, 0, FB_W, FB_H, COR(6, 10, 38), COR(16, 26, 78));
  elipse(200, 118, 230, 46, COR(15, 30, 80));
  elipse(200, 112, 170, 34, COR(19, 40, 98));
  /* grade distante em perspectiva */
  for (int i = -6; i <= 6; i++)
    linha(200 + i * 18, 96, 200 + i * 62, 240, COR(22, 44, 96));
  for (int i = 0; i < 5; i++) {
    int y = 100 + i * i * 6 + i * 8;
    ret_alpha(0, y, FB_W, 1, COR(50, 110, 190), 60);
  }
  /* trilhas de circuito ortogonais com nos (fixas, sem corte feio) */
  for (int i = 0; i < 16; i++) {
    int x = (i * 83 + 17) % 350;
    int y = 8 + (i * 29) % 84;
    int comp = 26 + (i * 37) % 44;
    ret_alpha(x, y, comp, 2, COR(40, 110, 190), 130);
    ret_alpha(x + comp, y, 2, 10 + (i % 3) * 6, COR(40, 110, 190), 130);
    circ(x, y + 1, 3, COR(24, 60, 120));
    circ(x, y + 1, 2, COR(110, 225, 255));
    if ((quadro / 20 + i) % 4 == 0)
      circ(x + comp, y + 1, 2, COR(190, 245, 255));
  }
  /* chuva de dados caindo atras da arena */
  for (int i = 0; i < 22; i++) {
    int x = 8 + i * 18 + (i % 3) * 4;
    int vel = 1 + (i % 3);
    int y = (quadro * vel + i * 61) % 280 - 30;
    ret_alpha(x, y, 2, 9, COR(90, 210, 255), 70);
    ret_alpha(x, y + 9, 2, 3, COR(190, 245, 255), 130);
  }
  /* estrelas de dados piscando */
  for (int i = 0; i < 34; i++) {
    int x = (i * 97 + 31) % FB_W, y = (i * 53 + 7) % 96;
    if ((quadro / 24 + i) % 3) px(x, y, COR(170, 225, 255));
    else estrela4(x, y, 2, COR(220, 245, 255));
  }
  /* hexagono decorativo translucido no canto */
  for (int a = 0; a < 6; a++) {
    float r1 = a * 3.14159f / 3.0f, r2 = (a + 1) * 3.14159f / 3.0f;
    linha(368 + (int)(cosf(r1) * 26), 34 + (int)(sinf(r1) * 26),
          368 + (int)(cosf(r2) * 26), 34 + (int)(sinf(r2) * 26),
          COR(36, 84, 150));
    linha(30 + (int)(cosf(r1) * 20), 210 + (int)(sinf(r1) * 20),
          30 + (int)(cosf(r2) * 20), 210 + (int)(sinf(r2) * 20),
          COR(30, 70, 130));
  }
}
static void desenhar_paineis(void) {
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    int x = painel_x(c), y = painel_y(l);
    int meu = c <= limite_col_jogador();
    int roubado = area_extra && c == 3;
    uint32_t base = meu ? COR(38, 104, 216) : COR(206, 54, 66);
    uint32_t claro = meu ? COR(120, 198, 255) : COR(255, 140, 140);
    uint32_t escuro = meu ? COR(20, 56, 140) : COR(128, 28, 44);
    /* sombra e espessura do painel (relevo 3D) */
    ret(x + 2, y + 36, 46, 4, COR(8, 10, 34));
    ret(x + 1, y + 33, 48, 5, escurecer(escuro, 26));
    ret(x + 1, y + 1, 48, 34, COR(12, 12, 38));
    if (paineis[c][l] == P_BURACO) {
      ret_grad(x + 3, y + 3, 44, 30, COR(26, 22, 52), COR(4, 4, 16));
      ret(x + 3, y + 3, 44, 2, COR(70, 64, 110));       /* borda interna */
      ret(x + 3, y + 31, 44, 2, escuro);
      circ(x + 14, y + 24, 2, COR(40, 36, 72));
      circ(x + 34, y + 18, 2, COR(40, 36, 72));
      moldura(x + 1, y + 1, 48, 34, COR(60, 56, 96));
      continue;
    }
    ret_grad(x + 3, y + 3, 44, 30, claro, escuro);
    ret_grad(x + 5, y + 5, 40, 26, clarear(base, 26), base);
    /* brilho diagonal de vidro */
    triangulo(x + 8, y + 29, x + 22, y + 6, x + 29, y + 6, COR(255, 255, 255));
    ret_alpha(x + 5, y + 5, 40, 26, base, 222);
    /* moldura interna + rebites nos cantos */
    moldura(x + 5, y + 5, 40, 26, clarear(claro, 30));
    moldura(x + 3, y + 3, 44, 30, COR(14, 16, 48));
    circ(x + 7, y + 7, 1, COR(235, 248, 255));
    circ(x + 43, y + 7, 1, COR(235, 248, 255));
    circ(x + 7, y + 29, 1, escurecer(escuro, 10));
    circ(x + 43, y + 29, 1, escurecer(escuro, 10));
    /* emblema central discreto */
    losango(x + 25, y + 18, 5, clarear(base, 44));
    losango(x + 25, y + 18, 2, clarear(claro, 26));
    /* pulso de energia atravessando a arena */
    int pulso = (quadro * 2 + c * 22 + l * 9) % 150;
    if (pulso < 40) ret_alpha(x + 5 + pulso, y + 6, 3, 24,
                              COR(255, 255, 255), 46);
    if (roubado) cantos(x + 2, y + 2, 46, 32, 9, COR(255, 214, 80));
    if (paineis[c][l] == P_RACHADO) {
      ret_alpha(x + 5, y + 5, 40, 26, COR(96, 92, 110), 90);
      const int rx[6] = {12, 20, 25, 32, 39, 29};
      const int ry[6] = {11, 16, 19, 14, 19, 27};
      for (int i = 0; i < 5; i++) {
        linha(x + rx[i], y + ry[i] + 1, x + rx[i + 1], y + ry[i + 1] + 1,
              COR(225, 232, 250));
        linha(x + rx[i], y + ry[i], x + rx[i + 1], y + ry[i + 1],
              COR(30, 26, 44));
      }
      linha(x + 25, y + 19, x + 18, y + 26, COR(30, 26, 44));
      circ(x + 25, y + 19, 2, COR(30, 26, 44));
    } else if (paineis[c][l] == P_LAVA) {
      ret_grad(x + 6, y + 8, 38, 21, COR(255, 170, 50), COR(196, 62, 18));
      elipse(x + 16, y + 15, 8, 4, COR(120, 44, 30));   /* placas de crosta */
      elipse(x + 35, y + 23, 7, 4, COR(110, 40, 28));
      elipse(x + 27, y + 12, 5, 3, COR(140, 52, 32));
      int b1 = (quadro / 10 + c * 3 + l) % 4;
      circ(x + 15, y + 24 - b1, 3, COR(255, 220, 110));
      circ(x + 36, y + 16 + (b1 % 3), 2, COR(255, 240, 160));
      ret_alpha(x + 6, y + 6, 38, 4, COR(255, 190, 90), 90); /* brilho */
    } else if (paineis[c][l] == P_GELO) {
      ret_grad(x + 6, y + 8, 38, 21, COR(232, 250, 255), COR(140, 205, 245));
      linha(x + 12, y + 26, x + 26, y + 12, COR(255, 255, 255));
      linha(x + 24, y + 27, x + 36, y + 15, COR(255, 255, 255));
      linha(x + 10, y + 18, x + 20, y + 10, COR(200, 238, 255));
      if ((quadro / 16 + c + l) % 3 == 0)
        estrela4(x + 34, y + 13, 3, COR(255, 255, 255));
    }
  }
  /* anel pulsante no painel do jogador */
  if (estado == T_LUTA || estado == T_CUSTOM || estado == T_PAUSA) {
    int x = painel_x(j_col), y = painel_y(j_lin);
    int p = (quadro / 6) % 2;
    cantos(x + 2 - p, y + 2 - p, 46 + p * 2, 32 + p * 2, 10,
           COR(255, 240, 150));
  }
}
static void sombra(float x, float y, int r) {
  elipse((int)x, (int)y, r, r / 3 + 1, COR(10, 14, 44));
  elipse((int)x, (int)y, r * 2 / 3, r / 4 + 1, COR(6, 8, 30));
}
/* ---------- lutadores estilo NetNavi anime GBA (arte nossa, por codigo) ----------
   Proporcoes anime: cabeca grande com capacete/cabelo marcante, olhos
   grandes com brilho, cintura fina, ombreiras, luvas e botas grandes.
   Cel-shading chapado de 2-3 tons (base, sombra a direita, luz a
   esquerda) e contorno limpo - sem degrade borrado. Identidade de cada
   amigo preservada: cabelao roxo/garras, barba, oculos, bone, faixa
   de judo, bandana, capuz/foice. Pes em (x,y). */
static void trap(int cx, int y_topo, int meia_topo, int y_base,
                 int meia_base, uint32_t c) {
  int alt = y_base - y_topo;
  for (int j = 0; j <= alt; j++) {
    int meia = meia_topo + (meia_base - meia_topo) * j / (alt ? alt : 1);
    ret(cx - meia, y_topo + j, meia * 2 + 1, 1, c);
  }
}
static void membro(int x0, int y0, int x1, int y1, int r, uint32_t c,
                   uint32_t cont) {
  int passos = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
  if (passos < 1) passos = 1;
  for (int i = 0; i <= passos; i++) {
    int x = x0 + (x1 - x0) * i / passos, y = y0 + (y1 - y0) * i / passos;
    circ(x, y, r, cont);
  }
  for (int i = 0; i <= passos; i++) {
    int x = x0 + (x1 - x0) * i / passos, y = y0 + (y1 - y0) * i / passos;
    circ(x, y, r - 1, c);
    circ(x - 1, y - 1, r - 3 > 0 ? r - 3 : 1, clarear(c, 30));
  }
}
/* olho anime grande: branco, iris colorida, pupila e dois brilhos */
static void olho_anime(int x, int y, uint32_t iris, int lapis) {
  ret(x, y, 5, 7, COR(255, 255, 255));
  ret(x + 1, y, 3, 2, escurecer(iris, 40));
  ret(x + 1, y + 2, 3, 3, iris);
  ret(x + 1, y + 5, 3, 2, clarear(iris, 62));
  ret(x + 2, y + 2, 1, 3, COR(22, 18, 40));        /* pupila */
  px(x + 1, y + 1, COR(255, 255, 255));
  px(x + 2, y + 1, COR(255, 255, 255));
  px(x + 3, y + 5, COR(255, 255, 255));
  ret(x - 1, y - 1, 7, 1, COR(24, 20, 38));       /* cilios */
  ret(x, y, 5, 1, COR(24, 20, 38));
  px(x - 1, y + 1, COR(24, 20, 38));
  px(x + 5, y + 1, COR(24, 20, 38));
  ret(x, y + 7, 5, 1, COR(120, 84, 80));           /* linha de baixo */
  if (lapis) { /* lapis/sombra do Darkness */
    ret(x - 2, y - 2, 9, 1, COR(70, 34, 110));
    px(x - 2, y, COR(70, 34, 110));
    px(x + 6, y, COR(70, 34, 110));
  }
}
static void desenhar_personagem(int id, float fx, float fy, int escala,
                                int flash, int carregando_carga) {
  const Personagem *p = &PERSONAGENS[id];
  int s = escala;
  int bob = (j_movendo > 0 && estado == T_LUTA) ? 0
            : (int)(sinf(quadro * 0.11f + id * 1.7f) * 1.6f);
  int ataque = (estado == T_LUTA && j_ataque > 0) ? 1 : 0;
  int x = (int)fx + (flash ? -2 : ataque ? 2 : 0);
  int y = (int)fy + bob;
  uint32_t cor = flash ? COR(255, 255, 255) : p->cor;
  uint32_t cor2 = flash ? COR(255, 240, 240) : p->cor2;
  uint32_t pele = flash ? COR(255, 255, 255) : p->pele;
  uint32_t cabelo = flash ? COR(255, 255, 255) : p->cabelo;
  uint32_t branco = flash ? COR(255, 255, 255) : COR(238, 242, 252);
  uint32_t cont = COR(18, 14, 40);
  static const uint32_t IRIS[7] = {
    COR(70, 170, 255), COR(165, 70, 240), COR(150, 90, 40),
    COR(40, 190, 110), COR(60, 120, 255), COR(120, 70, 40),
    COR(80, 190, 255)};
  uint32_t iris = flash ? COR(200, 200, 210) : IRIS[id];
  int largo = (id == 2 || id == 5) ? 2 : 0; /* Batuta/Mushi mais largos;
                                               Darkness sempre magrinho */
  int passo = (j_movendo > 0) ? (quadro / 5) % 2 : 0;
  sombra(fx, fy + 2, 15 * s);

  /* ---- atras: cabelao, capuz, cauda da bandana/faixa ---- */
  if (id == 1) { /* cabelao roxo cacheado ate a cintura */
    for (int i = 0; i < 6; i++) {
      int cy = y - (52 - i * 6) * s;
      int ox = (i % 2) ? 2 : -1;
      circ(x + (-11 + ox) * s, cy, 6 * s, cont);
      circ(x + (-11 + ox) * s, cy, 5 * s, cabelo);
      circ(x + (-13 + ox) * s, cy - 2 * s, 2 * s, clarear(cabelo, 54));
      circ(x + (11 - ox) * s, cy, 5 * s, cont);
      circ(x + (11 - ox) * s, cy, 4 * s, escurecer(cabelo, 22));
    }
  }
  if (id == 6) { /* caudas da bandana ao vento */
    triangulo(x - 10 * s, y - 52 * s, x - 20 * s, y - 40 * s,
              x - 9 * s, y - 42 * s, escurecer(cor2, 34));
    triangulo(x - 9 * s, y - 50 * s, x - 17 * s, y - 32 * s,
              x - 7 * s, y - 40 * s, cor2);
  }
  if (id == 5) { /* ponta da faixa de judo */
    triangulo(x - 10 * s, y - 52 * s, x - 17 * s, y - 38 * s,
              x - 7 * s, y - 42 * s, branco);
  }
  if (id == 0) { /* capa curta do Ceifador */
    triangulo(x - 8 * s, y - 36 * s, x - 18 * s, y - 8 * s,
              x - 3 * s, y - 12 * s, escurecer(cor, 30));
  }

  /* ---- pernas finas + botas grandes estilo NetNavi ---- */
  for (int lado = 0; lado < 2; lado++) {
    int quadril_x = x + (lado ? 5 : -5) * s;
    int pe_x = x + (lado ? 7 : -7) * s;
    int levanta = (passo == lado) ? 2 * s : 0;
    uint32_t perna = lado ? escurecer(cor, 26) : cor;
    membro(quadril_x, y - 22 * s, pe_x, y - 10 * s - levanta,
           (3 + largo / 2) * s, perna, cont);
    /* caneleira clara com faixa da cor de destaque */
    ret(pe_x - 3 * s, y - 15 * s - levanta, 6 * s, 6 * s, cont);
    ret(pe_x - 2 * s, y - 15 * s - levanta, 4 * s, 5 * s,
        lado ? escurecer(branco, 34) : branco);
    ret(pe_x - 2 * s, y - 12 * s - levanta, 4 * s, 2 * s, cor2);
    /* bota grande com biqueira para a frente */
    int by = y - levanta;
    ret(pe_x - 5 * s, by - 9 * s, 11 * s, 9 * s, cont);
    ret(pe_x - 4 * s, by - 8 * s, 9 * s, 7 * s, lado ? escurecer(cor2, 30) : cor2);
    ret(pe_x - 4 * s, by - 8 * s, 9 * s, 2 * s, clarear(cor2, 52));
    triangulo(pe_x + 5 * s, by - 6 * s, pe_x + 10 * s, by - 1 * s,
              pe_x + 5 * s, by - 1 * s, lado ? escurecer(cor2, 30) : cor2);
    ret(pe_x - 5 * s, by - 2 * s, 14 * s, 2 * s, cont); /* sola */
  }

  /* ---- tronco afunilado: peitoral, cintura fina, cinto ---- */
  trap(x, y - 39 * s, (11 + largo) * s, y - 21 * s, (7 + largo) * s, cont);
  trap(x, y - 38 * s, (10 + largo) * s, y - 22 * s, (6 + largo) * s, cor);
  trap(x + (6 + largo) * s, y - 38 * s, 3 * s, y - 22 * s, 2 * s,
       escurecer(cor, 34));                        /* sombra cel */
  trap(x - (8 + largo) * s, y - 38 * s, 2 * s, y - 24 * s, 1 * s,
       clarear(cor, 38));                          /* luz cel */
  /* placa do peito em V com emblema redondo (assinatura NetNavi) */
  triangulo(x - (10 + largo) * s, y - 38 * s, x + (10 + largo) * s,
            y - 38 * s, x, y - 27 * s, cor2);
  triangulo(x - (10 + largo) * s, y - 38 * s, x, y - 38 * s, x,
            y - 27 * s, clarear(cor2, 30));
  circ(x, y - 34 * s, 5 * s, cont);
  circ(x, y - 34 * s, 4 * s, branco);
  losango(x, y - 34 * s, 3 * s, cor2);
  px(x - s, y - 36 * s, COR(255, 255, 255));
  if (id == 5) { /* kimono cruzado do Mushi por cima da placa */
    linha_grossa(x - 9 * s, y - 38 * s, x + 8 * s, y - 25 * s, branco);
    linha_grossa(x + 9 * s, y - 38 * s, x - 8 * s, y - 25 * s,
                 escurecer(branco, 26));
    circ(x, y - 33 * s, 4 * s, cont);
    circ(x, y - 33 * s, 3 * s, cor);
    losango(x, y - 33 * s, 2 * s, branco);
  }
  if (id == 3) { /* trilhas de circuito no abdomen do Nuscas */
    linha(x - 6 * s, y - 26 * s, x - 2 * s, y - 26 * s, cor2);
    linha(x + 2 * s, y - 24 * s, x + 6 * s, y - 24 * s, cor2);
    circ(x - 6 * s, y - 26 * s, 2 * s, cor2);
    circ(x + 6 * s, y - 24 * s, 2 * s, cor2);
  }
  ret(x - (8 + largo) * s, y - 23 * s, (16 + largo * 2) * s, 4 * s, cont);
  ret(x - (7 + largo) * s, y - 23 * s, (14 + largo * 2) * s, 3 * s,
      COR(40, 34, 66));
  ret(x - 3 * s, y - 23 * s, 6 * s, 3 * s, COR(255, 205, 80)); /* fivela */
  px(x, y - 22 * s, COR(255, 246, 200));

  /* ---- ombreiras redondas grandes ---- */
  for (int lado = 0; lado < 2; lado++) {
    int ox = x + (lado ? 12 + largo : -12 - largo) * s;
    circ(ox, y - 37 * s, 6 * s, cont);
    circ(ox, y - 37 * s, 5 * s, lado ? escurecer(cor2, 28) : cor2);
    circ(ox - 2 * s, y - 40 * s, 2 * s, clarear(cor2, 64));
    ret(ox - 5 * s, y - 34 * s, 11 * s, 2 * s, escurecer(cor2, 44));
  }

  /* ---- braco de tras com luva grande ---- */
  membro(x - (12 + largo) * s, y - 35 * s, x - (15 + largo) * s, y - 24 * s,
         3 * s, escurecer(cor, 22), cont);
  circ(x - (15 + largo) * s, y - 21 * s, 5 * s, cont);
  circ(x - (15 + largo) * s, y - 21 * s, 4 * s, escurecer(cor2, 24));
  circ(x - (17 + largo) * s, y - 23 * s, 2 * s, clarear(cor2, 48));

  /* ---- braco da frente + arma de cada lutador ---- */
  int avanco = ataque ? 5 * s : 0;
  membro(x + (12 + largo) * s, y - 35 * s, x + (15 + largo) * s + avanco,
         y - 27 * s, 3 * s, cor, cont);
  if (id == 0) { /* foice grande do Ceifador */
    int topo_x = x + (ataque ? 27 : 20) * s;
    int topo_y = y - (ataque ? 34 : 46) * s;
    linha_grossa(x + 11 * s, y - 4 * s, topo_x, topo_y, COR(70, 48, 34));
    linha(x + 11 * s, y - 5 * s, topo_x, topo_y - s, COR(168, 124, 82));
    circ(x + 16 * s + avanco, y - 22 * s, 4 * s, cont);
    circ(x + 16 * s + avanco, y - 22 * s, 3 * s, pele);
    /* lamina crescente */
    triangulo(topo_x, topo_y, topo_x + 17 * s, topo_y + 6 * s,
              topo_x + 5 * s, topo_y + 10 * s, COR(196, 232, 255));
    triangulo(topo_x + 2 * s, topo_y + 2 * s, topo_x + 14 * s,
              topo_y + 3 * s, topo_x + 6 * s, topo_y + 8 * s,
              COR(140, 196, 242));
    linha(topo_x, topo_y, topo_x + 17 * s, topo_y + 6 * s, COR(255, 255, 255));
    losango(topo_x + 1 * s, topo_y + 3 * s, 2 * s, cor2);
  } else if (id == 1) { /* garras longas do Darkness */
    circ(x + 16 * s + avanco, y - 25 * s, 5 * s, cont);
    circ(x + 16 * s + avanco, y - 25 * s, 4 * s, pele);
    circ(x + 14 * s + avanco, y - 27 * s, 2 * s, clarear(pele, 26));
    for (int i = -1; i <= 1; i++) {
      int bx = x + 19 * s + avanco, by = y + (i * 4 - 25) * s;
      int px2 = x + (ataque ? 36 : 32) * s, py2 = y + (i * 8 - 29) * s;
      linha_grossa(bx, by, px2, py2, COR(140, 84, 220));
      linha(bx, by - s, px2, py2 - s, COR(246, 238, 255));
    }
  } else if (id == 2) { /* punho sismico gigante do Batuta */
    circ(x + 19 * s + avanco, y - 27 * s, 9 * s, cont);
    circ(x + 19 * s + avanco, y - 27 * s, 8 * s, cor2);
    circ(x + 16 * s + avanco, y - 31 * s, 3 * s, clarear(cor2, 60));
    elipse(x + 23 * s + avanco, y - 24 * s, 4 * s, 5 * s,
           escurecer(cor2, 40));
    for (int i = -1; i <= 1; i++)
      linha(x + (22 + i * 3) * s + avanco, y - 33 * s,
            x + (22 + i * 3) * s + avanco, y - 22 * s, escurecer(cor2, 66));
    ret(x + 13 * s + avanco, y - 32 * s, 4 * s, 10 * s, branco);
  } else if (id == 5) { /* palma aberta de judo do Mushi */
    triangulo(x + 11 * s, y - 36 * s, x + 19 * s + avanco, y - 25 * s,
              x + 10 * s, y - 21 * s, branco);
    circ(x + 20 * s + avanco, y - 26 * s, 5 * s, cont);
    circ(x + 20 * s + avanco, y - 26 * s, 4 * s, pele);
    for (int i = 0; i < 3; i++)
      linha_grossa(x + 23 * s + avanco, y - (30 - i * 4) * s,
                   x + 28 * s + avanco, y - (31 - i * 4) * s, pele);
  } else if (id == 6) { /* lamina sombra do Alex */
    circ(x + 16 * s + avanco, y - 25 * s, 4 * s, cont);
    circ(x + 16 * s + avanco, y - 25 * s, 3 * s, pele);
    triangulo(x + 17 * s + avanco, y - 29 * s, x + 34 * s + avanco,
              y - 34 * s, x + 18 * s + avanco, y - 20 * s,
              COR(178, 224, 255));
    triangulo(x + 18 * s + avanco, y - 27 * s, x + 31 * s + avanco,
              y - 32 * s, x + 19 * s + avanco, y - 22 * s,
              COR(120, 186, 240));
    linha(x + 17 * s + avanco, y - 29 * s, x + 34 * s + avanco,
          y - 34 * s, COR(255, 255, 255));
  } else { /* canhao de braco (buster) do Nuscas/Piu */
    int bx = x + 11 * s + avanco;
    ret(bx - s, y - 34 * s, 18 * s, 13 * s, cont);
    ret(bx, y - 33 * s, 16 * s, 11 * s, cor);
    ret(bx, y - 33 * s, 16 * s, 3 * s, clarear(cor, 46));
    ret(bx, y - 25 * s, 16 * s, 3 * s, escurecer(cor, 36));
    ret(bx + 4 * s, y - 33 * s, 2 * s, 11 * s, cor2);
    ret(bx + 10 * s, y - 33 * s, 2 * s, 11 * s, cor2);
    ret(bx + 15 * s, y - 32 * s, 5 * s, 9 * s, COR(34, 34, 60));
    circ(bx + 19 * s, y - 27 * s, 3 * s, COR(110, 228, 255));
    circ(bx + 19 * s, y - 27 * s, 1 * s, COR(255, 255, 255));
    if (id == 4) estrela4(bx + 7 * s, y - 27 * s, 3 * s, cor2);
    if (id == 3) { /* antena com faisca do Nuscas */
      linha(bx + 6 * s, y - 34 * s, bx + 3 * s, y - 42 * s, cont);
      estrela4(bx + 3 * s, y - 44 * s, 3 * s, COR(190, 255, 200));
    }
    if (carregando_carga) {
      int r = 4 + (quadro / 3) % 3;
      circ_contorno(bx + 24 * s, y - 27 * s, r + 3, COR(255, 220, 110));
      circ(bx + 24 * s, y - 27 * s, r, COR(255, 240, 150));
      circ(bx + 24 * s, y - 27 * s, 2, COR(255, 255, 255));
      estrela4(bx + 24 * s, y - 27 * s, r + 5, COR(255, 246, 190));
    }
  }
  if (ataque) { /* arco do golpe */
    for (int a = -50; a <= 40; a += 5) {
      float rad = a * 3.14159f / 180.0f;
      int rr = 30 - j_ataque;
      ret(x + 14 + (int)(cosf(rad) * rr), y - 27 + (int)(sinf(rad) * rr),
          2, 2, COR(235, 250, 255));
      px(x + 14 + (int)(cosf(rad) * (rr - 3)),
         y - 27 + (int)(sinf(rad) * (rr - 3)), cor2);
    }
  }

  /* ---- cabeca anime grande: rosto, olhos, capacete/cabelo ---- */
  int cab_y = y - 48 * s;
  circ(x, cab_y, 12 * s, cont);
  circ(x, cab_y, 11 * s, pele);
  elipse(x + 7 * s, cab_y + 3 * s, 4 * s, 7 * s, escurecer(pele, 20));
  elipse(x - 5 * s, cab_y + 6 * s, 3 * s, 2 * s, COR(255, 176, 168));
  /* olhos grandes (rosto 3/4 virado para a direita) */
  olho_anime(x - 1 * s, cab_y - 3 * s, iris, id == 1);
  olho_anime(x + 6 * s, cab_y - 3 * s, iris, id == 1);
  px(x + 5 * s, cab_y + 5 * s, escurecer(pele, 70));      /* nariz */
  ret(x + 2 * s, cab_y + 8 * s, 5 * s, s, COR(146, 78, 72)); /* boca */
  px(x + 7 * s, cab_y + 7 * s, COR(146, 78, 72));

  /* disco de ouvido estilo NetNavi (lado de tras) */
  circ(x - 11 * s, cab_y + 1 * s, 4 * s, cont);
  circ(x - 11 * s, cab_y + 1 * s, 3 * s, cor2);
  circ(x - 11 * s, cab_y + 1 * s, 1 * s, branco);

  if (id == 0) { /* capuz pontudo com gema do Ceifador */
    triangulo(x - 12 * s, cab_y - 4 * s, x - 2 * s, cab_y - 17 * s,
              x + 12 * s, cab_y - 4 * s, cont);
    triangulo(x - 11 * s, cab_y - 4 * s, x - 2 * s, cab_y - 16 * s,
              x + 11 * s, cab_y - 4 * s, cor);
    triangulo(x - 11 * s, cab_y - 4 * s, x - 2 * s, cab_y - 16 * s,
              x - 1 * s, cab_y - 4 * s, clarear(cor, 34));
    ret(x - 13 * s, cab_y - 5 * s, 5 * s, 17 * s, escurecer(cor, 16));
    ret(x + 9 * s, cab_y - 5 * s, 4 * s, 13 * s, escurecer(cor, 26));
    ret(x - 11 * s, cab_y - 6 * s, 22 * s, 2 * s, cor2);
    losango(x, cab_y - 11 * s, 3 * s, cor2);
    px(x - s, cab_y - 12 * s, COR(255, 255, 255));
  } else if (id == 1) { /* franja cacheada roxa + bigode/cavanhaque */
    for (int i = 0; i < 5; i++) {
      int cx2 = x + (-9 + i * 5) * s;
      circ(cx2, cab_y - 9 * s, 5 * s, cont);
      circ(cx2, cab_y - 9 * s, 4 * s, cabelo);
      circ(cx2 - 2 * s, cab_y - 11 * s, 2 * s, clarear(cabelo, 56));
    }
    circ(x - 11 * s, cab_y - 2 * s, 5 * s, cabelo);
    circ(x + 11 * s, cab_y - 3 * s, 4 * s, escurecer(cabelo, 18));
    ret(x + 1 * s, cab_y + 6 * s, 9 * s, 2 * s, cabelo);   /* bigode */
    triangulo(x + 2 * s, cab_y + 9 * s, x + 6 * s, cab_y + 15 * s,
              x + 10 * s, cab_y + 9 * s, cabelo);          /* cavanhaque */
  } else if (id == 2) { /* cabelo curto + barba cheia do Batuta */
    elipse(x, cab_y - 10 * s, 11 * s, 5 * s, cabelo);
    elipse(x - 4 * s, cab_y - 12 * s, 6 * s, 3 * s, clarear(cabelo, 42));
    ret(x - 12 * s, cab_y - 7 * s, 4 * s, 9 * s, cabelo);
    elipse(x + 3 * s, cab_y + 10 * s, 8 * s, 4 * s, cabelo);
    for (int i = 0; i < 4; i++)
      linha(x + (-1 + i * 3) * s, cab_y + 10 * s, x + (-1 + i * 3) * s,
            cab_y + 13 * s, clarear(cabelo, 44));
    ret(x + 2 * s, cab_y + 7 * s, 6 * s, 2 * s, cabelo);   /* bigode */
    ret(x + 3 * s, cab_y + 9 * s, 4 * s, s, COR(190, 128, 106));
  } else if (id == 3) { /* cabelo espetado + oculos do Nuscas */
    for (int i = 0; i < 5; i++) {
      int bx2 = x + (-10 + i * 5) * s;
      triangulo(bx2, cab_y - 6 * s, bx2 + 3 * s,
                cab_y - (15 - (i % 2) * 3) * s, bx2 + 6 * s,
                cab_y - 6 * s, cabelo);
    }
    elipse(x, cab_y - 8 * s, 11 * s, 5 * s, cabelo);
    elipse(x - 4 * s, cab_y - 10 * s, 6 * s, 2 * s, clarear(cabelo, 46));
    moldura(x - 3 * s, cab_y - 5 * s, 8 * s, 10 * s, COR(26, 70, 46));
    moldura(x + 5 * s, cab_y - 5 * s, 7 * s, 10 * s, COR(26, 70, 46));
    ret(x + 4 * s, cab_y - 3 * s, 2 * s, s, COR(26, 70, 46));
    linha(x - 3 * s, cab_y - 3 * s, x - 11 * s, cab_y - 2 * s,
          COR(26, 70, 46));
  } else if (id == 4) { /* bone-capacete + fones do Piu */
    elipse(x, cab_y - 7 * s, 12 * s, 7 * s, cor);
    elipse(x - 4 * s, cab_y - 10 * s, 7 * s, 3 * s, clarear(cor, 54));
    ret(x - 12 * s, cab_y - 8 * s, 24 * s, 2 * s, cor2);
    ret(x + 6 * s, cab_y - 6 * s, 11 * s, 3 * s, escurecer(cor, 24));
    ret(x + 6 * s, cab_y - 6 * s, 11 * s, s, clarear(cor, 40));
    losango(x, cab_y - 11 * s, 3 * s, cor2);
    circ(x - 12 * s, cab_y + 1 * s, 5 * s, cont);          /* fone */
    circ(x - 12 * s, cab_y + 1 * s, 4 * s, COR(38, 38, 58));
    circ(x - 12 * s, cab_y + 1 * s, 2 * s, cor2);
    ret(x - 13 * s, cab_y - 9 * s, 3 * s, 8 * s, COR(38, 38, 58));
  } else if (id == 5) { /* faixa de judo + bigode do Mushi */
    elipse(x, cab_y - 10 * s, 11 * s, 4 * s, cabelo);
    ret(x - 12 * s, cab_y - 9 * s, 24 * s, 6 * s, branco);
    ret(x - 12 * s, cab_y - 9 * s, 24 * s, 2 * s, COR(255, 255, 255));
    ret(x - 12 * s, cab_y - 5 * s, 24 * s, 2 * s, escurecer(branco, 34));
    circ(x + 4 * s, cab_y - 6 * s, 2 * s, cor);
    triangulo(x, cab_y + 6 * s, x + 5 * s, cab_y + 7 * s, x,
              cab_y + 9 * s, cabelo);                       /* bigode */
    triangulo(x + 10 * s, cab_y + 6 * s, x + 5 * s, cab_y + 7 * s,
              x + 10 * s, cab_y + 9 * s, cabelo);
    ret(x + 3 * s, cab_y + 9 * s, 4 * s, s, COR(170, 104, 88));
  } else if (id == 6) { /* bandana + barba do Alex */
    elipse(x, cab_y - 8 * s, 12 * s, 6 * s, cor2);
    elipse(x - 4 * s, cab_y - 11 * s, 7 * s, 3 * s, clarear(cor2, 52));
    ret(x - 12 * s, cab_y - 7 * s, 24 * s, 3 * s, escurecer(cor2, 30));
    losango(x + 3 * s, cab_y - 10 * s, 2 * s, branco);
    elipse(x + 3 * s, cab_y + 11 * s, 8 * s, 4 * s, cabelo);
    ret(x + 2 * s, cab_y + 7 * s, 6 * s, 2 * s, cabelo);
    ret(x + 3 * s, cab_y + 9 * s, 4 * s, s, COR(190, 128, 106));
  }
}
static void desenhar_fantasma(int x, int y, int r, uint32_t corpo,
                              uint32_t olho, int rei, int sombra_tipo) {
  uint32_t cont = sombra_tipo ? COR(18, 14, 44) : COR(96, 116, 176);
  /* bracinhos */
  elipse(x - r - 3, y - r + 2, 5, 3, cont);
  elipse(x - r - 3, y - r + 1, 4, 2, corpo);
  elipse(x + r + 3, y - r + 2, 5, 3, cont);
  elipse(x + r + 3, y - r + 1, 4, 2, corpo);
  /* corpo com contorno, luz a esquerda e sombra a direita */
  circ(x, y - r - 10, r + 1, cont);
  ret(x - r - 1, y - r - 10, r * 2 + 2, r + 8, cont);
  circ(x, y - r - 10, r, corpo);
  ret(x - r, y - r - 10, r * 2, r + 7, corpo);
  elipse(x + r * 2 / 3, y - r - 4, r / 3, r * 2 / 3,
         escurecer(corpo, sombra_tipo ? 10 : 26));
  elipse(x - r / 2, y - r - 16, r / 3, r / 2, clarear(corpo, 18));
  /* barra ondulada animada */
  for (int i = -2; i <= 2; i++) {
    int oy = ((quadro / 6 + i + 2) % 2) * 3;
    circ(x + i * r / 2, y - 3 + oy, r / 3 + 1, cont);
    circ(x + i * r / 2, y - 4 + oy, r / 3, corpo);
  }
  if (rei) { /* coroa com joias e capa */
    triangulo(x - r, y - 6, x - r - 8, y + 6, x - 4, y + 2, COR(128, 36, 90));
    triangulo(x + r, y - 6, x + r + 8, y + 6, x + 4, y + 2, COR(150, 44, 104));
    ret(x - 13, y - r * 2 - 16, 26, 8, COR(214, 158, 32));
    ret(x - 13, y - r * 2 - 16, 26, 3, COR(255, 220, 110));
    for (int i = -1; i <= 1; i++) {
      triangulo(x + i * 9 - 4, y - r * 2 - 16, x + i * 9, y - r * 2 - 26,
                x + i * 9 + 4, y - r * 2 - 16, COR(255, 200, 50));
      circ(x + i * 9, y - r * 2 - 12, 2,
           i == 0 ? COR(230, 60, 90) : COR(80, 200, 255));
    }
    elipse(x, y - r - 1, 8, 5, COR(225, 232, 245)); /* barba do rei */
  }
  /* rosto */
  elipse(x - r / 2, y - r - 12, 3, 4, olho);
  elipse(x + r / 2, y - r - 12, 3, 4, olho);
  px(x - r / 2 - 1, y - r - 14, COR(255, 255, 255));
  px(x + r / 2 - 1, y - r - 14, COR(255, 255, 255));
  px(x - r / 2 + 1, y - r - 10, COR(255, 255, 255));
  px(x + r / 2 + 1, y - r - 10, COR(255, 255, 255));
  if (sombra_tipo) { /* sobrancelha brava + garras */
    linha_grossa(x - r / 2 - 4, y - r - 18, x - r / 2 + 3, y - r - 15, olho);
    linha_grossa(x + r / 2 + 4, y - r - 18, x + r / 2 - 3, y - r - 15, olho);
    for (int i = -1; i <= 1; i++)
      linha(x - r - 6, y - r + i * 3, x - r - 11, y - r + i * 4,
            COR(220, 200, 255));
  } else {
    elipse(x - r * 3 / 4, y - r - 6, 3, 2, COR(255, 180, 205)); /* bochecha */
    elipse(x + r * 3 / 4, y - r - 6, 3, 2, COR(255, 180, 205));
  }
  elipse(x, y - r - 4, 3, 4, sombra_tipo ? COR(255, 80, 120)
                                         : COR(96, 84, 150));
}
static void desenhar_inimigo(Inimigo *e) {
  int x = (int)e->x, y = (int)e->y;
  int flutua = (e->tipo == E_FANTASMA || e->tipo == E_SOMBRA ||
                e->tipo == E_CURANDEIRO || e->tipo == E_REI)
               ? (int)(sinf(quadro * 0.09f + e->col * 1.3f) * 3) : 0;
  y += flutua;
  sombra(e->x, centro_y(e->lin) + 2, e->tipo == E_REI ? 21 : 13);
  uint32_t cont = COR(18, 16, 40);
  switch (e->tipo) {
    case E_FANTASMA: case E_SOMBRA: case E_REI: {
      int r = e->tipo == E_REI ? 21 : 13;
      uint32_t corpo = e->tipo == E_SOMBRA ? COR(52, 44, 96) :
                       e->flash ? COR(255, 150, 150) : COR(242, 247, 255);
      desenhar_fantasma(x, y, r, corpo,
                        e->tipo == E_SOMBRA ? COR(255, 60, 70)
                                            : COR(38, 34, 78),
                        e->tipo == E_REI, e->tipo == E_SOMBRA);
      } break;
    case E_CAPACETE: {
      uint32_t cap = e->flash ? COR(255, 150, 150) : COR(242, 192, 52);
      if (e->estado == 0) { /* escondido: capacete com rebites */
        circ(x, y - 10, 14, cont);
        circ(x, y - 11, 13, cap);
        ret(x - 13, y - 11, 26, 7, cap);
        ret(x - 13, y - 11, 26, 3, clarear(cap, 44));
        ret(x - 16, y - 5, 32, 5, cont);
        ret(x - 15, y - 5, 30, 3, COR(186, 134, 32));
        circ(x - 8, y - 14, 1, COR(255, 244, 190));
        circ(x + 8, y - 14, 1, COR(255, 244, 190));
        circ(x, y - 20, 3, COR(255, 120, 70)); /* luzinha */
      } else {
        ret(x - 10, y - 23, 20, 18, cont);
        ret_grad(x - 9, y - 22, 18, 16, COR(130, 225, 120), COR(66, 160, 76));
        ret(x - 9, y - 12, 18, 3, COR(46, 110, 56));
        circ(x, y - 29, 12, cont);
        circ(x, y - 30, 11, cap);
        ret(x - 14, y - 32, 28, 5, COR(186, 134, 32));
        ret(x - 14, y - 32, 28, 2, clarear(cap, 40));
        elipse(x - 4, y - 25, 2, 3, COR(255, 255, 255));
        elipse(x + 4, y - 25, 2, 3, COR(255, 255, 255));
        elipse(x - 5, y - 25, 1, 2, COR(25, 25, 35));
        elipse(x + 3, y - 25, 1, 2, COR(25, 25, 35));
        px(x - 5, y - 27, COR(255, 255, 255));
        px(x + 3, y - 27, COR(255, 255, 255));
        linha_grossa(x - 19, y - 24, x - 8, y - 9, COR(150, 110, 70));
        triangulo(x - 22, y - 18, x - 12, y - 27, x - 10, y - 20,
                  COR(200, 215, 230)); /* picareta */
      }
      } break;
    case E_CANHAO: {
      uint32_t casco = e->flash ? COR(255, 150, 150) : COR(124, 134, 176);
      circ(x - 8, y - 4, 6, cont); circ(x + 8, y - 4, 6, cont);
      circ(x - 8, y - 4, 4, COR(70, 76, 112)); circ(x + 8, y - 4, 4, COR(70, 76, 112));
      circ(x - 8, y - 4, 2, COR(190, 200, 225)); circ(x + 8, y - 4, 2, COR(190, 200, 225));
      ret(x - 14, y - 28, 28, 23, cont);
      ret_grad(x - 13, y - 27, 26, 21, clarear(casco, 34), escurecer(casco, 40));
      ret(x - 13, y - 27, 26, 4, clarear(casco, 58));
      for (int i = 0; i < 3; i++) circ(x - 9 + i * 9, y - 10, 1, COR(220, 230, 250));
      ret(x - 28, y - 24, 17, 10, cont);           /* cano com aneis */
      ret_grad(x - 27, y - 23, 15, 8, COR(96, 104, 146), COR(52, 56, 92));
      ret(x - 22, y - 23, 3, 8, COR(140, 150, 190));
      ret(x - 16, y - 23, 3, 8, COR(140, 150, 190));
      circ(x - 28, y - 19, 5, COR(30, 30, 54));
      circ(x - 28, y - 19, 3, COR(255, 150, 90));
      circ(x + 5, y - 33, 9, cont);                /* olho sensor */
      circ(x + 5, y - 33, 8, COR(246, 248, 255));
      circ(x + 2, y - 33, 4, COR(220, 50, 60));
      circ(x + 2, y - 33, 2, COR(40, 20, 30));
      px(x + 1, y - 35, COR(255, 255, 255));
      } break;
    case E_ESPADA: {
      uint32_t arm = e->flash ? COR(255, 150, 150) : COR(64, 174, 204);
      ret(x - 10, y - 31, 20, 26, cont);
      ret_grad(x - 9, y - 30, 18, 24, clarear(arm, 36), escurecer(arm, 42));
      ret(x - 9, y - 30, 18, 5, clarear(arm, 62));
      losango(x, y - 18, 4, COR(230, 248, 255));
      ret(x - 9, y - 11, 18, 3, COR(34, 92, 128));
      circ(x + 11, y - 20, 7, cont);               /* escudo */
      circ(x + 11, y - 20, 6, COR(240, 200, 80));
      circ(x + 11, y - 20, 3, COR(200, 70, 70));
      circ(x, y - 39, 10, cont);
      circ(x, y - 39, 9, COR(222, 246, 255));
      ret(x - 9, y - 47, 18, 6, COR(32, 112, 152)); /* elmo */
      ret(x - 9, y - 47, 18, 2, COR(110, 200, 235));
      triangulo(x - 2, y - 47, x + 3, y - 56, x + 7, y - 47,
                COR(240, 90, 90));                  /* pluma */
      ret(x - 6, y - 40, 12, 3, COR(40, 60, 90));   /* visor */
      elipse(x - 3, y - 38, 2, 1, COR(150, 240, 255));
      elipse(x + 3, y - 38, 2, 1, COR(150, 240, 255));
      px(x - 3, y - 39, COR(255, 255, 255));
      px(x + 3, y - 39, COR(255, 255, 255));
      int ponta_y = e->estado ? y - 38 : y - 12;
      linha_grossa(x - 10, y - 24, x - 25, ponta_y, COR(160, 200, 225));
      linha(x - 10, y - 25, x - 25, ponta_y - 1, COR(255, 255, 255));
      ret(x - 13, y - 27, 4, 7, COR(240, 200, 80)); /* guarda */
      } break;
    case E_BOMBA: {
      uint32_t corpo = e->flash ? COR(255, 150, 150) : COR(74, 74, 100);
      circ(x, y - 17, 15, cont);
      circ(x, y - 17, 14, corpo);
      elipse(x - 5, y - 23, 5, 7, clarear(corpo, 44));
      ret(x - 5, y - 35, 10, 6, cont);
      ret(x - 4, y - 34, 8, 4, COR(158, 158, 178));
      linha(x, y - 35, x + 5, y - 42, COR(190, 150, 90)); /* pavio */
      int faisca = 2 + (quadro / 3) % 3;
      estrela4(x + 6, y - 43, faisca, COR(255, 205, 80));
      circ(x + 6, y - 43, 2, COR(255, 246, 200));
      circ(x - 5, y - 19, 3, COR(255, 255, 255));
      circ(x + 5, y - 19, 3, COR(255, 255, 255));
      circ(x - 6, y - 19, 2, COR(30, 26, 44));
      circ(x + 4, y - 19, 2, COR(30, 26, 44));
      ret(x - 4, y - 11, 9, 2, COR(240, 240, 250)); /* dentes */
      for (int i = 0; i < 3; i++) ret(x - 3 + i * 3, y - 11, 1, 2, cont);
      ret(x - 10, y - 4, 6, 4, cont); ret(x + 5, y - 4, 6, 4, cont);
      } break;
    case E_CURANDEIRO: {
      uint32_t corpo = e->flash ? COR(255, 150, 150) : COR(255, 196, 226);
      int asa = (quadro / 5) % 2;
      triangulo(x - 8, y - 30, x - 24, y - 38 - asa * 3, x - 10, y - 16,
                COR(240, 248, 255));
      triangulo(x + 8, y - 30, x + 24, y - 38 - asa * 3, x + 10, y - 16,
                COR(228, 240, 255));
      circ_contorno(x, y - 46, 7, COR(255, 220, 110)); /* aureola */
      circ_contorno(x, y - 46, 5, COR(255, 240, 170));
      circ(x, y - 27, 13, cont);
      circ(x, y - 27, 12, corpo);
      ret(x - 11, y - 27, 22, 19, cont);
      ret_grad(x - 10, y - 26, 20, 17, clarear(corpo, 16), COR(244, 140, 192));
      elipse(x, y - 36, 8, 7, COR(255, 228, 216));     /* rostinho */
      ret(x - 2, y - 33, 5, 13, COR(255, 255, 255));   /* cruz */
      ret(x - 6, y - 29, 13, 5, COR(255, 255, 255));
      elipse(x - 5, y - 38, 2, 3, COR(70, 36, 70));
      elipse(x + 5, y - 38, 2, 3, COR(70, 36, 70));
      px(x - 6, y - 40, COR(255, 255, 255));
      px(x + 4, y - 40, COR(255, 255, 255));
      elipse(x - 8, y - 34, 3, 2, COR(255, 160, 200));
      elipse(x + 8, y - 34, 3, 2, COR(255, 160, 200));
      if ((quadro / 14) % 2) estrela4(x + 14, y - 40, 3, COR(255, 240, 180));
      } break;
  }
  if (e->congela > 0) { /* bloco de gelo com brilho */
    ret_alpha(x - 17, y - 50, 34, 48, COR(170, 230, 255), 96);
    moldura(x - 17, y - 50, 34, 48, COR(220, 248, 255));
    linha(x - 12, y - 8, x + 2, y - 42, COR(255, 255, 255));
    estrela4(x + 10, y - 42, 3, COR(255, 255, 255));
  }
  /* HP numerico estilo Battle Network + barrinha quando ferido */
  if (estado == T_LUTA || estado == T_CUSTOM || estado == T_PAUSA) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", e->hp > 0 ? e->hp : 0);
    int topo = y - (e->tipo == E_REI ? 82 : 58);
    texto_contorno(x - largura_texto(buf, 1) / 2, topo, 1,
                   COR(255, 255, 255), COR(16, 14, 40), buf);
    if (e->hp < e->hp_max) {
      int w = e->tipo == E_REI ? 52 : 30;
      ret(x - w / 2 - 1, topo + 9, w + 2, 6, COR(16, 14, 40));
      ret(x - w / 2, topo + 10, w, 4, COR(52, 44, 84));
      ret(x - w / 2, topo + 10, w * (e->hp > 0 ? e->hp : 0) / e->hp_max, 4,
          COR(96, 255, 140));
      ret(x - w / 2, topo + 10, w * (e->hp > 0 ? e->hp : 0) / e->hp_max, 1,
          COR(210, 255, 220));
    }
  }
}

static void painel_texto(int x, int y, int w, int h) {
  ret_alpha(x + 3, y + 4, w, h, COR(2, 4, 20), 120);   /* sombra */
  ret_grad(x, y, w, h, COR(20, 34, 86), COR(8, 14, 48));
  moldura(x, y, w, h, COR(110, 230, 255));
  moldura(x + 2, y + 2, w - 4, h - 4, COR(44, 110, 180));
  cantos(x, y, w, h, 12, COR(190, 248, 255));
  ret_alpha(x + 3, y + 3, w - 6, 8, COR(140, 220, 255), 36); /* vidro */
}
static void barra(int x, int y, int w, int h, int valor, int maximo,
                  uint32_t cor) {
  ret(x - 1, y - 1, w + 2, h + 2, COR(12, 12, 36));
  ret(x, y, w, h, COR(40, 34, 70));
  int cheio = maximo > 0 ? w * valor / maximo : 0;
  if (cheio > w) cheio = w;
  if (cheio > 0) {
    ret_grad(x, y, cheio, h, clarear(cor, 46), escurecer(cor, 30));
    ret(x, y, cheio, 2, clarear(cor, 84));
  }
  for (int i = 15; i < w; i += 15) ret(x + i, y, 1, h, COR(16, 18, 46));
  moldura(x - 1, y - 1, w + 2, h + 2, COR(120, 200, 245));
}
/* icone de cada chip desenhado por codigo, centrado em (cx,cy) */
static void desenhar_icone_chip(int chip, int cx, int cy, int grande) {
  int s = grande ? 2 : 1;
  switch (chip) {
    case 0: /* canhao */
      ret(cx - 9 * s, cy - 3 * s, 13 * s, 6 * s, COR(90, 100, 150));
      ret(cx + 3 * s, cy - 4 * s, 7 * s, 8 * s, COR(60, 66, 110));
      circ(cx + 9 * s, cy, 3 * s, COR(34, 36, 62));
      circ(cx + 9 * s, cy, s, COR(255, 170, 90));
      ret(cx - 7 * s, cy + 3 * s, 8 * s, 3 * s, COR(60, 66, 110));
      break;
    case 1: /* espada larga */
      triangulo(cx - 8 * s, cy + 8 * s, cx + 9 * s, cy - 9 * s,
                cx + 4 * s, cy + 2 * s, COR(170, 225, 250));
      linha(cx - 8 * s, cy + 8 * s, cx + 9 * s, cy - 9 * s,
            COR(255, 255, 255));
      ret(cx - 9 * s, cy + 5 * s, 6 * s, 3 * s, COR(240, 190, 70));
      break;
    case 2: /* espada longa */
      triangulo(cx - 9 * s, cy + 9 * s, cx + 10 * s, cy - 10 * s,
                cx + 1 * s, cy + 3 * s, COR(200, 240, 255));
      linha(cx - 9 * s, cy + 9 * s, cx + 10 * s, cy - 10 * s,
            COR(255, 255, 255));
      ret(cx - 10 * s, cy + 6 * s, 5 * s, 3 * s, COR(240, 190, 70));
      break;
    case 3: /* bomba */
      circ(cx, cy + 2 * s, 7 * s, COR(70, 70, 96));
      elipse(cx - 2 * s, cy, 2 * s, 3 * s, COR(140, 140, 168));
      ret(cx - 2 * s, cy - 7 * s, 5 * s, 3 * s, COR(150, 150, 170));
      estrela4(cx + 5 * s, cy - 8 * s, 3 * s, COR(255, 205, 80));
      break;
    case 4: /* recupera */
      ret(cx - 2 * s, cy - 8 * s, 5 * s, 16 * s, COR(70, 210, 110));
      ret(cx - 8 * s, cy - 2 * s, 16 * s, 5 * s, COR(70, 210, 110));
      ret(cx - 2 * s, cy - 8 * s, 2 * s, 16 * s, COR(170, 255, 195));
      break;
    case 5: /* trovao */
      triangulo(cx + 3 * s, cy - 10 * s, cx - 6 * s, cy + 1 * s,
                cx, cy + 1 * s, COR(255, 220, 70));
      triangulo(cx, cy, cx - 3 * s, cy + 10 * s, cx + 7 * s, cy - 1 * s,
                COR(255, 190, 40));
      break;
    case 6: /* fogo */
      triangulo(cx, cy - 10 * s, cx - 7 * s, cy + 7 * s, cx + 7 * s,
                cy + 7 * s, COR(245, 110, 40));
      triangulo(cx + 2 * s, cy - 4 * s, cx - 4 * s, cy + 7 * s,
                cx + 5 * s, cy + 7 * s, COR(255, 190, 70));
      circ(cx, cy + 5 * s, 3 * s, COR(255, 240, 170));
      break;
    case 7: /* gelo */
      for (int a = 0; a < 3; a++) {
        float rad = a * 3.14159f / 3.0f;
        linha_grossa(cx - (int)(cosf(rad) * 9 * s),
                     cy - (int)(sinf(rad) * 9 * s),
                     cx + (int)(cosf(rad) * 9 * s),
                     cy + (int)(sinf(rad) * 9 * s), COR(140, 215, 250));
      }
      circ(cx, cy, 2 * s, COR(255, 255, 255));
      break;
    case 8: /* area */
      moldura(cx - 9 * s, cy - 7 * s, 18 * s, 14 * s, COR(70, 150, 240));
      ret(cx - 9 * s, cy - 7 * s, 9 * s, 14 * s, COR(70, 150, 240));
      triangulo(cx + 2 * s, cy - 4 * s, cx + 9 * s, cy, cx + 2 * s,
                cy + 4 * s, COR(255, 205, 80));
      break;
    case 9: /* escudo */
      triangulo(cx - 8 * s, cy - 8 * s, cx + 8 * s, cy - 8 * s, cx,
                cy + 10 * s, COR(90, 200, 245));
      triangulo(cx - 5 * s, cy - 6 * s, cx + 5 * s, cy - 6 * s, cx,
                cy + 6 * s, COR(190, 240, 255));
      losango(cx, cy - 1 * s, 3 * s, COR(255, 220, 110));
      break;
    case 10: /* missil */
      triangulo(cx - 9 * s, cy + 6 * s, cx + 6 * s, cy - 6 * s,
                cx + 9 * s, cy - 2 * s, COR(225, 232, 245));
      triangulo(cx + 5 * s, cy - 7 * s, cx + 10 * s, cy - 10 * s,
                cx + 9 * s, cy - 2 * s, COR(230, 80, 80));
      triangulo(cx - 9 * s, cy + 6 * s, cx - 11 * s, cy + 10 * s,
                cx - 4 * s, cy + 8 * s, COR(230, 80, 80));
      estrela4(cx - 10 * s, cy + 9 * s, 3 * s, COR(255, 200, 90));
      break;
    default: /* quebra */
      ret(cx - 2 * s, cy - 10 * s, 4 * s, 12 * s, COR(150, 110, 70));
      ret(cx - 8 * s, cy - 11 * s, 16 * s, 6 * s, COR(120, 128, 160));
      ret(cx - 8 * s, cy - 11 * s, 16 * s, 2 * s, COR(205, 215, 235));
      linha(cx - 6 * s, cy + 10 * s, cx, cy + 4 * s, COR(90, 80, 110));
      linha(cx, cy + 4 * s, cx + 6 * s, cy + 10 * s, COR(90, 80, 110));
      break;
  }
}
static void desenhar_hud(void) {
  char buf[80];
  painel_texto(4, 4, 392, 36);
  snprintf(buf, sizeof buf, "%s", PERSONAGENS[jogador].nome);
  texto_contorno(12, 9, 1, COR(255, 255, 255), COR(10, 14, 44), buf);
  snprintf(buf, sizeof buf, "HP %d/%d", j_hp, j_hp_max);
  texto_contorno(96, 9, 1,
                 j_hp > j_hp_max / 4 ? COR(190, 255, 205) : COR(255, 150, 150),
                 COR(10, 14, 44), buf);
  barra(12, 23, 146, 9, j_hp, j_hp_max,
        j_hp > j_hp_max / 4 ? COR(80, 235, 120) : COR(245, 80, 80));
  texto_contorno(168, 9, 1, COR(180, 235, 255), COR(10, 14, 44), "CHIPS");
  barra(168, 23, 82, 9, custom_medidor, 720,
        custom_medidor >= 720 ? COR(255, 220, 70) : COR(80, 195, 255));
  if (custom_medidor >= 720) {
    if ((quadro / 14) % 2) estrela4(258, 27, 5, COR(255, 240, 150));
    texto_contorno(202, 9, 1, COR(255, 235, 130), COR(10, 14, 44), "X!");
  }
  circ(272, 14, 5, COR(255, 205, 70));       /* moeda de pontos */
  circ(272, 14, 3, COR(255, 235, 150));
  snprintf(buf, sizeof buf, "%d", pontuacao);
  texto_contorno(281, 9, 1, COR(255, 235, 150), COR(10, 14, 44), buf);
  if (modo_infinito) snprintf(buf, sizeof buf, "INFINITO");
  else if (etapa == 0) snprintf(buf, sizeof buf, "FASE %d  FANTASMAS %d/%d",
                                 fase, abatidos_f, cota_fantasmas);
  else snprintf(buf, sizeof buf, "FASE %d  VÍRUS %d/%d",
                fase, abatidos_v, cota_virus);
  texto_contorno(392 - largura_texto(buf, 1) - 8, 24, 1, COR(190, 238, 255),
                 COR(10, 14, 44), buf);
  /* especial */
  barra(12, 48, 92, 8, especial_medidor, 100, COR(215, 115, 255));
  estrela4(16, 52, 4, especial_medidor >= 100 ? COR(255, 255, 255)
                                              : COR(235, 200, 255));
  texto_contorno(110, 46, 1,
                 especial_medidor >= 100 && (quadro / 14) % 2
                     ? COR(255, 240, 180) : COR(238, 198, 255),
                 COR(10, 14, 44), "Y ESPECIAL");
  /* fila de chips com icone */
  for (int i = 0; i < fila_n; i++) {
    int x = 248 + i * 29;
    int sobe = i == 0 ? 3 : 0;
    ret(x + 2, 45 - sobe, 26, 22, COR(6, 8, 30));
    ret_grad(x, 43 - sobe, 26, 22, COR(252, 247, 224), COR(232, 218, 178));
    ret(x, 43 - sobe, 26, 5, i == 0 ? COR(255, 190, 60) : COR(240, 170, 40));
    moldura(x, 43 - sobe, 26, 22, i == 0 ? COR(255, 240, 170)
                                         : COR(150, 118, 60));
    desenhar_icone_chip(fila_chips[i], x + 13, 56 - sobe, 0);
  }
  if (fila_n) {
    snprintf(buf, sizeof buf, "A - %s", CHIPS[fila_chips[0]].nome);
    texto_contorno(248, 69, 1, COR(255, 255, 255), COR(10, 14, 44), buf);
  }
  if (carregando && carga >= PERSONAGENS[jogador].carga_tempo)
    texto_contorno((int)j_x - 21, (int)j_y - 70, 1, COR(255, 242, 150),
                   COR(60, 40, 8), "CARGA!");
  if (aviso_timer > 0) {
    int w = largura_texto(aviso, 1) + 36;
    int x = (FB_W - w) / 2;
    painel_texto(x, 78, w, 20);
    triangulo(x + 6, 82, x + 14, 88, x + 6, 94, COR(255, 220, 110));
    triangulo(x + w - 6, 82, x + w - 14, 88, x + w - 6, 94,
              COR(255, 220, 110));
    texto_c(84, 1, COR(255, 255, 255), aviso);
  }
}
static void desenhar_efeitos(void) {
  for (int i = 0; i < 24; i++) if (efeitos[i].ativo) {
    Efeito *e = &efeitos[i];
    int t = e->max - e->vida;               /* idade */
    int x = (int)e->x, y = (int)e->y;
    switch (e->tipo) {
      case EF_ANEL:
        circ_contorno(x, y, 5 + t * 2, e->cor);
        circ_contorno(x, y, 3 + t * 2, COR(255, 255, 255));
        break;
      case EF_CORTE:
        for (int a = -70; a <= 60; a += 5) {
          float rad = a * 3.14159f / 180.0f;
          int rr = 14 + t * 2;
          px(x + (int)(cosf(rad) * rr), y + (int)(sinf(rad) * rr), e->cor);
          px(x + (int)(cosf(rad) * (rr - 3)),
             y + (int)(sinf(rad) * (rr - 3)), COR(255, 255, 255));
          px(x + (int)(cosf(rad) * (rr - 6)),
             y + (int)(sinf(rad) * (rr - 6)), escurecer(e->cor, 60));
        }
        break;
      case EF_RAIO:
        for (int j = 0; j < 5; j++) {
          int yy = y - 52 + j * 12;
          int xx = x + ((j % 2) ? 6 : -6);
          linha_grossa(xx, yy, x + ((j % 2) ? -6 : 6), yy + 12,
                       COR(255, 246, 180));
          linha(xx, yy, x + ((j % 2) ? -6 : 6), yy + 12, COR(255, 255, 255));
        }
        estrela4(x, y + 6, 7, COR(255, 240, 150));
        break;
      case EF_CRUZ:
        ret(x - 2, y - 6, 5, 13, e->cor);
        ret(x - 6, y - 2, 13, 5, e->cor);
        ret(x - 2, y - 6, 2, 13, COR(255, 255, 255));
        break;
      case EF_FLASH:
        ret_alpha(x - 20 - t * 2, y - 20 - t * 2, 40 + t * 4, 40 + t * 4,
                  e->cor, 60);
        estrela4(x, y, 10 + t, e->cor);
        circ(x, y, 6, COR(255, 255, 255));
        break;
    }
  }
  /* numeros de dano flutuantes */
  for (int i = 0; i < 24; i++) if (numeros[i].ativo) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", numeros[i].valor);
    int esc = numeros[i].valor >= 40 ? 2 : 1;
    uint32_t cor = numeros[i].vida < 10
                       ? escurecer(numeros[i].cor, (10 - numeros[i].vida) * 16)
                       : numeros[i].cor;
    texto_contorno((int)numeros[i].x - largura_texto(buf, esc) / 2,
                   (int)numeros[i].y, esc, cor, COR(14, 12, 36), buf);
  }
}
static void desenhar_tiro(Tiro *t) {
  int x = (int)t->x, y = (int)t->y;
  if (t->tipo == 4) { /* bomba em arco */
    circ(x, y, 8, COR(18, 16, 40));
    circ(x, y, 7, COR(74, 74, 100));
    elipse(x - 2, y - 3, 2, 3, COR(150, 150, 175));
    ret(x - 3, y - 11, 6, 4, COR(150, 150, 170));
    estrela4(x + 4, y - 12, 3 + (quadro / 3) % 2, COR(255, 205, 80));
  } else if (t->tipo == 6) { /* missil/nota guiada */
    circ_contorno(x, y, 8, COR(255, 210, 90));
    circ(x, y, 6, COR(255, 214, 100));
    circ(x, y, 3, COR(255, 255, 255));
    estrela4(x, y, 9, COR(255, 240, 180));
  } else if (t->tipo == 5) { /* fogo que perfura */
    int f = (quadro / 3) % 3;
    triangulo(x - 12, y, x + 4, y - 9 - f, x + 10, y, COR(245, 110, 40));
    triangulo(x - 12, y, x + 4, y + 9 + f, x + 10, y, COR(230, 80, 30));
    circ(x + 2, y, 7, COR(255, 160, 60));
    circ(x + 4, y, 4, COR(255, 235, 160));
  } else if (t->tipo == 7) { /* onda no chao */
    elipse(x, y + 18, 10, 5, COR(255, 200, 90));
    elipse(x, y + 17, 6, 3, COR(255, 240, 180));
    triangulo(x - 7, y + 18, x, y + 4, x + 7, y + 18, COR(255, 170, 70));
  } else {
    int r = t->tipo == 2 ? 8 : t->tipo == 3 ? 7 : 4;
    uint32_t cor = t->dono == 0 ? COR(140, 230, 255) : COR(255, 130, 130);
    if (t->tipo == 2) circ_contorno(x, y, r + 4 + (quadro / 3) % 3,
                                    COR(255, 235, 150));
    elipse(x, y, r + 4, r, escurecer(cor, 50));
    elipse(x + (t->dono == 0 ? 2 : -2), y, r, r - 1, cor);
    circ(x + (t->dono == 0 ? 3 : -3), y, r / 2, COR(255, 255, 255));
    estrela4(x, y, r + 3, clarear(cor, 60));
  }
}
static void desenhar_luta(void) {
  fundo_rede();
  /* tremor de impacto so no cenario, HUD fica firme */
  abalo_x = tremor ? (int)((quadro * 37) % (tremor * 2 + 1)) - tremor : 0;
  abalo_y = tremor ? (int)((quadro * 53) % 3) - 1 : 0;
  abalo_ativo = 1;
  desenhar_paineis();
  for (int k = 0; k < 6; k++) if (itens[k].ativo) {
    int x = centro_x(itens[k].col), y = centro_y(itens[k].lin) - 10;
    int sobe = (int)(sinf(quadro * 0.14f + k * 1.9f) * 3);
    sombra(x, centro_y(itens[k].lin) + 2, 10);
    if (itens[k].chip < 0) { /* fragmento de cura */
      losango(x, y + sobe, 8, COR(214, 70, 180));
      losango(x, y + sobe, 5, COR(255, 130, 225));
      losango(x - 2, y + sobe - 2, 2, COR(255, 235, 250));
      if ((quadro / 12 + k) % 2) estrela4(x + 9, y + sobe - 6, 3,
                                          COR(255, 220, 250));
    } else { /* chip no chao */
      ret(x - 10, y - 13 + sobe, 20, 18, COR(10, 10, 34));
      ret_grad(x - 9, y - 12 + sobe, 18, 16, COR(252, 247, 224),
               COR(230, 214, 170));
      ret(x - 9, y - 12 + sobe, 18, 5, COR(245, 175, 45));
      desenhar_icone_chip(itens[k].chip, x, y - 1 + sobe, 0);
    }
  }
  /* ordem por linha p/ profundidade */
  for (int l = 0; l < 3; l++) {
    if (j_lin == l && !(j_invuln > 0 && (quadro / 4) % 2))
      desenhar_personagem(jogador, j_x, j_y, 1, j_flash > 0,
                          carregando && carga >= PERSONAGENS[jogador].carga_tempo);
    for (int i = 0; i < 8; i++)
      if (inimigos[i].ativo && inimigos[i].lin == l) desenhar_inimigo(&inimigos[i]);
  }
  if (escudo_timer > 0) {
    ret_alpha((int)j_x - 24, (int)j_y - 56, 48, 58, COR(120, 225, 255), 42);
    for (int a = 0; a < 360; a += 8) {
      float rad = a * 3.14159f / 180.0f;
      int px2 = (int)(j_x + cosf(rad) * 24);
      int py2 = (int)(j_y - 27 + sinf(rad) * 29);
      ret(px2, py2, 2, 2, COR(170, 245, 255));
    }
    estrela4((int)j_x - 20, (int)j_y - 50, 4, COR(220, 250, 255));
  }
  for (int i = 0; i < 32; i++) if (tiros[i].ativo) desenhar_tiro(&tiros[i]);
  for (int i = 0; i < 96; i++) if (particulas[i].ativo) {
    int px2 = (int)particulas[i].x, py2 = (int)particulas[i].y;
    if (particulas[i].vida > 14) estrela4(px2, py2, 3, particulas[i].cor);
    else ret(px2, py2, 3, 3, particulas[i].cor);
  }
  desenhar_efeitos();
  abalo_ativo = 0;
  desenhar_hud();
  /* faixa de abertura da fase / virada de etapa */
  if (faixa_timer > 0) {
    int idade = 85 - faixa_timer;
    int deslize = idade < 10 ? (10 - idade) * 14
                  : faixa_timer < 12 ? (12 - faixa_timer) * 14 : 0;
    ret_alpha(0, 102, FB_W, 36, COR(6, 10, 40), 205);
    ret(0, 102, FB_W, 2, COR(110, 230, 255));
    ret(0, 136, FB_W, 2, COR(110, 230, 255));
    for (int i = 0; i < 10; i++)
      triangulo(i * 44 - 10 + (quadro * 2) % 44, 104, i * 44 + 8 +
                (quadro * 2) % 44, 104, i * 44 - 2 + (quadro * 2) % 44,
                112, COR(40, 110, 190));
    texto_contorno((FB_W - largura_texto(faixa_txt, 3)) / 2 - deslize, 108, 3,
                   COR(255, 240, 170), COR(30, 20, 70), faixa_txt);
  }
}
static void desenhar_logo(int cy) {
  /* emblema fantasma atras do nome */
  desenhar_fantasma(200, cy + 46, 17, COR(52, 84, 160), COR(120, 220, 255),
                    0, 0);
  texto_contorno((FB_W - largura_texto("REDE FANTASMA", 3)) / 2 + 3, cy + 3, 3,
                 COR(90, 40, 170), COR(20, 12, 54), "REDE FANTASMA");
  texto_contorno((FB_W - largura_texto("REDE FANTASMA", 3)) / 2, cy, 3,
                 COR(175, 242, 255), COR(16, 30, 84), "REDE FANTASMA");
  texto_contorno((FB_W - largura_texto("CAÇA-VÍRUS", 2)) / 2, cy + 30, 2,
                 COR(255, 232, 120), COR(70, 44, 8), "CAÇA-VÍRUS");
}
static void desenhar_titulo(void) {
  fundo_rede();
  desenhar_paineis();
  painel_texto(52, 10, 296, 82);
  desenhar_logo(22);
  texto_c(76, 1, COR(205, 230, 255), "BATALHA EM GRADE COM CHIPS");
  /* lutadores e fantasmas emoldurando o menu */
  desenhar_personagem(0, 42, 196, 1, 0, 0);
  desenhar_personagem(1, 358, 196, 1, 0, 0);
  Inimigo g; memset(&g, 0, sizeof g);
  g.ativo = 1; g.tipo = E_FANTASMA; g.hp = g.hp_max = 40;
  g.col = 0; g.lin = 0; g.x = 42; g.y = 134;
  desenhar_inimigo(&g);
  g.x = 358; desenhar_inimigo(&g);
  painel_texto(88, 128, 224, 84);
  static const char *opcoes[3] = {"NOVO JOGO - 5 FASES", "MODO INFINITO",
                                  "COMO JOGAR"};
  for (int i = 0; i < 3; i++) {
    int y = 140 + i * 24;
    if (i == menu_sel) {
      ret_grad(98, y - 5, 204, 19, COR(46, 90, 180), COR(24, 48, 120));
      cantos(98, y - 5, 204, 19, 8, COR(255, 232, 120));
      triangulo(108 + (quadro / 8) % 3, y, 116 + (quadro / 8) % 3, y + 4,
                108 + (quadro / 8) % 3, y + 8, COR(255, 232, 120));
    }
    texto_c(y, 1, i == menu_sel ? COR(255, 255, 255) : COR(165, 198, 235),
            opcoes[i]);
  }
  char buf[56];
  snprintf(buf, sizeof buf, "RECORDE %d   BY DARKNESSMETAL7", recorde);
  texto_c_contorno(224, 1, COR(255, 235, 150), COR(10, 14, 44), buf);
}
static void desenhar_selecao(void) {
  fundo_rede();
  texto_c_contorno(12, 2, COR(175, 242, 255), COR(16, 30, 84),
                   "ESCOLHA SEU LUTADOR");
  for (int i = 0; i < 8; i++) {
    int x = 14 + (i % 4) * 94, y = 40 + (i / 4) * 84;
    if (i < 7 && i == pers_sel) {
      ret_alpha(x - 4, y - 4, 92, 84, COR(255, 220, 110), 70);
      painel_texto(x - 2, y - 2, 88, 80);
      cantos(x - 5, y - 5, 94, 86, 12, COR(255, 236, 150));
    } else {
      ret_grad(x, y, 84, 76, COR(22, 38, 92), COR(10, 18, 54));
      moldura(x, y, 84, 76, COR(52, 110, 180));
    }
    if (i == 7) { /* cartao emblema */
      desenhar_fantasma(x + 42, y + 52, 15, COR(70, 110, 190),
                        COR(150, 230, 255), 0, 0);
      texto_contorno(x + 42 - largura_texto("7 LUTADORES", 1) / 2, y + 62, 1,
                     COR(190, 238, 255), COR(10, 14, 44), "7 LUTADORES");
      continue;
    }
    elipse(x + 42, y + 62, 26, 6, COR(16, 40, 96));
    elipse(x + 42, y + 62, 19, 4, COR(30, 72, 150));
    desenhar_personagem(i, x + 42, y + 60, 1, 0, 0);
    int w = largura_texto(PERSONAGENS[i].nome, 1);
    texto_contorno(x + 42 - w / 2, y + 66, 1,
                   i == pers_sel ? COR(255, 236, 150) : COR(214, 234, 255),
                   COR(10, 14, 44), PERSONAGENS[i].nome);
  }
  /* ficha do lutador com barras de atributo */
  const Personagem *p = &PERSONAGENS[pers_sel];
  painel_texto(14, 208, 372, 28);
  char buf[64];
  snprintf(buf, sizeof buf, "%s - %s", p->nome, p->titulo);
  texto_contorno(24, 213, 1, COR(255, 255, 255), COR(10, 14, 44), buf);
  snprintf(buf, sizeof buf, "ESPECIAL: %s", p->especial);
  texto_contorno(24, 225, 1, COR(238, 198, 255), COR(10, 14, 44), buf);
  texto(228, 213, 1, COR(190, 255, 205), "HP");
  barra(252, 212, 62, 7, p->hp, 650, COR(80, 235, 120));
  texto(222, 225, 1, COR(255, 220, 150), "FORÇA");
  barra(262, 224, 52, 7, p->carga_dano, 80, COR(255, 190, 80));
  texto(322, 213, 1, COR(170, 230, 255), "VEL");
  barra(348, 212, 30, 7, 13 - p->velocidade, 7, COR(110, 215, 255));
}
static void desenhar_ajuda(void) {
  fundo_rede();
  desenhar_paineis();
  painel_texto(24, 12, 352, 216);
  texto_c_contorno(22, 2, COR(175, 242, 255), COR(16, 30, 84), "COMO JOGAR");
  static const char *linhas[] = {
    "MOVA NOS PAINÉIS AZUIS COM O DIRECIONAL",
    "B: BUSTER - SEGURE P/ TIRO CARREGADO",
    "A: USA O CHIP DA FRENTE DA FILA",
    "X: TELA DE CHIPS QUANDO A BARRA ENCHER",
    "   ESCOLHA CHIPS DE MESMO CÓDIGO/NOME",
    "Y: ESPECIAL QUANDO A BARRA ROXA ENCHER",
    "L/R: GIRA A FILA DE CHIPS",
    "CACE FANTASMAS, DEPOIS OS VÍRUS",
    "SOMBRA SÓ CAI P/ ESPADA, GARRA OU FOICE",
    "CHIPS E FRAGMENTOS SURGEM NOS SEUS PAINÉIS",
    "PAINEL RACHADO VIRA BURACO - CUIDADO!",
    "START: PAUSA",
  };
  for (int i = 0; i < 12; i++) {
    losango(42, 58 + i * 13, 3, COR(110, 230, 255));
    texto(54, 55 + i * 13, 1, COR(232, 244, 255), linhas[i]);
  }
  if ((quadro / 22) % 2)
    texto_c(212, 1, COR(255, 236, 150), "APERTE A OU B PARA VOLTAR");
}
static void desenhar_custom(void) {
  desenhar_luta();
  ret_alpha(0, 0, FB_W, FB_H, COR(4, 8, 34), 178);
  painel_texto(30, 22, 340, 196);
  texto_c_contorno(34, 2, COR(175, 242, 255), COR(16, 30, 84),
                   "TELA DE CHIPS");
  texto_c(60, 1, COR(214, 234, 255),
          "MESMO CÓDIGO, MESMO NOME OU * - A MARCA");
  int marcados = 0;
  for (int i = 0; i < 5; i++) if (mao_sel[i]) marcados++;
  for (int i = 0; i < 5; i++) {
    int x = 50 + i * 62, y = 84 - (mao_sel[i] ? 6 : 0);
    int valido = mao_sel[i] || selecao_valida(i);
    ret(x + 3, y + 4, 52, 84, COR(4, 6, 24));
    ret_grad(x, y, 52, 84, mao_sel[i] ? COR(255, 246, 196)
                                       : COR(250, 244, 218),
             mao_sel[i] ? COR(244, 214, 140) : COR(226, 210, 168));
    ret_grad(x, y, 52, 15, COR(255, 196, 80), COR(232, 158, 36));
    moldura(x, y, 52, 84, mao_sel[i] ? COR(255, 220, 110)
                                     : COR(150, 118, 60));
    /* selo do codigo */
    circ(x + 26, y + 8, 8, COR(120, 80, 20));
    circ(x + 26, y + 8, 7, COR(255, 240, 190));
    char codigo[2] = {mao_codigo[i] == 5 ? '*' : (char)('A' + mao_codigo[i]), 0};
    texto(x + 24, y + 5, 1, COR(96, 62, 12), codigo);
    desenhar_icone_chip(mao_chip[i], x + 26, y + 38, 1);
    char nome[24]; snprintf(nome, sizeof nome, "%s", CHIPS[mao_chip[i]].nome);
    char *espaco = strchr(nome, ' ');
    if (espaco) {
      *espaco = 0;
      texto(x + 26 - largura_texto(nome, 1) / 2, y + 52, 1,
            COR(42, 36, 72), nome);
      texto(x + 26 - largura_texto(espaco + 1, 1) / 2, y + 63, 1,
            COR(42, 36, 72), espaco + 1);
    } else texto(x + 26 - largura_texto(nome, 1) / 2, y + 57, 1,
                 COR(42, 36, 72), nome);
    char buf[16];
    if (CHIPS[mao_chip[i]].dano)
      snprintf(buf, sizeof buf, "%d", CHIPS[mao_chip[i]].dano);
    else snprintf(buf, sizeof buf, "APOIO");
    texto_contorno(x + 26 - largura_texto(buf, 1) / 2, y + 74, 1,
                   COR(205, 70, 45), COR(255, 244, 214), buf);
    if (!valido) { /* incompativel com a selecao: escurece com X */
      ret_alpha(x, y, 52, 84, COR(30, 30, 54), 128);
      linha_grossa(x + 10, y + 24, x + 42, y + 56, COR(255, 110, 110));
      linha_grossa(x + 42, y + 24, x + 10, y + 56, COR(255, 110, 110));
    }
    if (mao_sel[i]) { /* marca de escolhido */
      circ(x + 46, y + 4, 8, COR(46, 170, 84));
      circ(x + 46, y + 4, 7, COR(96, 235, 140));
      linha_grossa(x + 42, y + 4, x + 45, y + 8, COR(255, 255, 255));
      linha_grossa(x + 45, y + 8, x + 51, y - 1, COR(255, 255, 255));
    }
    if (i == mao_cursor) {
      int p = (quadro / 6) % 2;
      cantos(x - 4 - p, y - 4 - p, 60 + p * 2, 92 + p * 2, 12,
             COR(255, 236, 150));
      triangulo(x + 20, y - 12 - p * 2, x + 32, y - 12 - p * 2, x + 26,
                y - 5 - p * 2, COR(255, 236, 150));
    }
  }
  char buf[64];
  snprintf(buf, sizeof buf, "CHIPS NA FILA: %d", marcados);
  texto_c(178, 1, COR(190, 238, 255), buf);
  if ((quadro / 20) % 2)
    texto_c_contorno(194, 1, COR(255, 255, 255), COR(10, 14, 44),
                     "START: CONFIRMAR E LUTAR!");
}
static void desenhar_fim(void) {
  fundo_rede();
  desenhar_paineis();
  if (vitoria) {
    for (int i = 0; i < 26; i++) { /* confete de dados */
      int x = (i * 61 + quadro * (1 + i % 3)) % FB_W;
      int y = (i * 47 + quadro * 2) % 150;
      ret(x, y, 4, 3, i % 3 == 0 ? COR(255, 220, 110)
                      : i % 3 == 1 ? COR(140, 240, 255) : COR(255, 160, 220));
    }
  }
  painel_texto(56, 40, 288, 148);
  if (vitoria) {
    texto_c_contorno(54, 3, COR(255, 236, 130), COR(80, 52, 8), "VITÓRIA!");
    texto_c(92, 1, COR(232, 244, 255), "A REDE ESTÁ LIMPA DE NOVO!");
    elipse(200, 166, 34, 7, COR(24, 56, 120));
    desenhar_personagem(jogador, 200, 164, 1, 0, 0);
    estrela4(148, 120, 6, COR(255, 240, 170));
    estrela4(252, 112, 5, COR(190, 245, 255));
  } else {
    texto_c_contorno(54, 3, COR(255, 130, 130), COR(70, 16, 30), "DELETADO...");
    texto_c(92, 1, COR(232, 244, 255), "SEU LUTADOR CAIU NA REDE");
    desenhar_fantasma(200, 158, 18, COR(120, 130, 190), COR(50, 50, 96), 0, 0);
  }
  char buf[64];
  snprintf(buf, sizeof buf, "PONTOS %d   RECORDE %d", pontuacao, recorde);
  texto_c_contorno(196, 1, COR(255, 235, 150), COR(10, 14, 44), buf);
  if ((quadro / 24) % 2)
    texto_c_contorno(218, 1, COR(255, 255, 255), COR(10, 14, 44),
                     "APERTE A PARA O TÍTULO");
}


/* ---------- fluxo principal ---------- */
int motor_iniciar(const char *dir) {
  if (dir) snprintf(dir_save, sizeof dir_save, "%s", dir);
  else dir_save[0] = 0;
  carregar();
  estado = T_TITULO; menu_sel = 0; pers_sel = 0; jogador = 0;
  j_hp = j_hp_max = PERSONAGENS[0].hp;
  memset(&ant, 0, sizeof ant);
  musica_pedida = 0;
  return 0;
}
void motor_frame(Entrada in) {
  quadro++;
  if (aviso_timer > 0) aviso_timer--;
  switch (estado) {
    case T_TITULO:
      if (in.baixo && !ant.baixo) { menu_sel = (menu_sel + 1) % 3; som(0); }
      if (in.cima && !ant.cima) { menu_sel = (menu_sel + 2) % 3; som(0); }
      if ((in.a && !ant.a) || (in.start && !ant.start)) {
        som(7);
        if (menu_sel == 2) estado = T_AJUDA;
        else { modo_infinito = menu_sel == 1; estado = T_SELECAO; }
      }
      desenhar_titulo();
      break;
    case T_AJUDA:
      if ((in.a && !ant.a) || (in.b && !ant.b) || (in.select && !ant.select))
        estado = T_TITULO;
      desenhar_ajuda();
      break;
    case T_SELECAO:
      if (in.dir && !ant.dir) pers_sel = (pers_sel + 1) % 7;
      if (in.esq && !ant.esq) pers_sel = (pers_sel + 6) % 7;
      if (in.baixo && !ant.baixo) pers_sel = (pers_sel + 4) % 7;
      if (in.cima && !ant.cima) pers_sel = (pers_sel + 3) % 7;
      if (in.select && !ant.select) estado = T_TITULO;
      if ((in.a && !ant.a) || (in.start && !ant.start)) { som(7); iniciar_jogo(); }
      if (estado == T_SELECAO) desenhar_selecao();
      else desenhar_luta();
      break;
    case T_LUTA:
      atualizar_luta(in);
      desenhar_luta();
      break;
    case T_CUSTOM:
      if (in.dir && !ant.dir) mao_cursor = (mao_cursor + 1) % 5;
      if (in.esq && !ant.esq) mao_cursor = (mao_cursor + 4) % 5;
      if (in.a && !ant.a) {
        if (mao_sel[mao_cursor]) mao_sel[mao_cursor] = 0;
        else if (selecao_valida(mao_cursor)) { mao_sel[mao_cursor] = 1; som(7); }
        else { avisar("CODIGO DIFERENTE!"); som(8); }
      }
      if (in.start && !ant.start) confirmar_custom();
      if (estado == T_CUSTOM) desenhar_custom();
      else desenhar_luta();
      break;
    case T_PAUSA:
      desenhar_luta();
      ret_alpha(0, 0, FB_W, FB_H, COR(4, 8, 34), 150);
      painel_texto(104, 78, 192, 88);
      texto_c_contorno(90, 2, COR(255, 255, 255), COR(16, 30, 84), "PAUSA");
      ret(186, 112, 6, 16, COR(255, 236, 150));
      ret(198, 112, 6, 16, COR(255, 236, 150));
      texto_c(136, 1, COR(214, 234, 255), "START: CONTINUAR");
      texto_c(150, 1, COR(255, 190, 190), "SELECT: DESISTIR");
      if (in.start && !ant.start) estado = T_LUTA;
      if (in.select && !ant.select) { estado = T_TITULO; musica_pedida = 0; }
      break;
    case T_FIM:
      fim_timer++;
      desenhar_fim();
      if (fim_timer > 40 && ((in.a && !ant.a) || (in.start && !ant.start)))
        estado = T_TITULO;
      break;
  }
  /* status da tela de baixo */
  if (estado == T_LUTA || estado == T_CUSTOM || estado == T_PAUSA)
    snprintf(status_txt, sizeof status_txt,
             "%s\nHP %d/%d  PONTOS %d\nB buster (segure p/ carga)\n"
             "A chip  X tela de chips  Y especial\nL/R gira chips  START pausa",
             PERSONAGENS[jogador].nome, j_hp, j_hp_max, pontuacao);
  else
    snprintf(status_txt, sizeof status_txt,
             "REDE FANTASMA - CAÇA-VÍRUS\nBy DarknessMetal7\n"
             "7 lutadores - 5 fases - infinito\nRecorde: %d", recorde);
  ant = in;
}
uint32_t *motor_fb(void) { return fb; }
const char *motor_status(void) { return status_txt; }
int motor_musica_pedido(void) {
  int m = musica_pedida; musica_pedida = -1; return m;
}
int motor_som_pedido(void) {
  if (!som_n) return -1;
  int s = som_fila[0];
  for (int i = 1; i < som_n; i++) som_fila[i - 1] = som_fila[i];
  som_n--; return s;
}
void motor_debug(char *buf, int cap) {
  snprintf(buf, cap,
           "estado=%d fase=%d etapa=%d hp=%d pontos=%d vivos=%d "
           "abat_f=%d abat_v=%d fila=%d custom=%d especial=%d pers=%d",
           estado, fase, etapa, j_hp, pontuacao, inimigos_vivos(),
           abatidos_f, abatidos_v, fila_n, custom_medidor,
           especial_medidor, jogador);
}
