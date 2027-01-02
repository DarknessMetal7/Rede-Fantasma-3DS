/* Rede Fantasma - Caçador de Virus: motor original em pt-BR.
   Batalha em grade 6x3 fiel ao estilo Battle Network: paineis
   azuis/vermelhos, mover painel a painel, buster com carga,
   medidor de chips com tela de selecao e codigos, roubo de area, paineis
   rachados/buraco/lava, chips que surgem na arena, ondas de
   fantasmas e depois virus (como no homebrew de caca-fantasmas),
   modo infinito e pontuacao. 6 personagens jogaveis originais.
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
    else if (ch == '=') { /* ajuda: "SEM DANO NA FASE = BONUS..."
                             sem glifo, o = saia em branco */
      ret(cx + esc, y + 2 * esc, 3 * esc, esc, c);
      ret(cx + esc, y + 4 * esc, 3 * esc, esc, c); }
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
enum { T_TITULO, T_AJUDA, T_SELECAO, T_LUTA, T_CUSTOM, T_PAUSA, T_FIM,
       T_LOJA };
enum { P_NORMAL, P_RACHADO, P_BURACO, P_LAVA, P_GELO };
enum { E_FANTASMA, E_SOMBRA, E_CAPACETE, E_CANHAO, E_ESPADA, E_BOMBA,
       E_CURANDEIRO, E_ARANHA, E_EXPLOSIVO, E_LADRAO, E_INVOCADOR, E_REI };
#define TOTAL_CHIPS 48
#define TOTAL_FASES 8
#define VALOR_MAX_SAVE 9999999 /* teto de moedas/recorde no save */

typedef struct {
  const char *nome, *titulo, *especial;
  int hp, velocidade, buster, carga_dano, carga_tempo;
  uint32_t cor, cor2, pele, cabelo;
  int visual; /* 0 darkness 1 batuta 2 nuscas 3 piu 4 mushi 5 alex */
} Personagem;
static const Personagem PERSONAGENS[6] = {
 {"DARKNESS", "GARRAS DAS TREVAS", "GARRAS SOMBRIAS", 450, 7, 5, 55, 45,
  COR(60, 30, 110), COR(160, 60, 220), COR(240, 205, 180), COR(90, 40, 160), 0},
 {"BATUTA", "PUNHO SÍSMICO", "ONDA SÍSMICA", 650, 12, 8, 80, 70,
  COR(35, 35, 40), COR(220, 90, 40), COR(235, 195, 165), COR(30, 25, 25), 1},
 {"NUSCAS", "CURTO-CIRCUITO", "APAGÃO TOTAL", 420, 6, 5, 45, 35,
  COR(40, 110, 60), COR(120, 230, 140), COR(240, 210, 185), COR(45, 35, 30), 2},
 {"PIU", "RITMO DA REDE", "NOTAS GUIADAS", 430, 7, 5, 50, 45,
  COR(35, 80, 200), COR(255, 210, 60), COR(240, 205, 180), COR(30, 25, 25), 3},
 {"MUSHI", "JUDÔ DIGITAL", "ARREMESSO FATAL", 580, 10, 7, 70, 60,
  COR(190, 40, 45), COR(255, 150, 90), COR(235, 195, 165), COR(60, 55, 55), 4},
 {"ALEX", "SOMBRA VELOZ", "ATAQUE PELAS COSTAS", 440, 6, 6, 50, 40,
  COR(25, 25, 35), COR(70, 160, 255), COR(240, 205, 180), COR(20, 20, 25), 5},
};

/* Catalogo de chips: ideias classicas do genero (canhao, espada,
   bomba, cura, raio, fogo, gelo, area, escudo, missil, quebra,
   vento, veneno, painel, invocacao, suporte...), com nomes, arte e
   textos 100% nossos. preco 0 = ja vem na pasta; so_loja = nao cai
   em batalha, so comprando com Moedas de Dados. codigo 0..4 = A..E,
   5 = *. desc: duas linhas curtas p/ a loja. */
typedef struct {
  const char *nome; int dano, preco, codigo, so_loja; const char *desc;
} ChipDef;
static const ChipDef CHIPS[TOTAL_CHIPS] = {
 {"CANHÃO", 40, 0, 0, 0, "TIRO FORTE NA LINHA\nDA FRENTE"},
 {"ESPADA LARGA", 80, 0, 1, 0, "CORTE NA COLUNA\nDA FRENTE, 3 LINHAS"},
 {"ESPADA LONGA", 80, 0, 2, 0, "CORTE DE 2 PAINÉIS\nNA SUA LINHA"},
 {"BOMBA", 60, 0, 3, 0, "BOMBA EM ARCO QUE\nEXPLODE EM CRUZ"},
 {"RECUPERA", 0, 0, 4, 0, "RECUPERA 80 DE HP"},
 {"TROVÃO", 50, 0, 0, 0, "RAIO EM TODOS OS\nINIMIGOS DA TELA"},
 {"FOGO", 70, 0, 1, 0, "CHAMA QUE PERFURA\nA LINHA INTEIRA"},
 {"GELO", 60, 0, 2, 0, "CONGELA TODOS OS\nINIMIGOS UM POUCO"},
 {"ÁREA", 0, 0, 5, 0, "ROUBA 1 COLUNA DO\nLADO INIMIGO"},
 {"ESCUDO", 0, 0, 3, 0, "ESCUDO QUE BLOQUEIA\nDANO POR UM TEMPO"},
 {"MÍSSIL", 50, 0, 4, 0, "MÍSSIL GUIADO NO\nINIMIGO MAIS FORTE"},
 {"QUEBRA", 90, 0, 0, 0, "MARRETA QUE RACHA\nO PAINEL DO ALVO"},
 {"CANHÃO DUPLO", 35, 300, 1, 0, "DOIS TIROS DE CANHÃO\nEM SEQUÊNCIA"},
 {"CANHÃO PESADO", 120, 900, 2, 0, "TIRO GIGANTE E LENTO\nDE DANO BRUTAL"},
 {"ESPADA CURTA", 60, 250, 3, 0, "CORTE RÁPIDO NA FRENTE\nE PASSO PROTEGIDO"},
 {"ESPADA CRUZ", 90, 700, 4, 0, "CORTE EM CRUZ NO\nPAINEL DA FRENTE"},
 {"LÂMINA SOMBRIA", 110, 1200, 0, 1, "LÂMINA DAS TREVAS EM\n2 COLUNAS, 3 LINHAS"},
 {"BOMBA GRANDE", 100, 600, 1, 0, "BOMBÃO EM ARCO COM\nEXPLOSÃO MAIOR"},
 {"MINA OCULTA", 90, 500, 2, 0, "MINA NO PAINEL INIMIGO\nEXPLODE AO PISAR"},
 {"RECUPERA+", 0, 650, 3, 0, "RECUPERA 180 DE HP"},
 {"CURA TOTAL", 0, 2500, 5, 1, "RECUPERA TODO O HP\nDE UMA VEZ"},
 {"RAIO CADEIA", 70, 800, 4, 0, "RAIO EM TODOS E\nATORDOA UM POUCO"},
 {"CHUVA DE RAIOS", 40, 900, 0, 0, "3 RAIOS CAEM EM\nINIMIGOS SORTEADOS"},
 {"BOLA DE FOGO", 90, 700, 1, 0, "BOLA QUE PERFURA E\nDEIXA LAVA NO ALVO"},
 {"PAREDE DE FOGO", 80, 850, 2, 0, "PAREDE DE CHAMAS NA\nCOLUNA INIMIGA"},
 {"ESTACA DE GELO", 80, 550, 3, 0, "ESTACA QUE CONGELA\nQUEM ACERTAR"},
 {"NEVASCA", 70, 1100, 4, 0, "GELO EM TODOS COM\nCONGELAMENTO LONGO"},
 {"ÁREA DUPLA", 0, 1400, 5, 1, "ROUBA 2 COLUNAS DO\nLADO INIMIGO"},
 {"BARREIRA", 0, 600, 0, 0, "BARREIRA QUE ABSORVE\n120 DE DANO"},
 {"ESPELHO", 0, 1000, 1, 0, "DEVOLVE O DANO QUE\nVOCÊ RECEBER"},
 {"MÍSSIL TRIPLO", 40, 1100, 2, 0, "3 MÍSSEIS GUIADOS\nNOS INIMIGOS"},
 {"QUEBRA TOTAL", 130, 1300, 3, 0, "MARRETADA QUE IGNORA\nCAPACETE E RACHA"},
 {"VENTO CORTE", 60, 450, 4, 0, "VENTO NA LINHA QUE\nEMPURRA O INIMIGO"},
 {"FURACÃO", 80, 950, 0, 0, "PUXA TODOS PRA FRENTE\nCOM DANO"},
 {"NUVEM TÓXICA", 30, 700, 1, 0, "VENENO EM TODOS:\nDANO AOS POUCOS"},
 {"DRENO VITAL", 70, 800, 2, 0, "DRENA O DA FRENTE E\nCURA METADE DO DANO"},
 {"PAINEL LAVA", 50, 750, 3, 0, "COLUNA INIMIGA VIRA\nLAVA QUE QUEIMA"},
 {"PAINEL GELO", 40, 500, 4, 0, "PAINÉIS INIMIGOS\nVIRAM GELO ESCORREGADIO"},
 {"REPARO", 0, 400, 5, 0, "CONSERTA OS PAINÉIS\nE CURA 50 DE HP"},
 {"FANTASMA ALIADO", 60, 1200, 0, 0, "INVOCA FANTASMA QUE\nATIRA POR VOCÊ"},
 {"GOLEM DE DADOS", 150, 1600, 1, 1, "GOLEM ESMAGA A COLUNA\nDA FRENTE INTEIRA"},
 {"TORRE VIGIA", 0, 900, 2, 0, "TORRE QUE ATIRA\nSOZINHA POR UM TEMPO"},
 {"BUSTER TURBO", 0, 800, 3, 0, "BUSTER COM DANO\nDOBRADO POR UM TEMPO"},
 {"PASSO RÁPIDO", 0, 500, 4, 0, "MOVER BEM MAIS RÁPIDO\nPOR UM TEMPO"},
 {"RELÓGIO PARADO", 0, 1500, 5, 1, "PARA TODOS E ENCHE\nA BARRA DE CHIPS"},
 {"METEOROS", 50, 1800, 0, 1, "5 METEOROS CAEM NOS\nINIMIGOS DA TELA"},
 {"ECO DE CHIP", 0, 1000, 5, 0, "REPETE O ÚLTIMO CHIP\nQUE VOCÊ USOU"},
 {"ÍMÃ MOEDAS", 30, 600, 1, 0, "ATRAI 50 MOEDAS DE\nDADOS E FERE TODOS"},
};
/* cenarios: nome + paleta do fundo (fases 6, 7 e 8 sao novos) */
typedef struct {
  const char *nome; uint32_t topo, base, brilho, circuito, chuva;
} Cenario;
static const Cenario CENARIOS[TOTAL_FASES] = {
 {"BECO DE DADOS", COR(6,10,38), COR(16,26,78), COR(19,40,98),
  COR(40,110,190), COR(90,210,255)},
 {"FORNALHA BINÁRIA", COR(34,8,10), COR(84,26,16), COR(110,40,20),
  COR(230,120,50), COR(255,170,80)},
 {"LAGO CONGELADO", COR(4,24,44), COR(14,58,96), COR(24,84,128),
  COR(110,220,250), COR(190,245,255)},
 {"FLORESTA DE CIRCUITOS", COR(4,28,18), COR(12,62,38), COR(18,84,50),
  COR(70,220,130), COR(150,255,190)},
 {"CEMITÉRIO DIGITAL", COR(20,10,44), COR(48,28,86), COR(64,40,110),
  COR(170,120,255), COR(210,180,255)},
 {"PORTO NEON", COR(26,6,40), COR(70,16,84), COR(96,26,110),
  COR(255,90,200), COR(255,160,225)},
 {"DESERTO DE SILÍCIO", COR(44,28,8), COR(110,74,26), COR(140,98,40),
  COR(255,205,110), COR(255,230,160)},
 {"TRONO DO REI", COR(16,6,34), COR(52,20,78), COR(76,32,104),
  COR(255,205,90), COR(230,190,255)},
};
typedef struct {
  int ativo, tipo, col, lin, hp, hp_max, timer, estado, flash, congela;
  int veneno; /* dano aos poucos */
  int recem_nascido; /* nasceu neste quadro: loop dos inimigos
                        so vale do quadro seguinte */
  float x, y; /* posicao suave em pixels */
} Inimigo;
typedef struct {
  int ativo, dono, col, lin, dano, tipo; float x, y, vx, vy;
  int alvo; /* indice do inimigo (missil/nota) */
  int efeito; /* 1 congela 2 empurra 3 lava 4 veneno */
  unsigned acertou; /* mascara dos 8 inimigos ja acertados:
                       perfurante acerta 1x cada, nao todo quadro */
  unsigned ordem; /* ordem de disparo: o loop dos tiros resolve
                     do mais velho pro mais novo, nao pelo slot
                     livre que cada um ocupou ao nascer */
} Tiro;
typedef struct { int ativo; float x, y, vx, vy; int vida; uint32_t cor; } Particula;
typedef struct { int ativo, col, lin, chip; } Item; /* chip -1 = bugfrag */
typedef struct { int ativo, valor, vida; float x, y; uint32_t cor; } Numero;
enum { EF_ANEL, EF_CORTE, EF_RAIO, EF_CRUZ, EF_FLASH };
typedef struct { int ativo, tipo, vida, max; float x, y; uint32_t cor; } Efeito;
typedef struct {
  int ativo, col, lin, timer, dano;
  unsigned ordem; /* ordem de plantio: o loop das minas resolve
                     da mais velha pra mais nova, nao pelo slot
                     livre que cada uma ocupou ao nascer */
} Mina;

static int estado, quadro;
static int motor_ligado; /* encerrar antes de iniciar nao salva */
static Entrada ant;
static unsigned rng_estado = 22222;
static unsigned rnd(void) {
  rng_estado = rng_estado * 1664525u + 1013904223u;
  return (rng_estado >> 16) & 0x7FFF;
}
static int rnd_n(int n) { return n > 0 ? (int)(rnd() % (unsigned)n) : 0; }

static int menu_sel, modo_infinito, pers_sel;
static int fase, pontuacao, recorde, fase_liberada;
/* Continuar: checkpoint do inicio da fase da campanha onde o
   jogador parou (lutador, fase, pontos e HP daquele momento).
   cont_fase 0 = sem Continuar; cont_pers -1 = save antigo, que
   so sabia a fase liberada (escolhe o lutador e entra nela). */
static int cont_pers = -1, cont_fase, cont_pontos, cont_hp;
static int continuar_pendente; /* selecao veio do Continuar */
/* dinheiro e loja: Moedas de Dados ganhas derrotando inimigos */
static int moedas, moedas_ganhas_fase, moedas_ganhas_partida;
static int ultimo_bonus, dano_na_fase;
static uint32_t chips_tem_lo, chips_tem_hi; /* pasta: 1 bit por chip */
static int loja_sel, loja_volta, loja_proxima_fase, loja_confirmando;
static int loja_msg_timer; static char loja_msg[64];
static int barreira_hp, reflexo_timer, buster_timer, passo_timer;
static int regen_timer, j_lento, aliado_tipo, aliado_timer, ultimo_chip;
static Mina minas[6];
static unsigned mina_ordem; /* carimbo de plantio da proxima mina */
static int jogador, j_col, j_lin, j_hp, j_hp_max, j_flash, j_invuln;
static float j_x, j_y;
static int mover_cd, tiro_cd, carregando, carga, especial_medidor;
static int b_espera_soltar; /* B segurado fora da luta nao atira */
static int paineis[6][3], painel_timer[6][3], area_extra, area_timer;
static Inimigo inimigos[8];
static Tiro tiros[32];
static unsigned tiro_ordem; /* carimbo de disparo do proximo tiro */
static Particula particulas[96];
static Numero numeros[24];
static Efeito efeitos[24];
static int j_ataque, j_movendo, tremor, faixa_timer;
static char faixa_txt[48];
static Item itens[6];
static int drops_adiados[8], drops_adiados_n; /* sorte do drop
   que nao tinha slot no chao na morte antes do passo: nasce
   depois da coleta do mesmo quadro, se ela liberar um slot */
/* item/mina guardados no fechamento da fase pra nascer na
   proxima: a fase fecha no quadro em que a cota bate, sem
   chance de coletar o drop do ultimo inimigo. Fila de chips e
   efeitos beneficos ainda ativos tambem atravessam a loja com
   o restante (recurso pago/ganho nao some na troca); a
   lentidao, debuff, limpa. */
static Item itens_pendentes[6];
static Mina minas_pendentes[6];
static int pendentes_da_fase;
static int cota_fantasmas, cota_virus, abatidos_f, abatidos_v, etapa; /* 0 fantasmas 1 virus */
static int spawn_timer, custom_medidor, escudo_timer, fim_timer, vitoria;
static int rei_pendente; /* fase final: o Rei ainda nao nasceu */
static int fila_chips[5], fila_n;            /* chips prontos p/ usar (A) */
static int pend_fila_chips[5], pend_fila_n;
static int pend_barreira_hp, pend_reflexo_timer, pend_buster_timer;
static int pend_passo_timer, pend_regen_timer, pend_escudo_timer;
static int pend_aliado_tipo, pend_aliado_timer;
static int pend_area_extra, pend_area_timer, pend_custom_medidor;
static int mao_chip[5], mao_codigo[5], mao_sel[5], mao_cursor;
static int mao_valida; /* mao guardada ao voltar do Custom (B) */
static int aviso_timer; static char aviso[48];
static char status_txt[256];
static char dir_save[256];
static int musica_pedida = -1, som_fila[16], som_n;
static void som(int id) { if (som_n < 16) som_fila[som_n++] = id; }
static void avisar(const char *s) {
  snprintf(aviso, sizeof aviso, "%s", s); aviso_timer = 110;
}
/* Sair da luta (loja/fase nova, pausa, tela Custom) cancela a
   carga do buster: segurar o B no fechamento e soltar depois
   disparava sem apertar na luta nova, e o B de sair da loja
   virava tiro ao soltar. O B segurado so volta a valer depois
   de solto uma vez dentro da luta; B ja solto no quadro de
   sair (tiro carregado + X/START juntos) nao espera nada,
   senao o primeiro B ao voltar era engolido. Tiros em voo ja
   encerram com a arena (iniciar_fase apaga) e a
   invulnerabilidade atravessa a loja com o restante, igual
   escudo/barreira. */
static void cancelar_carga_buster_ex(int b_segurado) {
  carregando = 0; carga = 0; b_espera_soltar = b_segurado;
}
static void cancelar_carga_buster(void) {
  cancelar_carga_buster_ex(1);
}

/* ---------- geometria da grade 6x3 ---------- */
static int painel_x(int col) { return 50 + col * 50; }
static int painel_y(int lin) { return 104 + lin * 40; }
static int centro_x(int col) { return painel_x(col) + 25; }
static int centro_y(int lin) { return painel_y(lin) + 30; } /* pes */
static void explodir(float x, float y, uint32_t c, int n);
static void numero_flutuante(float x, float y, int valor, uint32_t cor);
static int limite_col_jogador(void) {
  int l = 2 + area_extra; return l > 4 ? 4 : l;
}
/* Destino de inimigo: dentro da grade, sem buraco, sem cair no
   painel exato do jogador e sem empilhar em outro inimigo. Vale
   pro movimento proprio e pro nascimento; invasao deliberada
   (fantasma, espada na frente, bomba viva) pode entrar na area
   do jogador, mas nunca no painel dele nem em buraco. */
static int painel_livre_inimigo(const Inimigo *e, int col, int lin) {
  if (col < 0 || col > 5 || lin < 0 || lin > 2) return 0;
  if (paineis[col][lin] == P_BURACO) return 0;
  if (col == j_col && lin == j_lin) return 0;
  for (int i = 0; i < 8; i++)
    if (&inimigos[i] != e && inimigos[i].ativo &&
        inimigos[i].col == col && inimigos[i].lin == lin) return 0;
  return 1;
}
/* Rachado quebra ao sair, pra inimigo igual ao jogador:
   sem isto QUEBRA/onda do Batuta rachavam o painel do alvo
   sem efeito nenhum, porque ele saia, voltava e o painel
   nunca virava buraco. Ficar no mesmo painel nao quebra. */
static void quebrar_rachado_ao_sair(int col, int lin,
                                    int nc, int nl) {
  if ((col != nc || lin != nl) && paineis[col][lin] == P_RACHADO) {
    paineis[col][lin] = P_BURACO;
    painel_timer[col][lin] = 0;
  }
}
static int mover_inimigo(Inimigo *e, int col, int lin) {
  if (!painel_livre_inimigo(e, col, lin)) return 0;
  quebrar_rachado_ao_sair(e->col, e->lin, col, lin);
  e->col = col; e->lin = lin;
  return 1;
}
/* Destino do jogador: dentro da area dele, sem buraco e sem
   terminar no painel exato de um inimigo (espelho da regra dos
   inimigos). Vale pro passo, pro escorregao no gelo e pra volta
   quando a area roubada expira. */
static int painel_livre_jogador(int col, int lin) {
  if (col < 0 || col > limite_col_jogador() || lin < 0 || lin > 2)
    return 0;
  if (paineis[col][lin] == P_BURACO) return 0;
  for (int i = 0; i < 8; i++)
    if (inimigos[i].ativo && inimigos[i].col == col &&
        inimigos[i].lin == lin) return 0;
  return 1;
}
/* Painel de item (fragmento/chip): alcancavel de verdade --
   dentro da area, sem buraco, sem painel exato de inimigo, sem
   lava, sem empilhar em outro item e fora do painel do jogador
   (a coleta so acontece ao pisar). Sem painel assim, cai pra
   area permanente sem buraco nem outro item; sem nenhum, o
   drop nao nasce em vez de ficar preso onde o jogador nunca
   pisa (item ja nascido espera painel livre, nao some). */
static int escolher_painel_item(int ignorar, int *col, int *lin) {
  int cols[15], lins[15], n = 0;
  for (int c = 0; c <= limite_col_jogador(); c++)
    for (int l = 0; l < 3; l++) {
      if (!painel_livre_jogador(c, l)) continue;
      if (paineis[c][l] == P_LAVA) continue;
      if (c == j_col && l == j_lin) continue;
      int ocupado = 0;
      for (int k = 0; k < 6; k++)
        if (k != ignorar && itens[k].ativo && itens[k].col == c &&
            itens[k].lin == l) ocupado = 1;
      if (!ocupado) { cols[n] = c; lins[n] = l; n++; }
    }
  if (!n)
    for (int c = 0; c <= 2; c++)
      for (int l = 0; l < 3; l++) {
        if (paineis[c][l] == P_BURACO) continue;
        int ocupado = 0;
        for (int k = 0; k < 6; k++)
          if (k != ignorar && itens[k].ativo && itens[k].col == c &&
              itens[k].lin == l) ocupado = 1;
        if (!ocupado) { cols[n] = c; lins[n] = l; n++; }
      }
  if (!n) return 0;
  int k = rnd_n(n);
  *col = cols[k]; *lin = lins[k];
  return 1;
}
/* Item ja nascido tambem nao pode ficar preso depois: o painel
   dele pode virar buraco (rachado que quebra) ou lava, um
   inimigo pode pisar no painel exato dele, ou a coluna pode
   deixar de ser do jogador. Nesses casos ele volta pra um
   painel alcancavel de verdade; sem painel assim neste quadro,
   fica onde esta e tenta de novo no proximo (buraco se recupera,
   inimigo anda) em vez de sumir ou teletransportar sem parar
   entre paineis ruins. Item no painel do jogador (fila cheia)
   e em rachado/gelo continua coletavel e nao se mexe. */
static void resgatar_itens_presos(void) {
  for (int k = 0; k < 6; k++) if (itens[k].ativo) {
    int c = itens[k].col, l = itens[k].lin;
    int preso = c > limite_col_jogador() ||
                paineis[c][l] == P_BURACO ||
                paineis[c][l] == P_LAVA;
    for (int i = 0; i < 8 && !preso; i++)
      if (inimigos[i].ativo && inimigos[i].col == c &&
          inimigos[i].lin == l) preso = 1;
    if (!preso) continue;
    int ic, il;
    if (!escolher_painel_item(k, &ic, &il)) continue;
    /* so aceita destino alcancavel de verdade: o fallback de
       nascimento pode cair em lava/inimigo/painel do jogador */
    if (!painel_livre_jogador(ic, il) ||
        paineis[ic][il] == P_LAVA ||
        (ic == j_col && il == j_lin)) continue;
    itens[k].col = ic; itens[k].lin = il;
  }
}
/* Painel de mina: inimigo de verdade (coluna roubada nao
   conta), pisavel (buraco nao recebe inimigo, entao mina la
   nunca dispara ao pisar), sem outra mina e sem inimigo em
   cima (senao ela explode no resgate em vez de esperar o
   passo). Prefere a mesma linha e a coluna mais perto da
   original; lava serve, inimigo pisa e dispara. */
static int escolher_painel_mina(int ignorar, int pref_col,
                                int pref_lin, int *col, int *lin) {
  int melhor = 999;
  for (int c = limite_col_jogador() + 1; c < 6; c++)
    for (int l = 0; l < 3; l++) {
      if (paineis[c][l] == P_BURACO) continue;
      int ocupado = 0;
      for (int k = 0; k < 6; k++)
        if (k != ignorar && minas[k].ativo && minas[k].col == c &&
            minas[k].lin == l) ocupado = 1;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col == c &&
            inimigos[i].lin == l) ocupado = 1;
      if (ocupado) continue;
      int nota = abs(l - pref_lin) * 10 + abs(c - pref_col);
      if (nota < melhor) { melhor = nota; *col = c; *lin = l; }
    }
  return melhor != 999;
}
/* Mina ja plantada tambem nao pode ficar presa depois: o
   painel dela pode virar buraco, ou a AREA/DUPLA pode roubar
   a coluna dela (a mina expira em 420 quadros e a area dura
   600, entao ela estouraria no territorio do jogador sem
   esperar inimigo nenhum). Volta pra um painel inimigo
   pisavel; sem painel assim neste quadro, fica onde esta e
   tenta de novo no proximo em vez de sumir. Mina em lava,
   rachado ou gelo continua disparando ao pisar e nao se mexe. */
static void resgatar_minas_presas(void) {
  for (int k = 0; k < 6; k++) if (minas[k].ativo) {
    int c = minas[k].col, l = minas[k].lin;
    if (c > limite_col_jogador() && paineis[c][l] != P_BURACO)
      continue;
    int mc, ml;
    if (escolher_painel_mina(k, c, l, &mc, &ml)) {
      minas[k].col = mc; minas[k].lin = ml;
    }
  }
}
/* Recuo/reposicao aleatoria so em painel inimigo de verdade
   (coluna roubada nao conta); sem painel valido, fica onde esta
   em vez de cair em buraco ou na area do jogador. */
static void reposicionar_inimigo(Inimigo *e, int col_min, int col_max) {
  int cols[18], lins[18], n = 0;
  if (col_min <= limite_col_jogador()) col_min = limite_col_jogador() + 1;
  if (col_max > 5) col_max = 5;
  for (int c = col_min; c <= col_max; c++)
    for (int l = 0; l < 3; l++)
      if (painel_livre_inimigo(e, c, l)) {
        cols[n] = c; lins[n] = l; n++;
      }
  if (!n && (paineis[e->col][e->lin] == P_BURACO ||
             (e->col == j_col && e->lin == j_lin))) {
    /* resgate: painel atual impossivel e nenhum painel inimigo
       livre; a coluna livre mais a direita e melhor que ficar
       no buraco (sem atravessar a arena inteira) */
    for (int c = 5; c >= 0 && !n; c--)
      for (int l = 0; l < 3; l++)
        if (painel_livre_inimigo(e, c, l)) {
          cols[n] = c; lins[n] = l; n++;
        }
  }
  if (!n) return;
  int k = rnd_n(n);
  /* teleporte tambem sai do painel: rachado quebra igual */
  quebrar_rachado_ao_sair(e->col, e->lin, cols[k], lins[k]);
  e->col = cols[k]; e->lin = lins[k];
}
static int cenario_atual(void) {
  if (!modo_infinito) return fase >= 1 && fase <= TOTAL_FASES ? fase - 1 : 0;
  return ((abatidos_f + abatidos_v) / 15) % TOTAL_FASES;
}
static int chip_tem(int chip) {
  if (chip < 0 || chip >= TOTAL_CHIPS) return 0;
  return chip < 32 ? (int)((chips_tem_lo >> chip) & 1u)
                   : (int)((chips_tem_hi >> (chip - 32)) & 1u);
}
static void chip_dar(int chip) {
  if (chip < 0 || chip >= TOTAL_CHIPS) return;
  if (chip < 32) chips_tem_lo |= 1u << chip;
  else chips_tem_hi |= 1u << (chip - 32);
}
static int chips_tem_n(void) {
  int n = 0; for (int i = 0; i < TOTAL_CHIPS; i++) n += chip_tem(i);
  return n;
}
static int chip_aleatorio_tem(void) {
  int lista[TOTAL_CHIPS], n = 0;
  for (int i = 0; i < TOTAL_CHIPS; i++) if (chip_tem(i)) lista[n++] = i;
  return n ? lista[rnd_n(n)] : 0;
}
/* Chip do drop sorteado: fragmento (sorte 0), chip novo que
   nao seja exclusivo da loja (desbloqueando ao coletar) ou
   chip da pasta. */
static int sortear_chip_drop(int sorte) {
  if (sorte == 0) return -1;
  if (rnd_n(10) < 3) {
    int lista[TOTAL_CHIPS], n = 0;
    for (int c = 0; c < TOTAL_CHIPS; c++)
      if (!chip_tem(c) && !CHIPS[c].so_loja) lista[n++] = c;
    return n ? lista[rnd_n(n)] : chip_aleatorio_tem();
  }
  return chip_aleatorio_tem();
}
/* Fechamento de fase: guarda item nao coletado e mina ainda
   plantada pra proxima fase (o drop do ultimo inimigo nasce e
   a loja abre no mesmo quadro, sem chance de pisar nele; chip
   novo no chao so entra na pasta ao coletar, entao sumir aqui
   era perder o desbloqueio). Fila de chips nao usada e efeitos
   beneficos ativos (barreira, espelho, buster, passo, regen,
   escudo, aliado, area roubada e barra de chips) tambem
   atravessam a loja com o restante: sao recurso pago/ganho da
   partida, igual HP e medidor especial, que ja atravessavam.
   A lentidao e debuff e limpa na troca. Na fase final nao ha
   proxima: chip novo entra direto na pasta e o resto se
   encerra com o jogo. Jogo novo limpa os pendentes, nada vaza
   de partida. */
static void guardar_pendentes_da_fase(int ultima_fase) {
  memset(itens_pendentes, 0, sizeof itens_pendentes);
  memset(minas_pendentes, 0, sizeof minas_pendentes);
  memset(pend_fila_chips, 0, sizeof pend_fila_chips);
  pend_fila_n = 0;
  pend_barreira_hp = pend_reflexo_timer = pend_buster_timer = 0;
  pend_passo_timer = pend_regen_timer = pend_escudo_timer = 0;
  pend_aliado_tipo = pend_aliado_timer = 0;
  pend_area_extra = pend_area_timer = pend_custom_medidor = 0;
  pendentes_da_fase = 0;
  if (ultima_fase) {
    for (int k = 0; k < 6; k++)
      if (itens[k].ativo && itens[k].chip >= 0 &&
          !chip_tem(itens[k].chip))
        chip_dar(itens[k].chip);
    return;
  }
  memcpy(itens_pendentes, itens, sizeof itens_pendentes);
  memcpy(minas_pendentes, minas, sizeof minas_pendentes);
  memcpy(pend_fila_chips, fila_chips, sizeof pend_fila_chips);
  pend_fila_n = fila_n;
  pend_barreira_hp = barreira_hp;
  pend_reflexo_timer = reflexo_timer;
  pend_buster_timer = buster_timer;
  pend_passo_timer = passo_timer;
  pend_regen_timer = regen_timer;
  pend_escudo_timer = escudo_timer;
  pend_aliado_tipo = aliado_tipo;
  pend_aliado_timer = aliado_timer;
  pend_area_extra = area_extra;
  pend_area_timer = area_timer;
  pend_custom_medidor = custom_medidor;
  pendentes_da_fase = 1;
}
/* Restaura fila/efeitos e renasce item/mina na fase nova em
   painel valido dela (item alcancavel fora do painel do
   jogador, mina em painel inimigo pisavel), com chip, tempo e
   dano que tinham. A area volta antes, pra item/mina nascerem
   ja contando a coluna roubada. Sem painel valido o pendente
   se encerra aqui em vez de ficar preso. */
static void restaurar_pendentes_da_fase(void) {
  if (!pendentes_da_fase) return;
  pendentes_da_fase = 0;
  memcpy(fila_chips, pend_fila_chips, sizeof fila_chips);
  fila_n = pend_fila_n < 0 ? 0 : pend_fila_n > 5 ? 5 : pend_fila_n;
  barreira_hp = pend_barreira_hp > 0 ? pend_barreira_hp : 0;
  reflexo_timer = pend_reflexo_timer > 0 ? pend_reflexo_timer : 0;
  buster_timer = pend_buster_timer > 0 ? pend_buster_timer : 0;
  passo_timer = pend_passo_timer > 0 ? pend_passo_timer : 0;
  regen_timer = pend_regen_timer > 0 ? pend_regen_timer : 0;
  escudo_timer = pend_escudo_timer > 0 ? pend_escudo_timer : 0;
  aliado_timer = pend_aliado_timer > 0 ? pend_aliado_timer : 0;
  aliado_tipo = aliado_timer > 0 ? pend_aliado_tipo : 0;
  area_timer = pend_area_timer > 0 ? pend_area_timer : 0;
  area_extra = area_timer > 0
    ? (pend_area_extra < 0 ? 0 : pend_area_extra > 2 ? 2
       : pend_area_extra)
    : 0;
  custom_medidor = pend_custom_medidor < 0 ? 0
    : pend_custom_medidor > 720 ? 720 : pend_custom_medidor;
  for (int k = 0; k < 6; k++) if (itens_pendentes[k].ativo) {
    int ic, il;
    if (!escolher_painel_item(k, &ic, &il)) continue;
    if (!painel_livre_jogador(ic, il) ||
        paineis[ic][il] == P_LAVA ||
        (ic == j_col && il == j_lin)) continue;
    itens[k] = itens_pendentes[k];
    itens[k].col = ic; itens[k].lin = il;
  }
  for (int k = 0; k < 6; k++) if (minas_pendentes[k].ativo) {
    int mc, ml;
    if (!escolher_painel_mina(k, minas_pendentes[k].col,
                             minas_pendentes[k].lin, &mc, &ml))
      continue;
    minas[k] = minas_pendentes[k];
    minas[k].col = mc; minas[k].lin = ml;
    /* mina que atravessou e mais velha que a proxima plantada */
    if (minas[k].ordem > mina_ordem) mina_ordem = minas[k].ordem;
  }
  memset(itens_pendentes, 0, sizeof itens_pendentes);
  memset(minas_pendentes, 0, sizeof minas_pendentes);
}
static void ganhar_pontos(int qtd) {
  if (qtd <= 0) return;
  /* mesmo teto das moedas/recorde: sem ele o farm no infinito
     passava do valor que o save guarda (recorde e Continuar
     cortavam em silencio), invadia o icone das moedas no HUD
     com 9 digitos e, no limite, estourava o int */
  pontuacao = pontuacao > VALOR_MAX_SAVE - qtd ? VALOR_MAX_SAVE
                                                : pontuacao + qtd;
}
/* devolve o que entrou de verdade (o teto pode cortar): quem
   anuncia o ganho -- aviso do IMA, bonus na loja, contador da
   tela final -- mostra esse valor, nao o nominal */
static int ganhar_moedas(int qtd, float x, float y) {
  if (qtd <= 0) return 0;
  /* teto: sem ele, farmar no infinito estourava o valor que o
     carregar() aceitava e o save descartava moedas e pasta.
     O numero flutuante mostra o que entrou de verdade: na
     carteira cheia ele prometia moedas que o teto cortou */
  int antes = moedas;
  moedas += qtd; if (moedas > VALOR_MAX_SAVE) moedas = VALOR_MAX_SAVE;
  int entrou = moedas - antes;
  moedas_ganhas_fase += entrou;
  if (moedas_ganhas_fase > VALOR_MAX_SAVE) moedas_ganhas_fase = VALOR_MAX_SAVE;
  moedas_ganhas_partida += entrou;
  if (moedas_ganhas_partida > VALOR_MAX_SAVE)
    moedas_ganhas_partida = VALOR_MAX_SAVE;
  if (entrou > 0) numero_flutuante(x, y, entrou, COR(255, 214, 80));
  explodir(x, y + 6, COR(255, 214, 80), 6);
  return entrou;
}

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

/* ---------- save: recorde + fase + moedas + pasta de chips ----------
   Formato novo estende o antigo: os 4 primeiros inteiros sao os
   mesmos de sempre (save antigo abre sem quebrar, com 0 moedas e os
   12 chips iniciais); depois vem moedas, mascara da pasta e um
   segundo checksum. */
static void caminho_save(char *buf, int cap) {
  if (dir_save[0]) snprintf(buf, cap, "%s/rede-fantasma-save.bin", dir_save);
  else snprintf(buf, cap, "sdmc:/rede-fantasma-save.bin");
}
static int limitar_save(int v) {
  return v < 0 ? 0 : v > VALOR_MAX_SAVE ? VALOR_MAX_SAVE : v;
}
static void salvar(void) {
  char caminho[320], tmp[336], bak[336];
  caminho_save(caminho, sizeof caminho);
  snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
  snprintf(bak, sizeof bak, "%s.bak", caminho);
  int dados[13];
  dados[0] = 0x52465031; dados[1] = limitar_save(recorde);
  dados[2] = fase_liberada < 1 ? 1
             : fase_liberada > TOTAL_FASES ? TOTAL_FASES : fase_liberada;
  dados[3] = dados[0] ^ dados[1] ^ dados[2];
  dados[4] = limitar_save(moedas);
  dados[5] = (int)chips_tem_lo;
  dados[6] = (int)(chips_tem_hi & ((1u << (TOTAL_CHIPS - 32)) - 1u));
  dados[7] = dados[0] ^ dados[4] ^ dados[5] ^ dados[6] ^ 0x4C4F4A41;
  /* Continuar (extensao 2026-12-28): os 8 primeiros ints sao os
     de sempre, versao antiga le so eles e ignora o resto */
  dados[8] = cont_pers;
  dados[9] = cont_fase < 0 ? 0
             : cont_fase > TOTAL_FASES ? TOTAL_FASES : cont_fase;
  dados[10] = limitar_save(cont_pontos);
  dados[11] = limitar_save(cont_hp);
  dados[12] = dados[0] ^ dados[8] ^ dados[9] ^ dados[10] ^
              dados[11] ^ 0x434F4E54;
  /* escrita atomica igual aos outros homebrews: grava o .tmp,
     confere a escrita e so entao gira principal -> .bak -> novo.
     Nunca abre o principal com "wb" (queda de energia no meio
     apagava o save bom) e nunca rename por cima de arquivo
     existente (o FS do 3DS nao garante isso). */
  FILE *f = fopen(tmp, "wb");
  if (!f) return;
  int ok = fwrite(dados, sizeof(int), 13, f) == 13;
  if (fflush(f) != 0) ok = 0;
  if (fclose(f) != 0) ok = 0;
  if (!ok) { remove(tmp); return; }
  FILE *existe = fopen(caminho, "rb");
  int tem_principal = existe != NULL;
  if (existe) fclose(existe);
  if (tem_principal) remove(bak);
  int tinha_bak = tem_principal && rename(caminho, bak) == 0;
  if (tem_principal && !tinha_bak) { remove(tmp); return; }
  if (rename(tmp, caminho) == 0) { remove(bak); return; }
  if (tinha_bak) rename(bak, caminho); /* restaura o bom */
  remove(tmp);
}
/* Le um arquivo de save; devolve 1 se aplicou. Valor alto legitimo
   (farm no infinito) e limitado ao teto, nunca motivo pra descartar
   moedas/pasta/recorde: quem guarda contra corrupcao e o checksum. */
static int ler_save(const char *caminho) {
  FILE *f = fopen(caminho, "rb");
  if (!f) return 0;
  int dados[13] = {0};
  size_t lidos = fread(dados, sizeof(int), 13, f); fclose(f);
  if (lidos < 4 || dados[0] != 0x52465031 ||
      dados[3] != (dados[0] ^ dados[1] ^ dados[2]) || dados[1] < 0)
    return 0;
  recorde = limitar_save(dados[1]);
  fase_liberada = dados[2] < 1 ? 1
                  : dados[2] > TOTAL_FASES ? TOTAL_FASES : dados[2];
  if (lidos >= 8 &&
      dados[7] == (dados[0] ^ dados[4] ^ dados[5] ^ dados[6] ^ 0x4C4F4A41) &&
      dados[4] >= 0) {
    moedas = limitar_save(dados[4]);
    chips_tem_lo = (uint32_t)dados[5];
    chips_tem_hi = (uint32_t)dados[6] & ((1u << (TOTAL_CHIPS - 32)) - 1u);
    for (int i = 0; i < 12; i++) chip_dar(i); /* iniciais sempre */
  }
  /* Continuar: extensao com checksum proprio; corrompida, ela
     some sem derrubar recorde/moedas/pasta. Save antigo (sem a
     extensao) continua da fase liberada, escolhendo o lutador. */
  cont_pers = -1; cont_fase = 0; cont_pontos = 0; cont_hp = 0;
  if (lidos >= 13 &&
      dados[12] == (dados[0] ^ dados[8] ^ dados[9] ^ dados[10] ^
                    dados[11] ^ 0x434F4E54) &&
      dados[8] >= -1 && dados[8] < 6 &&
      dados[9] >= 0 && dados[9] <= TOTAL_FASES &&
      dados[10] >= 0 && dados[11] >= 0) {
    cont_pers = dados[8]; cont_fase = dados[9];
    cont_pontos = limitar_save(dados[10]);
    cont_hp = limitar_save(dados[11]);
    if (cont_pers >= 0 &&
        (cont_hp < 1 || cont_hp > PERSONAGENS[cont_pers].hp))
      cont_hp = PERSONAGENS[cont_pers].hp;
    if (cont_fase == 0) {
      /* sem fase nao ha Continuar: nao deixa lutador/pontos/HP
         fantasmas voltarem num salvar seguinte */
      cont_pers = -1; cont_pontos = 0; cont_hp = 0;
    }
  } else if (fase_liberada > 1) {
    cont_fase = fase_liberada; /* save antigo: fase, sem lutador */
  }
  return 1;
}
static void carregar(void) {
  recorde = 0; fase_liberada = 1; moedas = 0;
  cont_pers = -1; cont_fase = 0; cont_pontos = 0; cont_hp = 0;
  chips_tem_lo = 0; chips_tem_hi = 0;
  for (int i = 0; i < 12; i++) chip_dar(i); /* pasta inicial */
  char caminho[320], bak[336];
  caminho_save(caminho, sizeof caminho);
  snprintf(bak, sizeof bak, "%s.bak", caminho);
  if (!ler_save(caminho)) ler_save(bak); /* principal ruim: usa o .bak */
}

/* ---------- batalha ---------- */
static int inimigos_vivos(void) {
  int n = 0; for (int i = 0; i < 8; i++) if (inimigos[i].ativo) n++;
  return n;
}
static void iniciar_fase(int f) {
  fase = f; etapa = 0; abatidos_f = 0; abatidos_v = 0;
  cota_fantasmas = modo_infinito ? 9999 : 10 + f * 2;
  cota_virus = modo_infinito ? 9999 : 6 + f * 2;
  dano_na_fase = 0; moedas_ganhas_fase = 0; ultimo_bonus = 0;
  barreira_hp = 0; reflexo_timer = 0; buster_timer = 0; passo_timer = 0;
  regen_timer = 0; j_lento = 0; aliado_tipo = 0; aliado_timer = 0;
  memset(minas, 0, sizeof minas);
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
  }
  /* perigos de cada cenario, como paineis especiais do genero */
  if (f >= 2) paineis[4][1] = P_LAVA;
  if (f >= 3) { paineis[1][0] = P_GELO; paineis[5][2] = P_GELO; }
  if (f >= 4) { paineis[2][2] = P_RACHADO; paineis[3][0] = P_RACHADO; }
  if (f >= 5) { paineis[0][1] = P_RACHADO; paineis[4][0] = P_LAVA; }
  if (f >= 6) { paineis[5][0] = P_RACHADO; paineis[3][2] = P_GELO; }
  if (f >= 7) { paineis[4][2] = P_LAVA; paineis[1][2] = P_RACHADO; }
  if (f >= 8) { paineis[5][1] = P_LAVA; paineis[2][0] = P_RACHADO; }
  memset(inimigos, 0, sizeof inimigos);
  memset(tiros, 0, sizeof tiros); /* tiro em voo e da arena */
  memset(itens, 0, sizeof itens);
  drops_adiados_n = 0;
  cancelar_carga_buster();
  tiro_cd = 0; mover_cd = 0; j_flash = 0;
  area_extra = 0; area_timer = 0; escudo_timer = 0;
  rei_pendente = !modo_infinito && f >= TOTAL_FASES;
  custom_medidor = 0; spawn_timer = 40;
  j_col = 1; j_lin = 1;
  j_x = centro_x(j_col); j_y = centro_y(j_lin);
  restaurar_pendentes_da_fase(); /* drop/mina/fila/efeitos */
  char buf[64];
  snprintf(buf, sizeof buf, "FASE %d - CACE %d FANTASMAS!", f, cota_fantasmas);
  if (modo_infinito) snprintf(buf, sizeof buf, "MODO INFINITO - SOBREVIVA!");
  avisar(buf);
  if (modo_infinito) mostrar_faixa("MODO INFINITO!");
  else mostrar_faixa(CENARIOS[f - 1].nome);
  memset(numeros, 0, sizeof numeros);
  memset(efeitos, 0, sizeof efeitos);
  /* particula tambem e da arena: sem apagar, a faisca da
     explosao final congelava na loja e voltava caindo na
     fase nova (pose/tremor ja zeravam aqui) */
  memset(particulas, 0, sizeof particulas);
  j_ataque = 0; j_movendo = 0; tremor = 0;
  musica_pedida = (f >= TOTAL_FASES && !modo_infinito) ? 2 : 1;
}
static void iniciar_partida(int fase_ini, int pontos, int hp) {
  jogador = pers_sel;
  j_hp_max = PERSONAGENS[jogador].hp;
  j_hp = hp > 0 && hp <= j_hp_max ? hp : j_hp_max;
  pontuacao = limitar_save(pontos); especial_medidor = 0; fila_n = 0;
  mao_valida = 0; /* mao guardada nao vaza de uma partida pra outra */
  moedas_ganhas_partida = 0; ultimo_chip = -1;
  j_flash = 0; j_invuln = 0; carregando = 0; carga = 0;
  pendentes_da_fase = 0; /* nada vaza de uma partida pra outra */
  continuar_pendente = 0;
  if (!modo_infinito) {
    /* checkpoint do Continuar: inicio desta fase, do jeito que
       entrou nela (morrer/desistir/fechar retoma daqui) */
    cont_pers = jogador; cont_fase = fase_ini;
    cont_pontos = pontuacao; cont_hp = j_hp;
    salvar();
  }
  iniciar_fase(fase_ini);
  estado = T_LUTA;
}
static void iniciar_jogo(void) { iniciar_partida(1, 0, 0); }
static void iniciar_continuar(void) {
  modo_infinito = 0;
  if (cont_pers >= 0) {
    pers_sel = cont_pers;
    iniciar_partida(cont_fase, cont_pontos, cont_hp);
  } else {
    /* save antigo: escolhe o lutador e entra na fase liberada */
    continuar_pendente = 1;
    estado = T_SELECAO;
  }
}
static int inimigo_hp_base(int tipo) {
  switch (tipo) {
    case E_FANTASMA: return 40; case E_SOMBRA: return 60;
    case E_CAPACETE: return 90; case E_CANHAO: return 80;
    case E_ESPADA: return 100; case E_BOMBA: return 70;
    case E_CURANDEIRO: return 80; case E_ARANHA: return 90;
    case E_EXPLOSIVO: return 70; case E_LADRAO: return 80;
    case E_INVOCADOR: return 130; default: return 900; /* rei */
  }
}
static int inimigo_moedas(int tipo) { /* recompensa em Moedas de Dados */
  switch (tipo) {
    case E_FANTASMA: return 12; case E_SOMBRA: return 30;
    case E_CAPACETE: return 25; case E_CANHAO: return 25;
    case E_ESPADA: return 35; case E_BOMBA: return 25;
    case E_CURANDEIRO: return 40; case E_ARANHA: return 45;
    case E_EXPLOSIVO: return 35; case E_LADRAO: return 120;
    case E_INVOCADOR: return 70; default: return 1000; /* rei */
  }
}
static void nascer_tipo(int tipo) {
  int slot = -1;
  for (int i = 0; i < 8; i++) if (!inimigos[i].ativo) { slot = i; break; }
  if (slot < 0) return;
  /* nasce so em painel inimigo de verdade (area roubada nao
     conta), livre e sem buraco; ladrao/bomba viva preferem a
     coluna 5. Sem painel valido, nao nasce neste quadro em vez
     de aparecer em buraco, na area do jogador ou empilhado. */
  int cols[9], lins[9], n = 0;
  int preferida = (tipo == E_LADRAO || tipo == E_EXPLOSIVO) ? 5 : -1;
  for (int passada = 0; passada < 2 && !n; passada++)
    for (int c = limite_col_jogador() + 1; c < 6; c++) {
      if (preferida >= 0 && passada == 0 && c != preferida) continue;
      for (int l = 0; l < 3; l++)
        if (painel_livre_inimigo(NULL, c, l)) {
          cols[n] = c; lins[n] = l; n++;
        }
    }
  if (!n) return;
  int k = rnd_n(n), col = cols[k], lin = lins[k];
  Inimigo *e = &inimigos[slot];
  memset(e, 0, sizeof *e);
  e->ativo = 1; e->tipo = tipo; e->col = col; e->lin = lin;
  e->x = centro_x(col); e->y = centro_y(lin);
  e->hp_max = e->hp = inimigo_hp_base(tipo) + (fase - 1) * 15 +
                      (modo_infinito ? pontuacao / 4000 * 10 : 0);
  e->timer = 50 + rnd_n(70);
  e->recem_nascido = 1;
  explodir(e->x, e->y - 16, COR(170, 220, 255), 8);
}
static void nascer_inimigo(void) {
  int tipo;
  if (etapa == 0 && !(modo_infinito && abatidos_f >= 12)) {
    /* infinito: a cota 9999 nunca vira a etapa, entao depois dos
       12 primeiros fantasmas a mistura de virus entra (senao era
       fantasma pra sempre, sem sombra nem virus nenhum) */
    tipo = (fase >= 2 && rnd_n(4) == 0) ? E_SOMBRA : E_FANTASMA;
  } else if (rei_pendente && abatidos_v >= cota_virus - 1) {
    /* o Rei e o ultimo da fase final: nasce ao chegar em
       cota-1 mesmo com virus vivos (antes so nascia com o
       campo limpo exatamente em cota-1, e matar os ultimos
       com companhia viva pulava o chefao e zerava sem ele;
       dano em todos tambem saltava de cota-2 pra cota).
       So deixa de estar pendente quando nasce de verdade:
       sem painel livre, tenta de novo no proximo quadro e
       a fase nao fecha antes dele (etapa_completa) */
    nascer_tipo(E_REI);
    for (int i = 0; i < 8; i++)
      if (inimigos[i].ativo && inimigos[i].tipo == E_REI)
        rei_pendente = 0;
    return;
  } else {
    /* virus liberados conforme a fase (novos: aranha, bomba viva,
       ladrao de moedas e invocador) */
    static const int tipos[11] = {E_CAPACETE, E_CANHAO, E_FANTASMA,
      E_ESPADA, E_BOMBA, E_CURANDEIRO, E_ARANHA, E_EXPLOSIVO,
      E_LADRAO, E_INVOCADOR, E_SOMBRA};
    int maximo = modo_infinito ? 11 :
                 fase <= 1 ? 3 : fase == 2 ? 5 : fase == 3 ? 7 :
                 fase == 4 ? 8 : fase == 5 ? 9 : 11;
    tipo = tipos[rnd_n(maximo)];
  }
  nascer_tipo(tipo);
}
/* morte solta as referencias ao slot na hora: o nascimento
   reusa o primeiro slot livre, ate no mesmo quadro (mina/
   chip matam antes do nascimento), e sem isto o perfurante
   atravessava o recem-nascido ileso (bit `acertou` do morto)
   e o guiado (missil/aliado/nota) trocava de alvo pro
   recem-nascido que ele nao mirou. Soltando na morte, o
   perfurante acerta 1x quem nascer na linha dele e o guiado
   segue reto. Reflexo nao guarda referencia (mira na hora). */
static void soltar_referencias_slot(int i) {
  for (int k = 0; k < 32; k++) {
    tiros[k].acertou &= ~(1u << i);
    if (tiros[k].tipo == 6 && tiros[k].alvo == i)
      tiros[k].alvo = -1;
  }
}
/* Drop sorteado com os 6 itens no chao numa morte antes do
   passo (mina, reflexo da lava): a coleta do mesmo quadro
   libera um slot so depois da morte, e o drop legitimo
   nasce nele -- igual ao chip que mata depois da coleta.
   Sem slot liberado (sem passo, fila cheia, cota fechada
   sem coleta) o teto vale e o drop nao nasce, sem virar
   um setimo item pendente no fechamento. */
static void nascer_drops_adiados(void) {
  for (int d = 0; d < drops_adiados_n; d++)
    for (int k = 0; k < 6; k++) if (!itens[k].ativo) {
      int ic, il;
      if (!escolher_painel_item(k, &ic, &il)) break;
      itens[k].ativo = 1; itens[k].col = ic; itens[k].lin = il;
      itens[k].chip = sortear_chip_drop(drops_adiados[d]);
      break;
    }
  drops_adiados_n = 0;
}
/* devolve o dano de verdade (0 se a defesa bloqueou, no maximo o
   HP que o alvo tinha): quem drena vida cura pelo que tirou */
static int dano_inimigo_ex(int i, int dano, int corpo_a_corpo,
                           int ignora_defesa) {
  Inimigo *e = &inimigos[i];
  if (!e->ativo || dano <= 0) return 0;
  if (!ignora_defesa && e->tipo == E_SOMBRA && !corpo_a_corpo) {
    avisar("SOMBRA: SÓ ESPADA OU GARRA!"); som(8); return 0;
  }
  if (!ignora_defesa && e->tipo == E_CAPACETE && e->estado == 0) {
    som(8); return 0;
  }
  int tirado = dano < e->hp ? dano : e->hp;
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
    soltar_referencias_slot(i);
    int pontos = e->tipo == E_REI ? 5000 : e->tipo == E_SOMBRA ? 300 :
                 e->tipo == E_LADRAO ? 400 : e->tipo >= E_CAPACETE ? 200 : 100;
    ganhar_pontos(pontos);
    ganhar_moedas(inimigo_moedas(e->tipo), e->x, e->y - 66);
    if (etapa == 0 && (e->tipo == E_FANTASMA || e->tipo == E_SOMBRA)) abatidos_f++;
    else abatidos_v++;
    explodir(e->x, e->y - 16, COR(190, 240, 255), 22);
    efeito(EF_FLASH, e->x, e->y - 18, COR(200, 245, 255), 14);
    efeito(EF_ANEL, e->x, e->y - 18, COR(160, 235, 255), 18);
    if (tremor < 4) tremor = 4;
    som(3);
    /* drops: fragmento de cura ou chip (da pasta, ou chip novo que
       nao seja exclusivo da loja, desbloqueando ao coletar).
       Chao cheio (6 itens) nao perde o drop na hora: ele fica
       adiado ate depois do passo deste quadro, e nasce se a
       coleta liberar um slot (nascer_drops_adiados). */
    int sorte = rnd_n(10);
    if (sorte < 3) {
      int nasceu = 0, tem_slot = 0;
      for (int k = 0; k < 6 && !nasceu; k++) if (!itens[k].ativo) {
        tem_slot = 1;
        int ic, il;
        if (!escolher_painel_item(k, &ic, &il)) break;
        itens[k].ativo = 1; itens[k].col = ic; itens[k].lin = il;
        itens[k].chip = sortear_chip_drop(sorte);
        nasceu = 1;
      }
      if (!nasceu && !tem_slot && drops_adiados_n < 8)
        drops_adiados[drops_adiados_n++] = sorte;
    }
  }
  return tirado;
}
static int dano_inimigo(int i, int dano, int corpo_a_corpo) {
  return dano_inimigo_ex(i, dano, corpo_a_corpo, 0);
}
/* Congelar o capacete FECHADO so ajudava ele: o dano ja era
   bloqueado e o congelamento pausava o timer de abrir,
   prolongando a invulnerabilidade (NEVASCA = 230 quadros a
   mais fechado). Efeito bloqueado nao pega, igual teia/roubo
   na barreira; aberto congela normal, e gelo fraco nunca
   encurta congelamento maior. Vale pra todos os chips de
   gelo, especial do Nuscas e ESTACA. A SOMBRA idem: todas
   as fontes de gelo sao a distancia e o dano delas ja era
   bloqueado (sombra so cai pra espada/garra), mas o
   congelamento segurava ela parada sem espada/garra --
   igual ao veneno abaixo. */
static void congelar_inimigo(Inimigo *e, int tempo) {
  if (e->tipo == E_SOMBRA) return;
  if (e->tipo == E_CAPACETE && e->estado == 0) return;
  if (e->congela < tempo) e->congela = tempo;
}
/* Veneno idem: a NUVEM TOXICA envenenava a SOMBRA e o
   capacete FECHADO e o tick ignorava as duas defesas,
   embora o dano direto do mesmo chip respeite (sombra so
   cai pra espada/garra; so QUEBRA TOTAL anuncia ignorar
   capacete) e lava/mina/bomba tambem respeitem. Efeito
   bloqueado nao pega; envenenado aberto que fecha nao
   leva tick enquanto fechado (o tick abaixo respeita a
   defesa e a duracao corre), e veneno fraco nunca encurta
   o maior. */
static void envenenar_inimigo(Inimigo *e, int tempo) {
  if (e->tipo == E_SOMBRA) return;
  if (e->tipo == E_CAPACETE && e->estado == 0) return;
  if (e->veneno < tempo) e->veneno = tempo;
}
static int etapa_completa(void); /* definida junto da virada */
static void dano_jogador(int dano) {
  /* quem fecha primeiro no quadro vence: cota completa e
     ninguem vivo (tiro/mina/veneno/lava/bomba viva fecharam
     antes neste quadro) e a fase ja esta ganha, entao o dano
     posterior nao derruba nem gasta barreira/reflexo antes
     da virada, que so roda depois dos botoes */
  if (j_invuln > 0 || escudo_timer > 0 || estado != T_LUTA ||
      etapa_completa()) return;
  /* espelho devolve o dano que chega de verdade: a parte que
     a barreira absorve nao foi recebida (igual escudo/
     invulneravel, que bloqueiam a devolucao, e teia/roubo,
     que a barreira total ja segurava). Barreira so e gasta
     depois da devolucao, pra quem fecha a cota nela nao
     gastar barreira/HP (regra logo abaixo). */
  int dano_que_chega = dano - (barreira_hp < dano ? barreira_hp
                                                  : dano);
  if (reflexo_timer > 0 && dano_que_chega > 0) {
    int alvo = -1, dist = 99;
    for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
      int d = abs(inimigos[i].col - j_col) + abs(inimigos[i].lin - j_lin);
      if (d < dist) { dist = d; alvo = i; }
    }
    if (alvo >= 0) dano_inimigo(alvo, dano_que_chega, 1);
    efeito(EF_ANEL, j_x, j_y - 22, COR(190, 245, 255), 14);
    /* reflexo derrubou o ultimo da cota: fechou primeiro,
       o golpe nao derruba nem gasta a barreira */
    if (etapa_completa()) return;
  }
  if (barreira_hp > 0) { /* barreira absorve antes do HP */
    int absorve = barreira_hp < dano ? barreira_hp : dano;
    barreira_hp -= absorve; dano -= absorve;
    numero_flutuante(j_x, j_y - 56, absorve, COR(140, 230, 255));
    if (barreira_hp == 0) avisar("A BARREIRA QUEBROU!");
    if (dano <= 0) { j_invuln = 30; som(8); return; }
  }
  /* so marca dano na fase se o HP cair de verdade: barreira que
     absorve tudo preserva o bonus "sem dano", igual ao escudo */
  dano_na_fase = 1;
  j_hp -= dano; j_flash = 8; j_invuln = 45; carregando = 0; carga = 0;
  numero_flutuante(j_x, j_y - 56, dano, COR(255, 110, 110));
  if (tremor < 6) tremor = 6;
  explodir(j_x, j_y - 18, COR(255, 90, 90), 8);
  som(4);
  if (j_hp <= 0) {
    j_hp = 0; vitoria = 0; fim_timer = 0; estado = T_FIM;
    if (pontuacao > recorde) recorde = pontuacao;
    salvar(); /* moedas e pasta ficam guardadas mesmo caindo */
    musica_pedida = 0;
  }
}
static void atirar_ex(int dono, int col, int lin, int dano, int tipo,
                      int alvo, int efeito_tiro) {
  /* sem nenhum tiro em voo o carimbo recomeca: a ordem so
     compara tiros vivos ao mesmo tempo, e assim o contador
     nunca chega perto de virar */
  int algum = 0;
  for (int i = 0; i < 32; i++) if (tiros[i].ativo) algum = 1;
  if (!algum) tiro_ordem = 0;
  for (int i = 0; i < 32; i++) if (!tiros[i].ativo) {
    Tiro *t = &tiros[i]; memset(t, 0, sizeof *t);
    t->ativo = 1; t->dono = dono; t->col = col; t->lin = lin;
    t->ordem = ++tiro_ordem;
    t->dano = dano; t->tipo = tipo; t->alvo = alvo; t->efeito = efeito_tiro;
    /* direcao pelo lado do alvo: com AREA DUPLA o jogador
       avanca pra coluna 4 e o inimigo de tiro que ficou na
       3 atirava pra esquerda, pra longe dele (canhao, aranha,
       bomba e capacete inofensivos atras do jogador). Tiro de
       inimigo atras vai pra direita; na frente, esquerda de
       sempre. Tiro do jogador continua pra direita. */
    int dir = dono == 0 || col < j_col ? 1 : -1;
    t->x = centro_x(col) + 16 * dir;
    t->y = centro_y(lin) - 22;
    t->vx = (dono == 0 ? 5.2f : 4.2f) * dir;
    if (tipo == 3) t->vx = (dono == 0 ? 8.0f : 6.0f) * dir; /* canhao */
    if (tipo == 4) { /* bomba em arco rumo ao lado do alvo */
      t->vx = 3.2f * dir; t->vy = -3.4f;
    }
    if (tipo == 8) t->vx = 2.6f * dir;                    /* pesado */
    if (tipo == 12 || tipo == 13) t->vx = 3.6f * dir;     /* teia/moeda */
    return;
  }
}
static void atirar(int dono, int col, int lin, int dano, int tipo, int alvo) {
  atirar_ex(dono, col, lin, dano, tipo, alvo, 0);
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
/* ---------- efeitos dos 48 chips ---------- */
/* devolve o HP que entrou de verdade: perto do teto o numero
   flutuante e o aviso mostravam a cura nominal inteira (HP
   cheio exibia "+80" sem curar nada) */
static int curar_jogador(int qtd) {
  int antes = j_hp;
  j_hp += qtd; if (j_hp > j_hp_max) j_hp = j_hp_max;
  int curou = j_hp - antes;
  explodir(j_x, j_y - 24, COR(120, 255, 150), 14);
  if (curou > 0)
    numero_flutuante(j_x, j_y - 56, curou, COR(130, 255, 160));
  for (int k = 0; k < 4; k++)
    efeito(EF_CRUZ, j_x - 14 + k * 9, j_y - 12 - k * 3,
           COR(140, 255, 170), 30 + k * 5);
  return curou;
}
static void dano_todos(int dano, int lamina) {
  for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
    dano_inimigo(i, dano, lamina);
}
static void dano_cruz(int col, int lin, int dano, int lamina) {
  for (int i = 0; i < 8; i++)
    if (inimigos[i].ativo &&
        abs(inimigos[i].col - col) + abs(inimigos[i].lin - lin) <= 1)
      dano_inimigo(i, dano, lamina);
  explodir(centro_x(col < 0 ? 0 : col > 5 ? 5 : col),
           centro_y(lin) - 20, COR(255, 190, 110), 16);
}
static void dano_coluna(int col, int dano, int lamina) {
  /* coluna fora da grade nao existe: nao dobrar sobre a 5
     (LAMINA SOMBRIA na coluna 4 acertava a 5 duas vezes) */
  if (col < 0 || col > 5) return;
  for (int i = 0; i < 8; i++)
    if (inimigos[i].ativo && inimigos[i].col == col)
      dano_inimigo(i, dano, lamina);
  for (int l = 0; l < 3; l++)
    efeito(EF_CORTE, centro_x(col), centro_y(l) - 22,
           COR(190, 250, 255), 13);
}
static int inimigo_extremo(int mais_forte) {
  int alvo = -1, ref = mais_forte ? -1 : 99999;
  for (int i = 0; i < 8; i++) if (inimigos[i].ativo &&
      (mais_forte ? inimigos[i].hp > ref : inimigos[i].hp < ref)) {
    ref = inimigos[i].hp; alvo = i;
  }
  return alvo;
}
/* coluna inimiga mirando 2 paineis a frente, mas nunca uma
   coluna do jogador: recuado (ou com area roubada) o j_col + 2
   ainda e territorio proprio, e a descricao promete coluna
   inimiga (PAINEL LAVA queimava o proprio chao, PAREDE DE
   FOGO nao acertava ninguem) */
static int coluna_inimiga_alvo(void) {
  int col = j_col + 2;
  if (col <= limite_col_jogador()) col = limite_col_jogador() + 1;
  return col > 5 ? 5 : col;
}
static void usar_chip(int chip) {
  int dano = CHIPS[chip].dano;
  som(5);
  switch (chip) {
    case 0: atirar(0, j_col, j_lin, dano, 3, -1); break;
    case 1: dano_coluna(j_col + 1, dano, 1); break;
    case 2:
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].lin == j_lin &&
            inimigos[i].col > j_col && inimigos[i].col <= j_col + 2)
          dano_inimigo(i, dano, 1);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(190, 250, 255), 13);
      break;
    case 3: atirar(0, j_col, j_lin, dano, 4, -1); break;
    case 4: { char buf[32];
      snprintf(buf, sizeof buf, "+%d HP", curar_jogador(80));
      avisar(buf); } break;
    case 5:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        efeito(EF_RAIO, inimigos[i].x, inimigos[i].y - 24,
               COR(255, 240, 130), 16);
      dano_todos(dano, 0); avisar("TROVÃO EM TODOS!"); break;
    case 6: atirar(0, j_col, j_lin, dano, 5, -1); break;
    case 7:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        congelar_inimigo(&inimigos[i], 130);
      dano_todos(dano, 0); avisar("GELO: INIMIGOS CONGELADOS!"); break;
    case 8: /* rouba 1 coluna; se a dupla ja roubou 2, so renova
               o tempo (nunca encolhe o territorio ja roubado) */
      if (area_extra < 1) {
        area_extra = 1; avisar("ÁREA ROUBADA! +1 COLUNA");
      } else avisar("ÁREA RENOVADA!");
      area_timer = 600; break;
    case 9: escudo_timer = 260; avisar("ESCUDO ATIVO!"); break;
    case 10: atirar(0, j_col, j_lin, dano, 6, inimigo_extremo(1)); break;
    case 11: { int alvo = inimigo_na_frente(j_col, j_lin);
      if (alvo >= 0) {
        /* so racha painel normal: nao apaga lava/gelo/buraco */
        if (paineis[inimigos[alvo].col][inimigos[alvo].lin] == P_NORMAL)
          paineis[inimigos[alvo].col][inimigos[alvo].lin] = P_RACHADO;
        dano_inimigo(alvo, dano, 1);
      } } break;
    case 12: /* canhao duplo */
      atirar(0, j_col, j_lin, dano, 3, -1);
      atirar(0, j_col > 0 ? j_col - 1 : 0, j_lin, dano, 3, -1);
      break;
    case 13: atirar(0, j_col, j_lin, dano, 8, -1); tremor = 4; break;
    case 14: /* espada curta: so o painel da frente (a cruz e o
                chip 15) + passo protegido */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col == j_col + 1 &&
            inimigos[i].lin == j_lin)
          dano_inimigo(i, dano, 1);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(190, 250, 255), 13);
      if (j_invuln < 50) j_invuln = 50;
      break;
    case 15: dano_cruz(j_col + 1, j_lin, dano, 1);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(255, 240, 170), 15);
      break;
    case 16: /* lamina sombria: 2 colunas, 3 linhas */
      dano_coluna(j_col + 1, dano, 1);
      dano_coluna(j_col + 2, dano, 1);
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 22,
               COR(180, 80, 255), 24);
      avisar("LÂMINA SOMBRIA!"); break;
    case 17: atirar_ex(0, j_col, j_lin, dano, 4, -1, 5); break;
    case 18: { /* mina no painel do inimigo da frente; sem alvo
                na linha, coluna inimiga de verdade (j_col + 2
                recuado ou com area dupla ainda e painel do
                jogador, onde a mina nao espera inimigo) */
      int alvo = inimigo_na_frente(j_col, j_lin);
      int mc = alvo >= 0 ? inimigos[alvo].col : coluna_inimiga_alvo();
      int ml = alvo >= 0 ? inimigos[alvo].lin : j_lin;
      /* sem nenhuma mina plantada o carimbo recomeca: a ordem
         so compara minas vivas ao mesmo tempo (igual aos tiros) */
      int alguma = 0;
      for (int k = 0; k < 6; k++) if (minas[k].ativo) alguma = 1;
      if (!alguma) mina_ordem = 0;
      /* campo cheio (6 minas): a nova substitui a mais velha
         (menor ordem), igual aos buffs que renovam -- antes o
         chip saia da fila, o aviso dizia "MINA PLANTADA!" e
         nenhuma mina nascia. Alcancavel com RELOGIO PARADO
         enchendo a barra pro Custom seguinte, ou com minas
         que atravessaram de fase. */
      int slot = -1;
      for (int k = 0; k < 6; k++) if (!minas[k].ativo) { slot = k; break; }
      if (slot < 0) {
        slot = 0;
        for (int k = 1; k < 6; k++)
          if (minas[k].ordem < minas[slot].ordem) slot = k;
      }
      { int k = slot;
        /* buraco nao recebe inimigo: mina la nunca dispararia
           ao pisar, entao planta no painel inimigo pisavel
           mais perto (sem nenhum, planta onde mirou mesmo e o
           resgate tenta nos quadros seguintes) */
        if (paineis[mc][ml] == P_BURACO) {
          int pc, pl;
          if (escolher_painel_mina(k, mc, ml, &pc, &pl)) {
            mc = pc; ml = pl;
          }
        }
        minas[k].ativo = 1; minas[k].col = mc; minas[k].lin = ml;
        minas[k].timer = 420; minas[k].dano = dano;
        minas[k].ordem = ++mina_ordem;
      }
      avisar("MINA PLANTADA!"); } break;
    case 19: { char buf[40]; regen_timer = 600;
      snprintf(buf, sizeof buf, "+%d HP E REGENERAÇÃO",
               curar_jogador(180));
      avisar(buf); } break;
    case 20: curar_jogador(j_hp_max); avisar("HP TOTAL!"); break;
    case 21:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        efeito(EF_RAIO, inimigos[i].x, inimigos[i].y - 24,
               COR(255, 240, 130), 16);
        congelar_inimigo(&inimigos[i], 70);
      }
      dano_todos(dano, 0); avisar("RAIO EM CADEIA!"); break;
    case 22: for (int k = 0; k < 3; k++) {
        /* sorteia entre os vivos, como a descricao promete
           (antes os 3 raios caiam sempre no mais forte) */
        int lista[8], n = 0;
        for (int i = 0; i < 8; i++) if (inimigos[i].ativo) lista[n++] = i;
        if (!n) break;
        int alvo = lista[rnd_n(n)];
        efeito(EF_RAIO, inimigos[alvo].x, inimigos[alvo].y - 24,
               COR(255, 240, 130), 16);
        dano_inimigo(alvo, dano, 0);
      }
      avisar("CHUVA DE RAIOS!"); break;
    case 23: atirar_ex(0, j_col, j_lin, dano, 5, -1, 3); break;
    case 24: { int col = coluna_inimiga_alvo();
      for (int l = 0; l < 3; l++)
        explodir(centro_x(col), centro_y(l) - 20, COR(255, 140, 60), 12);
      dano_coluna(col, dano, 0); avisar("PAREDE DE FOGO!"); } break;
    case 25: atirar_ex(0, j_col, j_lin, dano, 3, -1, 1); break;
    case 26:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        congelar_inimigo(&inimigos[i], 230);
      dano_todos(dano, 0); avisar("NEVASCA! TUDO CONGELADO"); break;
    case 27:
      avisar(area_extra >= 2 ? "ÁREA RENOVADA!"
                             : "ÁREA DUPLA! +2 COLUNAS");
      area_extra = 2; area_timer = 600; break;
    case 28: barreira_hp = 120; avisar("BARREIRA DE 120!"); break;
    case 29: reflexo_timer = 480; avisar("ESPELHO ATIVO!"); break;
    case 30: { /* triplo: um missil em cada inimigo primeiro
                (forte, fraco e o restante); so repete alvo
                quando ha menos inimigos que misseis -- antes
                dois iam no mais fraco e o do meio era
                ignorado mesmo com 3 vivos */
      int escolhidos[3] = {-1, -1, -1};
      for (int k = 0; k < 3; k++) {
        int mais_forte = k != 1, alvo = -1;
        int ref = mais_forte ? -1 : 99999;
        for (int i = 0; i < 8; i++) if (inimigos[i].ativo &&
            i != escolhidos[0] && i != escolhidos[1] &&
            (mais_forte ? inimigos[i].hp > ref
                        : inimigos[i].hp < ref)) {
          ref = inimigos[i].hp; alvo = i;
        }
        if (alvo < 0) alvo = inimigo_extremo(1);
        escolhidos[k] = alvo;
        atirar(0, j_col, j_lin, dano, 6, alvo);
      } } break;
    case 31: { int alvo = inimigo_na_frente(j_col, j_lin);
      if (alvo >= 0) {
        if (paineis[inimigos[alvo].col][inimigos[alvo].lin] == P_NORMAL)
          paineis[inimigos[alvo].col][inimigos[alvo].lin] = P_RACHADO;
        dano_inimigo_ex(alvo, dano, 1, 1);
      }
      tremor = 6; } break;
    case 32: /* vento: linha da frente + empurra (quem esta
                atras do jogador nao leva vento nem e empurrado
                pra cima do painel dele; buraco nao recebe).
                Resolve do mais a frente pro mais atras: em
                ordem de slot, o empurrao do de tras batia no
                da frente ainda nao empurrado (ou morto so
                depois) e a fila andava ou nao conforme o
                reuso de slot, nao conforme o campo. Quem
                bloqueou o dano (sombra a distancia, capacete
                fechado) tambem nao e empurrado: efeito
                bloqueado nao pega, igual gelo/veneno */
      for (int c = 5; c > j_col; c--)
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo && inimigos[i].lin == j_lin &&
              inimigos[i].col == c) {
            int pegou = dano_inimigo(i, dano, 0);
            if (pegou > 0 && inimigos[i].ativo)
              mover_inimigo(&inimigos[i], inimigos[i].col + 1,
                            inimigos[i].lin);
          }
      avisar("VENTO CORTE!"); break;
    case 33: { /* furacao: puxa todos pra frente, pra primeira
                coluna inimiga que nao seja buraco na linha.
                Resolve do mais a frente (menor coluna) pro
                mais atras: em ordem de slot, quem estava
                atras pegava o painel da frente se o slot
                dele fosse menor (e o da frente parava uma
                coluna depois), ou o da frente morria so
                depois do puxao do de tras -- mesmo campo,
                resultado pelo reuso de slot, igual ao vento.
                Quem bloqueou o dano (sombra a distancia,
                capacete fechado) tambem nao e puxado, igual
                ao empurrao do vento acima */
      int ordem[8], n = 0;
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        ordem[n++] = i;
      for (int a = 1; a < n; a++) {
        int v = ordem[a], b = a - 1;
        while (b >= 0 &&
               inimigos[ordem[b]].col > inimigos[v].col) {
          ordem[b + 1] = ordem[b]; b--;
        }
        ordem[b + 1] = v;
      }
      for (int k = 0; k < n; k++) {
        int i = ordem[k];
        if (!inimigos[i].ativo) continue;
        int pegou = dano_inimigo(i, dano, 0);
        if (pegou > 0 && inimigos[i].ativo) {
          int destino = limite_col_jogador() + 1;
          while (destino < 5 &&
                 !painel_livre_inimigo(&inimigos[i], destino,
                                       inimigos[i].lin))
            destino++;
          mover_inimigo(&inimigos[i], destino, inimigos[i].lin);
        }
      }
      explodir(j_x + 60, j_y - 24, COR(170, 240, 255), 26);
      avisar("FURACÃO!"); } break;
    case 34:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        envenenar_inimigo(&inimigos[i], 360);
      dano_todos(dano, 0); avisar("NUVEM TÓXICA!"); break;
    case 35: { int alvo = inimigo_na_frente(j_col, j_lin);
      /* cura metade do que drenou de verdade: capacete fechado
         bloqueia tudo e nao cura nada; se o dreno derrubou o
         ultimo da cota, a fase fechou no golpe e a cura nao
         cai depois do fim (quem fecha primeiro vence) */
      if (alvo >= 0) {
        int drenado = dano_inimigo(alvo, dano, 1);
        if (drenado > 0 && !etapa_completa())
          curar_jogador(drenado / 2);
      }
      avisar("DRENO VITAL!"); } break;
    case 36: { int col = coluna_inimiga_alvo();
      /* so painel normal vira lava (como o gelo): buraco nao
         vira lava pisavel nem rachado/gelo somem de graca */
      for (int l = 0; l < 3; l++)
        if (paineis[col][l] == P_NORMAL) paineis[col][l] = P_LAVA;
      dano_coluna(col, dano, 0); avisar("PAINÉIS DE LAVA!"); } break;
    case 37: /* so os paineis inimigos de verdade: coluna ja
                roubada pela AREA/DUPLA e do jogador e nao
                vira gelo escorregadio debaixo dele */
      for (int c = limite_col_jogador() + 1; c < 6; c++)
        for (int l = 0; l < 3; l++)
          if (paineis[c][l] == P_NORMAL) paineis[c][l] = P_GELO;
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        congelar_inimigo(&inimigos[i], 50);
      dano_todos(dano, 0); avisar("CHÃO DE GELO!"); break;
    case 38:
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
        if (paineis[c][l] == P_RACHADO || paineis[c][l] == P_BURACO)
          paineis[c][l] = P_NORMAL;
      curar_jogador(50); avisar("PAINÉIS REPARADOS!"); break;
    case 39: /* troca o aliado, mas nunca encurta o tempo que
                o aliado anterior (ex.: torre de 720) ja tinha.
                O dano inicial e a distancia, igual aos tiros
                guiados dele e a todos os outros chips em
                todos: com a flag de lamina ele era o unico
                que acertava a SOMBRA sem espada/garra. */
      aliado_tipo = 1;
      if (aliado_timer < 600) aliado_timer = 600;
      dano_todos(dano, 0); avisar("FANTASMA ALIADO!"); break;
    case 40: dano_coluna(j_col + 1, dano, 1); tremor = 8;
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 24,
               COR(200, 170, 120), 30);
      avisar("GOLEM DE DADOS!"); break;
    case 41: aliado_tipo = 2;
      if (aliado_timer < 720) aliado_timer = 720;
      avisar("TORRE VIGIA ATIVA!"); break;
    case 42: buster_timer = 720; avisar("BUSTER TURBO! DANO x2"); break;
    case 43: passo_timer = 720; j_lento = 0;
      if (j_invuln < 60) j_invuln = 60;
      avisar("PASSO RÁPIDO!"); break;
    case 44:
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo)
        congelar_inimigo(&inimigos[i], 200);
      custom_medidor = 720; avisar("TEMPO PARADO! BARRA CHEIA"); break;
    case 45: for (int k = 0; k < 5; k++) {
        int lista[8], n = 0;
        for (int i = 0; i < 8; i++) if (inimigos[i].ativo) lista[n++] = i;
        if (!n) break;
        int alvo = lista[rnd_n(n)];
        explodir(inimigos[alvo].x, inimigos[alvo].y - 24,
                 COR(255, 170, 80), 18);
        dano_cruz(inimigos[alvo].col, inimigos[alvo].lin, dano, 0);
      }
      tremor = 6; avisar("CHUVA DE METEOROS!"); break;
    case 46: /* eco repete o ultimo chip (sem eco do eco) */
      if (ultimo_chip >= 0 && ultimo_chip != 46) {
        avisar("ECO DE CHIP!");
        usar_chip(ultimo_chip);
        return;
      }
      avisar("ECO SEM CHIP ANTERIOR"); break;
    case 47: dano_todos(dano, 0);
      /* idem dreno: fechou a cota no dano, as +50 nao caem
         depois do fim; aviso com o que entrou de verdade,
         nao as 50 nominais cortadas pelo teto */
      if (!etapa_completa()) {
        char buf[40];
        snprintf(buf, sizeof buf, "+%d MOEDAS DE DADOS!",
                 ganhar_moedas(50, j_x, j_y - 70));
        avisar(buf);
      } break;
  }
  if (chip != 46) ultimo_chip = chip;
}
static void usar_especial(void) {
  if (especial_medidor < 100) { avisar("ESPECIAL AINDA CARREGANDO..."); som(8); return; }
  especial_medidor = 0; som(6);
  j_ataque = 16; tremor = 7;
  efeito(EF_FLASH, j_x + 30, j_y - 24, PERSONAGENS[jogador].cor2, 16);
  avisar(PERSONAGENS[jogador].especial);
  switch (jogador) {
    case 0: /* darkness: garras em 2 colunas */
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col > j_col &&
            inimigos[i].col <= j_col + 2)
          dano_inimigo(i, 120, 1);
      explodir(centro_x(j_col + 1), centro_y(j_lin) - 22, COR(180, 80, 255), 26);
      efeito(EF_CORTE, centro_x(j_col + 1), centro_y(j_lin) - 22,
             COR(215, 160, 255), 15);
      break;
    case 1: /* batuta: onda sismica na linha + racha paineis */
      for (int c = j_col + 1; c < 6; c++)
        if (paineis[c][j_lin] == P_NORMAL) paineis[c][j_lin] = P_RACHADO;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].lin == j_lin &&
            inimigos[i].col > j_col) /* onda vai pra frente,
               igual aos paineis que ela racha: quem invadiu
               atras do jogador nao leva o golpe */ 
          dano_inimigo(i, 130, 0);
      break;
    case 2: /* nuscas: apaga e congela todos */
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        congelar_inimigo(&inimigos[i], 200);
        dano_inimigo(i, 70, 0); }
      break;
    case 3: { /* piu: 3 notas guiadas, uma em cada inimigo
                primeiro (do mais fraco pro mais forte); so
                repete alvo com menos de 3 vivos -- antes as
                3 iam no mais fraco e, se ele caia na primeira,
                as outras perdiam o alvo e seguiam retas,
                ignorando o resto do campo (igual ao missil
                triplo antes da correcao) */
      int escolhidos[3] = {-1, -1, -1};
      for (int k = 0; k < 3; k++) {
        int alvo = -1, menor = 99999;
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo && i != escolhidos[0] &&
              i != escolhidos[1] && inimigos[i].hp < menor) {
            menor = inimigos[i].hp; alvo = i; }
        if (alvo < 0) alvo = inimigo_extremo(0);
        escolhidos[k] = alvo;
        atirar(0, j_col, j_lin, 55, 6, alvo);
      } }
      break;
    case 4: { /* mushi: puxa o mais perto e arremessa */
      int alvo = -1, dist = 99;
      for (int i = 0; i < 8; i++) if (inimigos[i].ativo) {
        int d = abs(inimigos[i].col - j_col) + abs(inimigos[i].lin - j_lin);
        if (d < dist) { dist = d; alvo = i; }
      }
      if (alvo >= 0) {
        /* bate primeiro: capacete FECHADO bloqueia o dano e
           tambem nao e arremessado (efeito bloqueado nao
           pega, igual vento/furacao/gelo/veneno); quem levou
           o golpe e arremessado pra frente do jogador, mas
           nao pra buraco/ocupado */
        int pegou = dano_inimigo(alvo, 150, 1);
        if (pegou > 0 && inimigos[alvo].ativo)
          mover_inimigo(&inimigos[alvo], j_col + 1, j_lin);
      } } break;
    case 5: { /* alex: ataca pelas costas do mais forte */
      int alvo = -1, maior = -1;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].hp > maior) {
          maior = inimigos[i].hp; alvo = i; }
      if (alvo >= 0) dano_inimigo(alvo, 140, 1);
      explodir(j_x, j_y - 20, COR(120, 200, 255), 20);
      } break;
  }
}

static void abrir_custom(int b_segurado) {
  cancelar_carga_buster_ex(b_segurado);
  /* voltou com B sem confirmar: reabre a mesma mao, com as
     marcas e o cursor de onde parou (voltar nao pode virar
     sorteio novo ate vir chip bom). Mao nova so depois de
     confirmar ou numa partida nova. */
  if (!mao_valida) {
    for (int i = 0; i < 5; i++) {
      mao_chip[i] = chip_aleatorio_tem(); /* so chips da sua pasta */
      /* codigo do proprio chip na maioria das vezes, senao * */
      mao_codigo[i] = rnd_n(4) == 0 ? 5 : CHIPS[mao_chip[i]].codigo;
      mao_sel[i] = 0;
    }
    mao_cursor = 0;
    mao_valida = 1;
  }
  estado = T_CUSTOM; som(7);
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
  /* confirmar troca a fila pelos marcados (regra classica);
     quem nao quer trocar volta com B/SELECT sem gastar a
     barra nem a fila, e a mao fica guardada pra reabrir
     igual (sem sortear de novo). */
  mao_valida = 0;
  fila_n = 0;
  for (int i = 0; i < 5; i++) if (mao_sel[i]) fila_chips[fila_n++] = mao_chip[i];
  custom_medidor = 0; estado = T_LUTA; som(7);
  if (fila_n) avisar("CHIPS PRONTOS! APERTE A");
}

/* Etapa/fase ja ganha (cota batida e ninguem vivo): recurso
   nenhum gasta depois disso. A virada fica depois dos botoes,
   entao sem este guarda o A que fechava levava o Y junto, o
   Y que fechava abria Custom/pausa em vez da loja e, no
   quadro seguinte ao tiro/mina que fechou, A/Y gastavam a toa
   antes da loja. Fila, barra e especial atravessam intactos. */
static int etapa_completa(void) {
  return !modo_infinito && !inimigos_vivos() &&
         !(rei_pendente && etapa == 1) &&
         (etapa == 0 ? abatidos_f >= cota_fantasmas
                     : abatidos_v >= cota_virus);
}
/* Vira a etapa ou fecha a fase; devolve 1 se a fase fechou
   (loja/fim) e o quadro de luta acaba aqui. */
static int fechar_etapa_ou_fase(void) {
  if (!etapa_completa()) return 0;
  if (etapa == 0) {
    etapa = 1; spawn_timer = 60;
    mostrar_faixa("AGORA OS VÍRUS!");
    avisar("AGORA OS VÍRUS! CUIDADO!");
    som(6);
    return 0;
  }
  ganhar_pontos(1000 * fase);
  /* bonus de fase: moedas extras, dobrado sem tomar dano;
     ultimo_bonus guarda o que entrou de verdade, pra mensagem
     da loja nao prometer o nominal cortado pelo teto */
  ultimo_bonus = ganhar_moedas(
      40 * fase + (dano_na_fase ? 0 : 60 + 40 * fase), j_x, j_y - 80);
  /* sem chance de coletar antes da loja/fim: item, mina,
     fila e efeitos ativos atravessam pra proxima fase (na
     final, chip novo entra na pasta antes do salvar) */
  guardar_pendentes_da_fase(fase >= TOTAL_FASES);
  if (fase >= TOTAL_FASES) {
    vitoria = 1; fim_timer = 0; estado = T_FIM;
    if (pontuacao > recorde) recorde = pontuacao;
    fase_liberada = TOTAL_FASES;
    cont_fase = 0; /* zerou: nao ha o que continuar */
    salvar(); musica_pedida = 0;
  } else {
    if (fase + 1 > fase_liberada) fase_liberada = fase + 1;
    j_hp += j_hp_max / 3; if (j_hp > j_hp_max) j_hp = j_hp_max;
    /* Continuar daqui retoma na proxima fase, ja curado e com
       os pontos do bonus, mesmo fechando o jogo na loja */
    cont_pers = jogador; cont_fase = fase + 1;
    cont_pontos = pontuacao; cont_hp = j_hp;
    salvar();
    /* entre fases: loja de chips com as moedas ganhas */
    loja_volta = T_LUTA; loja_proxima_fase = fase + 1;
    loja_confirmando = 0; estado = T_LOJA; musica_pedida = 0;
    snprintf(loja_msg, sizeof loja_msg,
             dano_na_fase ? "FASE %d COMPLETA! BÔNUS +%d MOEDAS"
                          : "SEM DANO! BÔNUS +%d MOEDAS",
             fase, ultimo_bonus);
    loja_msg_timer = 9999;
  }
  return 1;
}

/* Coleta do item no painel pisado: vale pro painel do passo
   e pro fim do escorregao no gelo (item em gelo continua
   coletavel pisando, o escorregao nao pula por cima dele).
   Chip conhecido com a fila cheia fica no painel. */
static void coletar_itens_no_painel(void) {
  for (int k = 0; k < 6; k++)
    if (itens[k].ativo && itens[k].col == j_col &&
        itens[k].lin == j_lin) {
      if (itens[k].chip < 0 && j_hp >= j_hp_max) {
        /* HP cheio: fragmento nao e gasto a toa avisando
           "+0 HP"; fica no painel pra coletar depois de
           tomar dano, igual chip conhecido com a fila cheia */
        avisar("HP CHEIO! FRAGMENTO FICA AÍ");
      } else if (itens[k].chip < 0) {
        itens[k].ativo = 0;
        /* mesmo ganho real do curar_jogador, sem as particulas
           dele: o fragmento tem efeito proprio */
        int antes = j_hp;
        j_hp += 30; if (j_hp > j_hp_max) j_hp = j_hp_max;
        if (j_hp > antes)
          numero_flutuante(j_x, j_y - 56, j_hp - antes,
                           COR(130, 255, 160));
        efeito(EF_CRUZ, j_x, j_y - 16, COR(140, 255, 170), 28);
        char buf[40];
        snprintf(buf, sizeof buf, "FRAGMENTO +%d HP", j_hp - antes);
        avisar(buf);
      } else if (!chip_tem(itens[k].chip)) {
        chip_dar(itens[k].chip); salvar();
        char buf[64];
        snprintf(buf, sizeof buf, "CHIP NOVO: %s!",
                 CHIPS[itens[k].chip].nome);
        avisar(buf);
        if (fila_n < 5) fila_chips[fila_n++] = itens[k].chip;
        itens[k].ativo = 0;
      } else if (fila_n < 5) {
        fila_chips[fila_n++] = itens[k].chip;
        char buf[64];
        snprintf(buf, sizeof buf, "CHIP %s! APERTE A",
                 CHIPS[itens[k].chip].nome);
        avisar(buf);
        itens[k].ativo = 0;
      } else avisar("FILA CHEIA! USE UM CHIP (A)");
      som(7);
    }
}

static void atualizar_luta(Entrada in) {
  const Personagem *p = &PERSONAGENS[jogador];
  drops_adiados_n = 0; /* so vale a coleta deste quadro */
  /* cota ja completa no comeco do quadro (tiro/mina/veneno
     fecharam no quadro anterior): vira a etapa ou fecha a
     fase direto, sem tickar nada antes -- senao aliado/
     escudo/reflexo/buster/passo/regen/area/mina gastavam o
     ultimo quadro (ou sumiam) antes de atravessar pra
     proxima fase, a regen curava, a barra enchia, o item
     coletava e o buster disparava depois da fase ganha */
  if (etapa_completa()) { fechar_etapa_ou_fase(); return; }
  if (mover_cd > 0) mover_cd--;
  if (tiro_cd > 0) tiro_cd--;
  if (j_flash > 0) j_flash--;
  if (j_invuln > 0) j_invuln--;
  if (escudo_timer > 0) escudo_timer--;
  if (reflexo_timer > 0) reflexo_timer--;
  if (buster_timer > 0) buster_timer--;
  if (passo_timer > 0) passo_timer--;
  if (j_lento > 0) j_lento--;
  if (regen_timer > 0 && --regen_timer % 30 == 0 && j_hp < j_hp_max) j_hp++;
  /* aliado invocado atira sozinho */
  if (aliado_timer > 0) {
    aliado_timer--;
    if (aliado_timer % 55 == 0 && inimigos_vivos()) {
      if (aliado_tipo == 1)
        atirar(0, j_col, j_lin, 25, 6, inimigo_extremo(0));
      else atirar(0, j_col, j_lin, 30, 3, -1);
    }
    if (aliado_timer == 0) aliado_tipo = 0;
  }
  /* minas plantadas explodem ao pisar ou no fim do tempo,
     da mais velha pra mais nova (carimbo de plantio, nao o
     slot: mina nova em slot livre baixo nao passa na frente
     da velha em slot alto, senao quem explode -- e quem
     sobra -- dependia do reuso de slot). Cota fechada por
     uma mina neste quadro: as seguintes nao tickam nem
     gastam depois do fim, atravessam inteiras pra proxima
     etapa/fase (quem fecha primeiro vence). Empate de
     carimbo (mina montada direto) mantem a ordem do slot. */
  int ordem_minas[6], n_minas = 0;
  for (int k = 0; k < 6; k++) if (minas[k].ativo)
    ordem_minas[n_minas++] = k;
  for (int a = 1; a < n_minas; a++) {
    int v = ordem_minas[a], b = a - 1;
    while (b >= 0 && minas[ordem_minas[b]].ordem > minas[v].ordem) {
      ordem_minas[b + 1] = ordem_minas[b]; b--;
    }
    ordem_minas[b + 1] = v;
  }
  for (int n = 0; n < n_minas; n++) {
    if (etapa_completa()) break;
    int k = ordem_minas[n];
    if (!minas[k].ativo) continue;
    int pisou = 0;
    for (int i = 0; i < 8; i++)
      if (inimigos[i].ativo && inimigos[i].col == minas[k].col &&
          inimigos[i].lin == minas[k].lin) pisou = 1;
    if (pisou || --minas[k].timer <= 0) {
      dano_cruz(minas[k].col, minas[k].lin, minas[k].dano, 0);
      som(3); tremor = 4; minas[k].ativo = 0;
    }
  }
  /* resto do quadro depois das minas: se a mina fechou a
     cota, nada aqui gasta/ganha depois do fim -- area nao
     expira (atravessa pendente com o timer que tinha, sem
     empurrar o jogador nem mover/apagar item da coluna
     roubada), barra nao enche, buraco nao se recupera e
     resgate de item/mina espera o quadro seguinte da
     virada, igual ao passo e ao A/Y/X/START guardados */
  if (area_timer > 0 && !etapa_completa() && --area_timer == 0) {
    area_extra = 0;
    if (j_col > 2) {
      /* volta pro painel livre mais perto (mesma linha primeiro,
         coluna mais a direita): cair direto na coluna 2 podia
         terminar em buraco ou no painel exato de um inimigo.
         Sem painel livre nenhum (tudo buraco ou inimigo), o
         ultimo recurso ainda evita o buraco: painel de inimigo
         sem lava primeiro, lava com inimigo depois, e so com
         tudo buraco cai na coluna 2 da mesma linha. Sair do
         rachado quebra ele uma vez so em qualquer volta. */
      int nc = -1, nl = j_lin;
      for (int nivel = 0; nivel < 3 && nc < 0; nivel++)
        for (int d = 0; d < 3 && nc < 0; d++)
          for (int l = 0; l < 3 && nc < 0; l++)
            if (abs(l - j_lin) == d)
              for (int c = 2; c >= 0; c--)
                if (nivel == 0 ? painel_livre_jogador(c, l)
                    : nivel == 1 ? paineis[c][l] != P_BURACO &&
                                   paineis[c][l] != P_LAVA
                                 : paineis[c][l] != P_BURACO) {
                  nc = c; nl = l; break;
                }
      if (paineis[j_col][j_lin] == P_RACHADO) {
        paineis[j_col][j_lin] = P_BURACO;
        painel_timer[j_col][j_lin] = 0;
      }
      if (nc >= 0) { j_col = nc; j_lin = nl; }
      else j_col = 2; /* tudo buraco: ultimo recurso */
    }
    /* item em coluna roubada volta junto: senao fica pra sempre
       onde o jogador nao pisa mais. Sem painel livre na area
       do jogador neste quadro (buracos ocupando o resto), ele
       espera onde esta e o resgate tenta de novo nos quadros
       seguintes (buraco se recupera, jogador anda) em vez de
       sumir com o fragmento/chip nao coletado */
    for (int k = 0; k < 6; k++)
      if (itens[k].ativo && itens[k].col > 2) {
        int ic, il;
        if (escolher_painel_item(k, &ic, &il)) {
          itens[k].col = ic; itens[k].lin = il;
        }
      }
    avisar("A ÁREA VOLTOU AO NORMAL");
  }
  if (custom_medidor < 720 && !etapa_completa()) custom_medidor++;
  /* paineis: rachado vira buraco, buraco se recupera, lava queima */
  if (!etapa_completa())
    for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
      if (paineis[c][l] == P_BURACO && ++painel_timer[c][l] > 480) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
    }
  if (paineis[j_col][j_lin] == P_LAVA && quadro % 45 == 0) dano_jogador(8);
  if (!etapa_completa()) {
    resgatar_itens_presos();
    resgatar_minas_presas();
  }
  if (estado != T_LUTA) return; /* lava derrubou o jogador */

  /* mover painel a painel (fiel ao Battle Network); oposto no
     mesmo quadro se cancela, e diagonal com destino bloqueado
     tenta um eixo de cada vez (como o explosivo ja fazia), em
     vez de perder os dois eixos apertados */
  int dc = (in.dir && !ant.dir) - (in.esq && !ant.esq);
  int dl = (in.baixo && !ant.baixo) - (in.cima && !ant.cima);
  if (dc && dl && !painel_livre_jogador(j_col + dc, j_lin + dl)) {
    if (painel_livre_jogador(j_col + dc, j_lin)) dl = 0;
    else if (painel_livre_jogador(j_col, j_lin + dl)) dc = 0;
  }
  /* etapa ja fechada neste quadro (mina fechou a cota antes
     do passo): nao anda nem coleta depois do fim -- o item
     (ja nascido ou drop do ultimo) atravessa pendente ou
     fica pro quadro seguinte da virada, igual ao A/Y/X/START */
  if ((dc || dl) && mover_cd == 0 && !etapa_completa()) {
    int nc = j_col + dc, nl = j_lin + dl;
    if (painel_livre_jogador(nc, nl)) {
      if (paineis[j_col][j_lin] == P_RACHADO) {
        paineis[j_col][j_lin] = P_BURACO; painel_timer[j_col][j_lin] = 0;
      }
      j_col = nc; j_lin = nl;
      mover_cd = passo_timer > 0 ? 3 :
                 j_lento > 0 ? p->velocidade * 2 : p->velocidade;
      j_movendo = 12;
      som(0);
      coletar_itens_no_painel(); /* painel pisado, gelo incluso */
      if (paineis[j_col][j_lin] == P_GELO) { /* gelo escorrega
          na direcao do passo inteiro: so horizontal nao
          escorregava andando pra cima/baixo (nem a parte
          vertical da diagonal) */
        int gc = j_col + dc, gl = j_lin + dl;
        if (painel_livre_jogador(gc, gl)) {
          j_col = gc; j_lin = gl;
          coletar_itens_no_painel(); /* fim do escorregao */
        }
      }
    }
  }
  nascer_drops_adiados(); /* coleta liberou slot: drop nasce */
  j_x += (centro_x(j_col) - j_x) * 0.45f;
  j_y += (centro_y(j_lin) - j_y) * 0.45f;

  /* buster: toque atira, segurar carrega o tiro forte */
  if (b_espera_soltar) {
    if (!in.b) b_espera_soltar = 0;
    carregando = 0; carga = 0;
  } else if (in.b && !etapa_completa()) {
    carregando = 1;
    if (carga < p->carga_tempo) carga++;
  } else if (carregando && !etapa_completa()) {
    carregando = 0;
    if (tiro_cd == 0) {
      int mult = buster_timer > 0 ? 2 : 1;
      if (carga >= p->carga_tempo) {
        atirar(0, j_col, j_lin, p->carga_dano * mult, 2, -1); /* perfura */
        som(6);
      } else {
        atirar(0, j_col, j_lin, p->buster * mult, 0, -1);
        som(1);
      }
      tiro_cd = 9; j_ataque = 9;
    }
    carga = 0;
  }
  /* L/R antes do A: L/R+A no mesmo quadro gira a fila e usa o
     chip que veio pra frente, nao o que ele quis pular */
  if (((in.l && !ant.l) || (in.r && !ant.r)) && !etapa_completa()) {
    if (fila_n > 1) { /* gira a fila de chips */
      int primeiro = fila_chips[0];
      for (int i = 1; i < fila_n; i++) fila_chips[i - 1] = fila_chips[i];
      fila_chips[fila_n - 1] = primeiro;
      som(0);
    }
  }
  /* A/Y/X/START so valem com a etapa ainda aberta: apertados
     junto do golpe que fecha (ou no quadro seguinte ao tiro/
     mina que fechou), nao gastam recurso nem abrem tela
     depois da fase ganha; a virada logo abaixo resolve */
  if (in.a && !ant.a && !etapa_completa()) {
    if (fila_n > 0) {
      j_ataque = 12;
      usar_chip(fila_chips[0]);
      for (int i = 1; i < fila_n; i++) fila_chips[i - 1] = fila_chips[i];
      fila_n--;
    } else avisar("SEM CHIP! ESPERE A BARRA (X)");
  }
  if (in.y && !ant.y && !etapa_completa()) usar_especial();
  if (in.x && !ant.x && !etapa_completa()) {
    if (custom_medidor >= 720) abrir_custom(in.b);
    else avisar("BARRA AINDA CARREGANDO...");
  }
  if (estado != T_LUTA) return; /* X abriu o Custom neste quadro */
  if (in.start && !ant.start && !etapa_completa()) {
    cancelar_carga_buster_ex(in.b); estado = T_PAUSA; return;
  }

  /* nascimento em ondas */
  int restantes = etapa == 0 ? cota_fantasmas - abatidos_f
                             : cota_virus - abatidos_v;
  /* Rei pendente nasce mesmo sem vaga na cota (restantes
     pode ja ser 0 ou negativo com virus vivos): so espera
     slot/painel, nunca some da fase final */
  int falta_rei = rei_pendente && etapa == 1 &&
                  abatidos_v >= cota_virus - 1;
  if ((restantes > inimigos_vivos() || falta_rei) &&
      inimigos_vivos() < 4) {
    if (--spawn_timer <= 0) { nascer_inimigo(); spawn_timer = 75; }
  }
  if (fechar_etapa_ou_fase()) return;

  /* inimigos: jogador caiu no meio do quadro (contato,
     espada, bomba viva), ninguem mais age depois do fim --
     sem isto o seguinte atirava/curava e o veneno dele
     matava ganhando moedas depois do salvar() da queda */
  for (int i = 0; i < 8; i++) {
    if (estado != T_LUTA) return;
    Inimigo *e = &inimigos[i];
    if (!e->ativo) continue;
    /* recem-nascido nao entra no loop no quadro do
       nascimento: onda nascia antes do loop e ja levava
       timer/lava, filho de invocador/rei so levava se o
       slot livre viesse depois do pai -- mesmo nascimento,
       hp/timer diferentes pela ordem do slot. Ele ja esta
       no campo pra cota/fim, mina explode nele no quadro
       seguinte e tiro em voo acerta nele neste quadro;
       timer/lava/acao valem do quadro seguinte, igual pra
       todos. A marca limpa no fim do loop, entao quem
       nasceu atras do pai nao pula um quadro a mais. */
    if (e->recem_nascido) continue;
    if (e->flash > 0) e->flash--;
    e->x += (centro_x(e->col) - e->x) * 0.18f;
    e->y += (centro_y(e->lin) - e->y) * 0.18f;
    if (paineis[e->col][e->lin] == P_LAVA && quadro % 60 == 0 &&
        e->tipo != E_FANTASMA && e->tipo != E_SOMBRA) {
      dano_inimigo(i, 6, 0);
      /* morreu de lava neste quadro nao age neste quadro
         (igual ao veneno abaixo): sem isto o curandeiro
         curava, o invocador/rei chamava/atirava, a espada
         golpeava e a bomba viva explodia contando a cota
         2x, tudo depois de morto (e depois do fim, se era
         o ultimo da cota) */
      if (!e->ativo) continue;
    }
    if (e->veneno > 0 && --e->veneno % 45 == 0 && e->veneno > 0) {
      dano_inimigo(i, 8, 0); /* veneno corroi, defesa respeitada */
      if (!e->ativo) continue;
    }
    if (e->congela > 0) { e->congela--; continue; }
    if (--e->timer > 0) continue;
    switch (e->tipo) {
      case E_FANTASMA: case E_SOMBRA: {
        int nc = e->col + (rnd_n(3) - 1), nl = e->lin + (rnd_n(3) - 1);
        if (nc < 2) nc = 2;
        if (nc > 5) nc = 5;
        if (nl < 0) nl = 0;
        if (nl > 2) nl = 2;
        mover_inimigo(e, nc, nl); /* buraco/painel do jogador seguram */
        e->timer = 55 + rnd_n(50);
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
        else mover_inimigo(e, e->col, e->lin + (j_lin > e->lin ? 1 : -1));
        e->timer = 95;
        break;
      case E_ESPADA:
        if (e->estado == 0) {
          /* frente em buraco/ocupada: nao teleporta pra dentro
             nem entra em estado de golpe longe do alvo (antes
             levantava a espada onde estava, golpeava o ar e
             so tentava de novo depois do reposicionamento);
             espera o tempo do telegrafo e tenta de novo */
          if (mover_inimigo(e, j_col + 1 > 5 ? 5 : j_col + 1,
                            j_lin))
            e->estado = 1;
          e->timer = 34;
        } else {
          e->estado = 0; e->timer = 120;
          if (e->lin == j_lin && e->col == j_col + 1) dano_jogador(30);
          explodir(centro_x(j_col + 1), centro_y(j_lin) - 20,
                   COR(255, 160, 120), 10);
          reposicionar_inimigo(e, 4, 5);
        }
        break;
      case E_BOMBA:
        atirar(1, e->col, e->lin, 26, 4, -1);
        reposicionar_inimigo(e, e->col, e->col); e->timer = 130;
        break;
      case E_CURANDEIRO: {
        /* cura quem mais precisa (mais HP faltando; empate,
           o de menos HP): antes o alvo era o ultimo ferido
           na ordem dos slots, entao a cura de 40 ia pra quem
           faltava 1 HP e era quase toda desperdicada no teto
           enquanto o aliado quase morto ficava sem nada --
           quem recebia dependia do reuso de slot, nao da
           necessidade. Ele nao se cura. */
        int alvo = -1, falta_alvo = 0;
        for (int k = 0; k < 8; k++) {
          if (k == i || !inimigos[k].ativo) continue;
          int falta = inimigos[k].hp_max - inimigos[k].hp;
          if (falta > falta_alvo ||
              (falta == falta_alvo && alvo >= 0 &&
               inimigos[k].hp < inimigos[alvo].hp)) {
            alvo = k; falta_alvo = falta;
          }
        }
        if (alvo >= 0) {
          inimigos[alvo].hp += 40;
          if (inimigos[alvo].hp > inimigos[alvo].hp_max)
            inimigos[alvo].hp = inimigos[alvo].hp_max;
          explodir(inimigos[alvo].x, inimigos[alvo].y - 24,
                   COR(120, 255, 150), 8);
        }
        e->timer = 140;
        } break;
      case E_ARANHA: { /* aranha de dados: anda na diagonal e joga teia */
        /* diagonal de verdade: aproxima e alinha na mesma
           acao (antes so andava num eixo por vez, e a
           diagonal prometida nunca acontecia); bloqueada,
           tenta um eixo de cada vez, igual a bomba viva */
        int nl = e->lin + (e->lin != j_lin
                             ? (j_lin > e->lin ? 1 : -1) : 0);
        int nc = e->col > 3 ? e->col - 1 : e->col;
        if (!mover_inimigo(e, nc, nl) &&
            !mover_inimigo(e, e->col, nl))
          mover_inimigo(e, nc, e->lin);
        if (e->lin == j_lin) atirar(1, e->col, e->lin, 10, 12, -1);
        e->timer = 80;
        } break;
      case E_EXPLOSIVO: { /* bomba viva: avanca e explode perto */
        int nl = e->lin + (e->lin != j_lin ? (j_lin > e->lin ? 1 : -1) : 0);
        int nc = e->col - (e->col > j_col + 1 ? 1 : 0);
        /* diagonal bloqueada tenta um eixo de cada vez */
        if (!mover_inimigo(e, nc, nl) &&
            !mover_inimigo(e, e->col, nl))
          mover_inimigo(e, nc, e->lin);
        e->estado++;
        if ((e->col <= j_col + 1 && e->lin == j_lin) || e->estado >= 5) {
          e->ativo = 0; abatidos_v++; /* explodiu: sem recompensa */
          soltar_referencias_slot(i);
          explodir(e->x, e->y - 18, COR(255, 150, 60), 30);
          efeito(EF_FLASH, e->x, e->y - 18, COR(255, 190, 90), 16);
          tremor = 7; som(3);
          if (abs(e->col - j_col) + abs(e->lin - j_lin) <= 2)
            dano_jogador(35);
          avisar("A BOMBA VIVA EXPLODIU!");
        }
        e->timer = 62;
        } break;
      case E_LADRAO: { /* ladrao: fica longe, joga moeda que rouba */
        reposicionar_inimigo(e, 5, 5);
        atirar(1, e->col, j_lin, 15, 13, -1);
        e->timer = 105;
        } break;
      case E_INVOCADOR: { /* invocador: teleporta e chama fantasmas */
        reposicionar_inimigo(e, 4, 5);
        explodir(e->x, e->y - 20, COR(190, 120, 255), 14);
        int vivos_antes = inimigos_vivos();
        if (vivos_antes < 4 && rnd_n(3) != 0) {
          nascer_tipo(E_FANTASMA);
          if (inimigos_vivos() > vivos_antes)
            avisar("O INVOCADOR CHAMOU UM FANTASMA!");
          else atirar(1, e->col, j_lin, 24, 3, -1);
        } else atirar(1, e->col, j_lin, 24, 3, -1);
        e->timer = 150;
        } break;
      case E_REI: {
        int golpe = rnd_n(3);
        if (golpe == 0) { atirar(1, e->col, j_lin, 30, 3, -1); }
        else if (golpe == 1) {
          for (int l = 0; l < 3; l++) atirar(1, e->col, l, 22, 0, -1);
        } else if (inimigos_vivos() < 4) {
          etapa = 1; nascer_inimigo();
        } else {
          /* campo cheio: o chamado nao cabe e a acao era
             turno perdido (1 em 3 com companhia cheia);
             atira o tiro mirado, igual a reserva do
             invocador sem vaga */
          atirar(1, e->col, j_lin, 30, 3, -1);
        }
        reposicionar_inimigo(e, e->col, e->col); e->timer = 85;
        } break;
    }
  }
  for (int i = 0; i < 8; i++) inimigos[i].recem_nascido = 0;

  /* tiros: idem -- tiro/chip/bomba em voo nao acerta, mata
     nem ganha moedas/pontos/cota depois que o jogador caiu
     neste quadro (nem no loop dos inimigos, nem num tiro
     anterior deste loop). A resolucao e por idade de disparo
     (carimbo `ordem`), nao pelo slot: tiro novo que ocupou
     slot livre baixo nao passa na frente de tiro velho em
     slot alto, senao quem acerta primeiro -- invulnera-
     bilidade, cota completa, teia/roubo depois do fim --
     dependia do reuso de slot, nao de quem atirou antes.
     Empate de carimbo (tiro montado direto, sem atirar)
     mantem a ordem do slot. */
  int ordem_tiros[32], n_tiros = 0;
  for (int i = 0; i < 32; i++) if (tiros[i].ativo)
    ordem_tiros[n_tiros++] = i;
  for (int a = 1; a < n_tiros; a++) {
    int v = ordem_tiros[a], b = a - 1;
    while (b >= 0 && tiros[ordem_tiros[b]].ordem > tiros[v].ordem) {
      ordem_tiros[b + 1] = ordem_tiros[b]; b--;
    }
    ordem_tiros[b + 1] = v;
  }
  for (int n = 0; n < n_tiros; n++) {
    if (estado != T_LUTA) return;
    Tiro *t = &tiros[ordem_tiros[n]];
    if (!t->ativo) continue;
    /* guiado cujo alvo morreu perde o alvo de vez: o slot e
       reusado pelo proximo nascimento (ex.: virus da virada
       de etapa no slot do fantasma) e o tiro nao pode trocar
       de alvo nem voltar de fora da tela ganhando
       moedas/pontos/cota num inimigo que ele nao mirou;
       segue reto e so acerta quem estiver no caminho */
    if (t->tipo == 6 && t->alvo >= 0 && !inimigos[t->alvo].ativo)
      t->alvo = -1;
    if (t->tipo == 6 && t->alvo >= 0 && inimigos[t->alvo].ativo) {
      float dx = inimigos[t->alvo].x - t->x;
      float dy = (inimigos[t->alvo].y - 20) - t->y;
      float d = sqrtf(dx * dx + dy * dy) + 0.01f;
      t->vx = dx / d * 4.6f; t->vy = dy / d * 4.6f;
    }
    if (t->tipo == 4) t->vy += 0.22f; /* bomba em arco */
    t->x += t->vx; t->y += t->vy;
    int col = (int)((t->x - 50) / 50);
    /* y < -20: guiado sem alvo subindo saia pelo topo e
       ficava em voo invisivel ate sair pelo lado (ou voltar);
       nenhum tiro legitimo chega la (arena comeca em y=104) */
    if (t->x < 30 || t->x > 385 || t->y > 235 || t->y < -20) {
      /* bomba da coluna da frente na linha de cima sai pela
         direita ainda no alto do arco (x>385 com y baixo) e
         sumia sem explodir: sair pelo lado tambem explode na
         coluna da borda, igual ao pouso alem da arena, que ja
         limitava bc a 5. Sem isto BOMBA/BOMBA GRANDE gastavam
         o chip a toa justamente de onde o jogador avancou. */
      if (t->tipo == 4 && (t->y > 200 || t->x > 385 || t->x < 30)) {
        /* explosao em cruz */
        int bc = col < 0 ? 0 : col > 5 ? 5 : col;
        if (abs(bc - j_col) + abs(t->lin - j_lin) <= 1 && t->dono == 1)
          dano_jogador(t->dano);
        if (t->dono == 0)
          for (int k = 0; k < 8; k++)
            if (inimigos[k].ativo &&
                abs(inimigos[k].col - bc) + abs(inimigos[k].lin - t->lin) <=
                    (t->efeito == 5 ? 2 : 1))
              dano_inimigo(k, t->dano, 0);
        explodir(t->x, centro_y(t->lin) - 8, COR(255, 170, 70), 18);
        som(3);
      }
      t->ativo = 0; continue;
    }
    if (t->dono == 0) {
      for (int k = 0; k < 8; k++) {
        Inimigo *e = &inimigos[k];
        if (!e->ativo || (t->acertou & (1u << k))) continue;
        if (fabsf(t->x - e->x) < 20 && fabsf(t->y - (e->y - 20)) < 26) {
          t->acertou |= 1u << k;
          if (t->tipo == 4) { /* bomba explode em cruz tambem no
              acerto direto, nao so caindo no chao: acertar o
              inimigo de frente nao pode apagar a explosao que
              a descricao promete (grande: raio 2) */
            int bc = e->col, bl = e->lin;
            int raio = t->efeito == 5 ? 2 : 1;
            for (int m = 0; m < 8; m++)
              if (inimigos[m].ativo &&
                  abs(inimigos[m].col - bc) +
                      abs(inimigos[m].lin - bl) <= raio)
                dano_inimigo(m, t->dano, 0);
            explodir(t->x, centro_y(bl) - 8, COR(255, 170, 70), 18);
            som(3); t->ativo = 0; break;
          }
          int lamina = t->tipo == 2 && jogador != 3 && jogador != 4;
          dano_inimigo(k, t->dano, lamina);
          if (e->ativo && t->efeito == 1)
            congelar_inimigo(e, 150);
          if (e->ativo && t->efeito == 2)
            mover_inimigo(e, e->col + 1, e->lin);
          if (t->efeito == 3 && paineis[e->col][e->lin] == P_NORMAL)
            paineis[e->col][e->lin] = P_LAVA;
          if (e->ativo && t->efeito == 4) envenenar_inimigo(e, 360);
          if (t->tipo != 2 && t->tipo != 5) t->ativo = 0; /* carga/fogo perfuram */
          break;
        }
      }
    } else if (fabsf(t->x - j_x) < 17 && fabsf(t->y - (j_y - 20)) < 26) {
      /* cota ja completa neste quadro: teia/roubo tambem nao
         pegam depois da fase ganha (dano_jogador ja guarda).
         Barreira que absorve o golpe inteiro tambem segura o
         efeito colateral, igual escudo/invulnerabilidade:
         antes a moeda roubava 25 e a teia lentificava mesmo
         com o dano todo na barreira e o HP intacto. Barreira
         parcial deixa o golpe chegar no HP e o efeito pega. */
      if (t->tipo == 12 && j_invuln == 0 && escudo_timer == 0 &&
          barreira_hp < t->dano && !etapa_completa()) {
        j_lento = 300; avisar("TEIA! VOCÊ FICOU LENTO");
      }
      if (t->tipo == 13 && j_invuln == 0 && escudo_timer == 0 &&
          barreira_hp < t->dano && moedas > 0 &&
          !etapa_completa()) {
        int roubo = moedas < 25 ? moedas : 25;
        moedas -= roubo;
        char buf[48];
        snprintf(buf, sizeof buf, "O LADRÃO ROUBOU %d MOEDAS!", roubo);
        avisar(buf);
      }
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
  const Cenario *cen = &CENARIOS[cenario_atual()];
  int ci = cenario_atual();
  /* ceu da rede na paleta do cenario */
  ret_grad(0, 0, FB_W, FB_H, cen->topo, cen->base);
  elipse(200, 118, 230, 46, escurecer(cen->brilho, 14));
  elipse(200, 112, 170, 34, cen->brilho);
  for (int i = -6; i <= 6; i++)
    linha(200 + i * 18, 96, 200 + i * 62, 240, escurecer(cen->brilho, 6));
  for (int i = 0; i < 5; i++) {
    int y = 100 + i * i * 6 + i * 8;
    ret_alpha(0, y, FB_W, 1, cen->circuito, 60);
  }
  /* decoracao propria de cada cenario, atras da arena */
  if (ci == 1) { /* fornalha: chamas e brasas */
    for (int i = 0; i < 7; i++) {
      int x = 24 + i * 58, f = (quadro / 6 + i) % 3;
      triangulo(x, 100, x + 12, 66 - f * 5, x + 24, 100, COR(200, 70, 26));
      triangulo(x + 6, 100, x + 12, 78 - f * 4, x + 18, 100,
                COR(255, 160, 60));
    }
  } else if (ci == 2) { /* lago congelado: cristais de gelo */
    for (int i = 0; i < 6; i++) {
      int x = 30 + i * 66;
      triangulo(x, 100, x + 10, 58 - (i % 3) * 8, x + 20, 100,
                COR(150, 220, 250));
      triangulo(x + 6, 100, x + 10, 70, x + 15, 100, COR(225, 248, 255));
    }
  } else if (ci == 3) { /* floresta de circuitos: arvores de dados */
    for (int i = 0; i < 6; i++) {
      int x = 34 + i * 66;
      ret(x + 8, 76, 5, 26, COR(24, 70, 44));
      circ(x + 10, 62, 17, COR(20, 96, 54));
      circ(x, 72, 11, COR(26, 120, 66));
      circ(x + 20, 72, 11, COR(16, 80, 46));
      circ(x + 10, 58, 3, COR(150, 255, 190));
      circ(x + 2, 70, 2, COR(120, 240, 170));
    }
  } else if (ci == 4) { /* cemiterio digital: lapides e lua */
    circ(348, 34, 17, COR(238, 232, 255));
    circ(340, 30, 14, cen->base);
    for (int i = 0; i < 6; i++) {
      int x = 26 + i * 64, h = 24 + (i % 3) * 7;
      ret(x, 100 - h, 22, h, COR(96, 92, 140));
      circ(x + 11, 100 - h, 11, COR(96, 92, 140));
      ret(x + 9, 100 - h + 6, 4, 12, COR(60, 56, 96));
      ret(x + 5, 100 - h + 10, 12, 4, COR(60, 56, 96));
    }
  } else if (ci == 5) { /* porto neon: guindaste e conteineres */
    ret(38, 46, 6, 56, COR(60, 30, 84));
    ret(38, 46, 150, 6, COR(60, 30, 84));
    linha(170, 52, 170, 72, COR(255, 160, 225));
    ret(152, 72, 36, 18, COR(200, 60, 150));
    ret(152, 72, 36, 4, COR(255, 140, 210));
    for (int i = 0; i < 3; i++) {
      ret(238 + i * 52, 82 - (i % 2) * 18, 48, 18,
          i % 2 ? COR(40, 150, 190) : COR(190, 60, 160));
      ret(238 + i * 52, 82 - (i % 2) * 18, 48, 4, COR(255, 220, 245));
    }
    for (int i = 0; i < 5; i++)
      circ(60 + i * 70, 48 + (i % 2) * 16, 3,
           (quadro / 16 + i) % 2 ? COR(255, 220, 120) : COR(255, 120, 200));
  } else if (ci == 6) { /* deserto de silicio: dunas, sol e cactos */
    circ(26, 72, 15, COR(255, 214, 110));
    circ(26, 72, 11, COR(255, 236, 170));
    elipse(90, 104, 130, 22, COR(150, 104, 44));
    elipse(320, 106, 150, 26, COR(128, 88, 36));
    for (int i = 0; i < 4; i++) {
      int x = 120 + i * 72;
      ret(x, 66, 8, 34, COR(44, 130, 74));
      ret(x - 9, 76, 6, 14, COR(44, 130, 74));
      ret(x + 11, 72, 6, 16, COR(38, 112, 64));
      circ(x + 4, 64, 3, COR(255, 160, 200));
    }
  } else if (ci == 7) { /* trono do rei: pilares e coroa gigante */
    for (int i = 0; i < 4; i++) {
      int x = 22 + i * 104;
      ret(x, 34, 16, 68, COR(66, 42, 104));
      ret(x - 3, 28, 22, 8, COR(214, 158, 32));
      ret(x - 3, 96, 22, 6, COR(214, 158, 32));
    }
    ret(168, 80, 64, 14, COR(214, 158, 32));
    for (int i = -1; i <= 1; i++) {
      triangulo(200 + i * 24 - 10, 80, 200 + i * 24, 54,
                200 + i * 24 + 10, 80, COR(255, 200, 50));
      circ(200 + i * 24, 86, 4, i == 0 ? COR(230, 60, 90)
                                       : COR(80, 200, 255));
    }
  }
  /* trilhas de circuito ortogonais com nos */
  for (int i = 0; i < 16; i++) {
    int x = (i * 83 + 17) % 350;
    int y = 8 + (i * 29) % 84;
    int comp = 26 + (i * 37) % 44;
    ret_alpha(x, y, comp, 2, cen->circuito, 110);
    ret_alpha(x + comp, y, 2, 10 + (i % 3) * 6, cen->circuito, 110);
    circ(x, y + 1, 3, escurecer(cen->circuito, 60));
    circ(x, y + 1, 2, clarear(cen->chuva, 30));
    if ((quadro / 20 + i) % 4 == 0) circ(x + comp, y + 1, 2, cen->chuva);
  }
  /* chuva de dados caindo atras da arena */
  for (int i = 0; i < 22; i++) {
    int x = 8 + i * 18 + (i % 3) * 4;
    int vel = 1 + (i % 3);
    int y = (quadro * vel + i * 61) % 280 - 30;
    ret_alpha(x, y, 2, 9, cen->chuva, 60);
    ret_alpha(x, y + 9, 2, 3, clarear(cen->chuva, 50), 120);
  }
  for (int i = 0; i < 34; i++) {
    int x = (i * 97 + 31) % FB_W, y = (i * 53 + 7) % 96;
    if ((quadro / 24 + i) % 3) px(x, y, cen->chuva);
    else estrela4(x, y, 2, clarear(cen->chuva, 60));
  }
}
static void desenhar_paineis(void) {
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    int x = painel_x(c), y = painel_y(l);
    int meu = c <= limite_col_jogador();
    int roubado = area_extra && c > 2 && c <= limite_col_jogador();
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
   de judo e bandana. Pes em (x,y). */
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
  static const uint32_t IRIS[6] = {
    COR(165, 70, 240), COR(150, 90, 40),
    COR(40, 190, 110), COR(60, 120, 255), COR(120, 70, 40),
    COR(80, 190, 255)};
  uint32_t iris = flash ? COR(200, 200, 210) : IRIS[id];
  int largo = (id == 1 || id == 4) ? 2 : 0; /* Batuta/Mushi mais largos;
                                               Darkness sempre magrinho */
  int passo = (j_movendo > 0) ? (quadro / 5) % 2 : 0;
  sombra(fx, fy + 2, 15 * s);

  /* ---- atras: cabelao, capuz, cauda da bandana/faixa ---- */
  if (id == 0) { /* cabelao roxo cacheado ate a cintura */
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
  if (id == 5) { /* caudas da bandana ao vento */
    triangulo(x - 10 * s, y - 52 * s, x - 20 * s, y - 40 * s,
              x - 9 * s, y - 42 * s, escurecer(cor2, 34));
    triangulo(x - 9 * s, y - 50 * s, x - 17 * s, y - 32 * s,
              x - 7 * s, y - 40 * s, cor2);
  }
  if (id == 4) { /* ponta da faixa de judo */
    triangulo(x - 10 * s, y - 52 * s, x - 17 * s, y - 38 * s,
              x - 7 * s, y - 42 * s, branco);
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
  if (id == 4) { /* kimono cruzado do Mushi por cima da placa */
    linha_grossa(x - 9 * s, y - 38 * s, x + 8 * s, y - 25 * s, branco);
    linha_grossa(x + 9 * s, y - 38 * s, x - 8 * s, y - 25 * s,
                 escurecer(branco, 26));
    circ(x, y - 33 * s, 4 * s, cont);
    circ(x, y - 33 * s, 3 * s, cor);
    losango(x, y - 33 * s, 2 * s, branco);
  }
  if (id == 2) { /* trilhas de circuito no abdomen do Nuscas */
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
  if (id == 0) { /* garras longas do Darkness */
    circ(x + 16 * s + avanco, y - 25 * s, 5 * s, cont);
    circ(x + 16 * s + avanco, y - 25 * s, 4 * s, pele);
    circ(x + 14 * s + avanco, y - 27 * s, 2 * s, clarear(pele, 26));
    for (int i = -1; i <= 1; i++) {
      int bx = x + 19 * s + avanco, by = y + (i * 4 - 25) * s;
      int px2 = x + (ataque ? 36 : 32) * s, py2 = y + (i * 8 - 29) * s;
      linha_grossa(bx, by, px2, py2, COR(140, 84, 220));
      linha(bx, by - s, px2, py2 - s, COR(246, 238, 255));
    }
  } else if (id == 1) { /* punho sismico gigante do Batuta */
    circ(x + 19 * s + avanco, y - 27 * s, 9 * s, cont);
    circ(x + 19 * s + avanco, y - 27 * s, 8 * s, cor2);
    circ(x + 16 * s + avanco, y - 31 * s, 3 * s, clarear(cor2, 60));
    elipse(x + 23 * s + avanco, y - 24 * s, 4 * s, 5 * s,
           escurecer(cor2, 40));
    for (int i = -1; i <= 1; i++)
      linha(x + (22 + i * 3) * s + avanco, y - 33 * s,
            x + (22 + i * 3) * s + avanco, y - 22 * s, escurecer(cor2, 66));
    ret(x + 13 * s + avanco, y - 32 * s, 4 * s, 10 * s, branco);
  } else if (id == 4) { /* palma aberta de judo do Mushi */
    triangulo(x + 11 * s, y - 36 * s, x + 19 * s + avanco, y - 25 * s,
              x + 10 * s, y - 21 * s, branco);
    circ(x + 20 * s + avanco, y - 26 * s, 5 * s, cont);
    circ(x + 20 * s + avanco, y - 26 * s, 4 * s, pele);
    for (int i = 0; i < 3; i++)
      linha_grossa(x + 23 * s + avanco, y - (30 - i * 4) * s,
                   x + 28 * s + avanco, y - (31 - i * 4) * s, pele);
  } else if (id == 5) { /* lamina sombra do Alex */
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
    if (id == 3) estrela4(bx + 7 * s, y - 27 * s, 3 * s, cor2);
    if (id == 2) { /* antena com faisca do Nuscas */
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
  olho_anime(x - 1 * s, cab_y - 3 * s, iris, id == 0);
  olho_anime(x + 6 * s, cab_y - 3 * s, iris, id == 0);
  px(x + 5 * s, cab_y + 5 * s, escurecer(pele, 70));      /* nariz */
  ret(x + 2 * s, cab_y + 8 * s, 5 * s, s, COR(146, 78, 72)); /* boca */
  px(x + 7 * s, cab_y + 7 * s, COR(146, 78, 72));

  /* disco de ouvido estilo NetNavi (lado de tras) */
  circ(x - 11 * s, cab_y + 1 * s, 4 * s, cont);
  circ(x - 11 * s, cab_y + 1 * s, 3 * s, cor2);
  circ(x - 11 * s, cab_y + 1 * s, 1 * s, branco);

  if (id == 0) { /* franja cacheada roxa + bigode/cavanhaque */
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
  } else if (id == 1) { /* cabelo curto + barba cheia do Batuta */
    elipse(x, cab_y - 10 * s, 11 * s, 5 * s, cabelo);
    elipse(x - 4 * s, cab_y - 12 * s, 6 * s, 3 * s, clarear(cabelo, 42));
    ret(x - 12 * s, cab_y - 7 * s, 4 * s, 9 * s, cabelo);
    elipse(x + 3 * s, cab_y + 10 * s, 8 * s, 4 * s, cabelo);
    for (int i = 0; i < 4; i++)
      linha(x + (-1 + i * 3) * s, cab_y + 10 * s, x + (-1 + i * 3) * s,
            cab_y + 13 * s, clarear(cabelo, 44));
    ret(x + 2 * s, cab_y + 7 * s, 6 * s, 2 * s, cabelo);   /* bigode */
    ret(x + 3 * s, cab_y + 9 * s, 4 * s, s, COR(190, 128, 106));
  } else if (id == 2) { /* cabelo espetado + oculos do Nuscas */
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
  } else if (id == 3) { /* bone-capacete + fones do Piu */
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
  } else if (id == 4) { /* faixa de judo + bigode do Mushi */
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
  } else if (id == 5) { /* bandana + barba do Alex */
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
                e->tipo == E_CURANDEIRO || e->tipo == E_REI ||
                e->tipo == E_INVOCADOR)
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
    case E_ARANHA: { /* aranha de dados roxa, 8 patas */
      uint32_t corpo = e->flash ? COR(255, 150, 150) : COR(120, 60, 180);
      for (int k = 0; k < 4; k++) {
        int dobra = (quadro / 5 + k) % 2 ? 3 : 0;
        linha_grossa(x - 8, y - 16 + k * 4, x - 20, y - 24 + k * 7 + dobra,
                     COR(70, 36, 110));
        linha_grossa(x + 8, y - 16 + k * 4, x + 20, y - 24 + k * 7 - dobra,
                     COR(70, 36, 110));
      }
      elipse(x, y - 14, 14, 11, cont);
      elipse(x, y - 15, 13, 10, corpo);
      elipse(x - 4, y - 19, 6, 4, clarear(corpo, 40));
      circ(x - 10, y - 22, 8, cont);
      circ(x - 10, y - 22, 7, escurecer(corpo, 24));
      circ(x - 13, y - 24, 3, COR(255, 80, 90));
      circ(x - 7, y - 25, 3, COR(255, 80, 90));
      circ(x - 13, y - 18, 2, COR(255, 160, 170));
      circ(x - 7, y - 19, 2, COR(255, 160, 170));
      px(x - 14, y - 25, COR(255, 255, 255));
      triangulo(x - 16, y - 16, x - 12, y - 16, x - 14, y - 11,
                COR(245, 245, 255)); /* presa */
      losango(x + 4, y - 16, 4, COR(255, 120, 200));
      } break;
    case E_EXPLOSIVO: { /* bomba viva vermelha piscando */
      int pisca = e->estado >= 3 ? (quadro / 3) % 2 : (quadro / 8) % 2;
      uint32_t corpo = e->flash || pisca ? COR(255, 120, 90)
                                          : COR(215, 55, 55);
      circ(x, y - 17, 15, cont);
      circ(x, y - 17, 14, corpo);
      elipse(x - 5, y - 23, 5, 7, clarear(corpo, 46));
      ret(x - 5, y - 35, 10, 6, cont);
      ret(x - 4, y - 34, 8, 4, COR(170, 170, 190));
      linha(x, y - 35, x + 6, y - 43, COR(190, 150, 90));
      estrela4(x + 7, y - 44, 3 + (quadro / 2) % 3, COR(255, 220, 90));
      circ(x - 5, y - 19, 4, COR(255, 255, 255));
      circ(x + 5, y - 19, 4, COR(255, 255, 255));
      circ(x - 6, y - 19, 2, COR(30, 20, 30));
      circ(x + 4, y - 19, 2, COR(30, 20, 30));
      linha_grossa(x - 9, y - 26, x - 2, y - 23, COR(60, 20, 30));
      linha_grossa(x + 9, y - 26, x + 2, y - 23, COR(60, 20, 30));
      elipse(x, y - 10, 5, 3, COR(90, 25, 35)); /* boca de susto */
      ret(x - 11, y - 4, 7, 4, cont); ret(x + 5, y - 4, 7, 4, cont);
      if (pisca) circ_contorno(x, y - 17, 19, COR(255, 190, 90));
      } break;
    case E_LADRAO: { /* ladrao de moedas: mascara e saco de moedas */
      uint32_t roupa = e->flash ? COR(255, 150, 150) : COR(44, 130, 90);
      ret(x - 9, y - 26, 18, 22, cont);
      ret_grad(x - 8, y - 25, 16, 20, clarear(roupa, 30),
               escurecer(roupa, 36));
      ret(x - 8, y - 12, 16, 3, COR(120, 84, 40)); /* cinto */
      circ(x, y - 10, 3, COR(255, 214, 80));
      circ(x, y - 36, 11, cont);
      circ(x, y - 36, 10, COR(240, 205, 180));
      ret(x - 10, y - 46, 20, 7, COR(30, 90, 64));  /* gorro */
      triangulo(x + 8, y - 46, x + 18, y - 38, x + 9, y - 38,
                COR(30, 90, 64));
      ret(x - 10, y - 39, 20, 6, COR(28, 28, 40));  /* mascara */
      elipse(x - 4, y - 36, 2, 2, COR(255, 255, 255));
      elipse(x + 4, y - 36, 2, 2, COR(255, 255, 255));
      elipse(x, y - 29, 4, 2, COR(190, 120, 90));   /* sorriso */
      circ(x + 15, y - 12, 10, cont);               /* saco de moedas */
      circ(x + 15, y - 12, 9, COR(196, 160, 92));
      ret(x + 11, y - 23, 8, 5, COR(150, 118, 62));
      circ(x + 12, y - 13, 3, COR(255, 214, 80));
      circ(x + 18, y - 9, 3, COR(255, 226, 130));
      } break;
    case E_INVOCADOR: { /* invocador sombrio de manto e cajado */
      uint32_t manto = e->flash ? COR(255, 150, 150) : COR(74, 40, 130);
      triangulo(x - 15, y - 2, x, y - 44, x + 15, y - 2, cont);
      triangulo(x - 13, y - 3, x, y - 42, x + 13, y - 3, manto);
      triangulo(x - 6, y - 3, x, y - 40, x + 6, y - 3,
                escurecer(manto, 30));
      circ(x, y - 38, 11, cont);
      circ(x, y - 38, 10, escurecer(manto, 16));    /* capuz */
      elipse(x, y - 36, 7, 8, COR(26, 18, 48));     /* rosto na sombra */
      elipse(x - 3, y - 37, 2, 3, COR(200, 140, 255));
      elipse(x + 3, y - 37, 2, 3, COR(200, 140, 255));
      px(x - 4, y - 39, COR(255, 255, 255));
      px(x + 2, y - 39, COR(255, 255, 255));
      linha_grossa(x - 17, y - 2, x - 20, y - 44, COR(120, 84, 50));
      circ(x - 20, y - 47, 6, COR(190, 120, 255));  /* cristal */
      circ(x - 20, y - 47, 3, COR(240, 220, 255));
      if ((quadro / 10) % 2) estrela4(x - 20, y - 47, 9,
                                      COR(215, 170, 255));
      losango(x, y - 18, 4, COR(255, 214, 80));
      } break;
  }
  if (e->veneno > 0) { /* bolhas de veneno */
    circ(x - 12, y - 34 - (quadro / 6) % 6, 3, COR(140, 230, 100));
    circ(x + 11, y - 26 - (quadro / 8) % 6, 2, COR(170, 245, 130));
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
    case 11: /* quebra */
      ret(cx - 2 * s, cy - 10 * s, 4 * s, 12 * s, COR(150, 110, 70));
      ret(cx - 8 * s, cy - 11 * s, 16 * s, 6 * s, COR(120, 128, 160));
      ret(cx - 8 * s, cy - 11 * s, 16 * s, 2 * s, COR(205, 215, 235));
      linha(cx - 6 * s, cy + 10 * s, cx, cy + 4 * s, COR(90, 80, 110));
      linha(cx, cy + 4 * s, cx + 6 * s, cy + 10 * s, COR(90, 80, 110));
      break;
    case 12: /* canhao duplo */
      ret(cx - 10 * s, cy - 7 * s, 15 * s, 5 * s, COR(90, 100, 150));
      ret(cx - 10 * s, cy + 2 * s, 15 * s, 5 * s, COR(70, 80, 130));
      circ(cx + 7 * s, cy - 5 * s, 3 * s, COR(255, 170, 90));
      circ(cx + 7 * s, cy + 4 * s, 3 * s, COR(255, 170, 90));
      break;
    case 13: /* canhao pesado */
      ret(cx - 11 * s, cy - 6 * s, 16 * s, 12 * s, COR(80, 88, 140));
      ret(cx + 4 * s, cy - 8 * s, 7 * s, 16 * s, COR(52, 58, 100));
      circ(cx + 8 * s, cy, 5 * s, COR(30, 32, 58));
      circ(cx + 8 * s, cy, 2 * s, COR(255, 150, 70));
      break;
    case 14: /* espada curta */
      triangulo(cx - 5 * s, cy + 6 * s, cx + 8 * s, cy - 7 * s,
                cx + 3 * s, cy + 2 * s, COR(190, 235, 255));
      ret(cx - 8 * s, cy + 4 * s, 6 * s, 3 * s, COR(240, 190, 70));
      break;
    case 15: /* espada cruz */
      triangulo(cx - 8 * s, cy + 8 * s, cx + 9 * s, cy - 9 * s,
                cx + 4 * s, cy + 2 * s, COR(200, 240, 255));
      triangulo(cx - 8 * s, cy - 8 * s, cx + 9 * s, cy + 9 * s,
                cx + 4 * s, cy - 2 * s, COR(255, 225, 150));
      circ(cx, cy, 3 * s, COR(255, 255, 255));
      break;
    case 16: /* lamina sombria */
      triangulo(cx - 9 * s, cy + 9 * s, cx + 10 * s, cy - 10 * s,
                cx + 1 * s, cy + 3 * s, COR(150, 70, 230));
      linha(cx - 9 * s, cy + 9 * s, cx + 10 * s, cy - 10 * s,
            COR(230, 190, 255));
      estrela4(cx + 6 * s, cy + 6 * s, 4 * s, COR(190, 110, 255));
      break;
    case 17: /* bomba grande */
      circ(cx, cy + 2 * s, 9 * s, COR(60, 60, 88));
      elipse(cx - 3 * s, cy - 1 * s, 3 * s, 4 * s, COR(150, 150, 180));
      ret(cx - 3 * s, cy - 10 * s, 6 * s, 4 * s, COR(170, 170, 195));
      estrela4(cx + 6 * s, cy - 10 * s, 4 * s, COR(255, 205, 80));
      break;
    case 18: /* mina */
      circ(cx, cy + 4 * s, 8 * s, COR(70, 96, 80));
      for (int a = 0; a < 6; a++) {
        float rad = a * 3.14159f / 3.0f;
        linha_grossa(cx, cy + 4 * s, cx + (int)(cosf(rad) * 10 * s),
                     cy + 4 * s + (int)(sinf(rad) * 8 * s),
                     COR(50, 76, 60));
      }
      circ(cx, cy + 2 * s, 3 * s, COR(255, 90, 80));
      break;
    case 19: /* recupera+ */
      ret(cx - 3 * s, cy - 9 * s, 7 * s, 18 * s, COR(50, 200, 105));
      ret(cx - 9 * s, cy - 3 * s, 18 * s, 7 * s, COR(50, 200, 105));
      estrela4(cx + 8 * s, cy - 8 * s, 4 * s, COR(255, 240, 150));
      break;
    case 20: /* cura total */
      ret(cx - 3 * s, cy - 9 * s, 7 * s, 18 * s, COR(255, 215, 90));
      ret(cx - 9 * s, cy - 3 * s, 18 * s, 7 * s, COR(255, 215, 90));
      circ(cx, cy, 3 * s, COR(255, 255, 255));
      break;
    case 21: case 22: /* raios */
      for (int k = 0; k < (chip == 22 ? 3 : 2); k++) {
        int ox = (k - 1) * 7 * s;
        triangulo(cx + ox + 3 * s, cy - 10 * s, cx + ox - 4 * s,
                  cy + 1 * s, cx + ox, cy + 1 * s, COR(255, 220, 70));
        triangulo(cx + ox, cy, cx + ox - 2 * s, cy + 10 * s,
                  cx + ox + 5 * s, cy - 1 * s, COR(255, 190, 40));
      }
      break;
    case 23: /* bola de fogo */
      circ(cx, cy, 8 * s, COR(245, 110, 40));
      circ(cx + 2 * s, cy, 5 * s, COR(255, 180, 70));
      circ(cx + 3 * s, cy, 2 * s, COR(255, 245, 190));
      triangulo(cx - 8 * s, cy - 4 * s, cx - 13 * s, cy,
                cx - 8 * s, cy + 4 * s, COR(230, 80, 30));
      break;
    case 24: /* parede de fogo */
      for (int k = -1; k <= 1; k++) {
        triangulo(cx + k * 7 * s, cy - 10 * s, cx + k * 7 * s - 4 * s,
                  cy + 8 * s, cx + k * 7 * s + 4 * s, cy + 8 * s,
                  k == 0 ? COR(255, 170, 60) : COR(245, 110, 40));
      }
      ret(cx - 11 * s, cy + 7 * s, 22 * s, 3 * s, COR(160, 60, 30));
      break;
    case 25: /* estaca de gelo */
      triangulo(cx, cy - 11 * s, cx - 6 * s, cy + 8 * s,
                cx + 6 * s, cy + 8 * s, COR(160, 225, 255));
      triangulo(cx, cy - 11 * s, cx, cy + 8 * s, cx + 6 * s,
                cy + 8 * s, COR(110, 195, 245));
      linha(cx, cy - 11 * s, cx - 2 * s, cy + 6 * s, COR(255, 255, 255));
      break;
    case 26: /* nevasca */
      for (int k = 0; k < 3; k++) {
        int ox = (k - 1) * 8 * s, oy = (k % 2) * 6 * s - 3 * s;
        for (int a = 0; a < 3; a++) {
          float rad = a * 3.14159f / 3.0f;
          linha(cx + ox - (int)(cosf(rad) * 5 * s),
                cy + oy - (int)(sinf(rad) * 5 * s),
                cx + ox + (int)(cosf(rad) * 5 * s),
                cy + oy + (int)(sinf(rad) * 5 * s), COR(140, 215, 250));
        }
      }
      break;
    case 27: /* area dupla */
      moldura(cx - 11 * s, cy - 7 * s, 22 * s, 14 * s, COR(70, 150, 240));
      ret(cx - 11 * s, cy - 7 * s, 7 * s, 14 * s, COR(70, 150, 240));
      triangulo(cx - 1 * s, cy - 4 * s, cx + 6 * s, cy,
                cx - 1 * s, cy + 4 * s, COR(255, 205, 80));
      triangulo(cx + 5 * s, cy - 4 * s, cx + 12 * s, cy,
                cx + 5 * s, cy + 4 * s, COR(255, 170, 50));
      break;
    case 28: /* barreira */
      for (int a = 0; a < 6; a++) {
        float r1 = a * 3.14159f / 3.0f, r2 = (a + 1) * 3.14159f / 3.0f;
        linha_grossa(cx + (int)(cosf(r1) * 10 * s),
                     cy + (int)(sinf(r1) * 10 * s),
                     cx + (int)(cosf(r2) * 10 * s),
                     cy + (int)(sinf(r2) * 10 * s), COR(110, 225, 255));
      }
      losango(cx, cy, 4 * s, COR(190, 245, 255));
      break;
    case 29: /* espelho */
      elipse(cx, cy - 2 * s, 8 * s, 10 * s, COR(150, 220, 250));
      elipse(cx, cy - 2 * s, 6 * s, 8 * s, COR(220, 248, 255));
      linha(cx - 4 * s, cy + 3 * s, cx + 3 * s, cy - 7 * s,
            COR(255, 255, 255));
      ret(cx - 2 * s, cy + 8 * s, 5 * s, 4 * s, COR(150, 110, 70));
      break;
    case 30: /* missil triplo */
      for (int k = -1; k <= 1; k++) {
        triangulo(cx - 8 * s, cy + k * 7 * s + 3 * s,
                  cx + 7 * s, cy + k * 7 * s - 3 * s,
                  cx + 10 * s, cy + k * 7 * s, COR(225, 232, 245));
        triangulo(cx - 8 * s, cy + k * 7 * s + 3 * s,
                  cx - 11 * s, cy + k * 7 * s + 6 * s,
                  cx - 4 * s, cy + k * 7 * s + 4 * s, COR(230, 80, 80));
      }
      break;
    case 31: /* quebra total */
      ret(cx - 2 * s, cy - 8 * s, 5 * s, 14 * s, COR(140, 100, 60));
      ret(cx - 10 * s, cy - 12 * s, 20 * s, 8 * s, COR(110, 118, 155));
      ret(cx - 10 * s, cy - 12 * s, 20 * s, 3 * s, COR(220, 230, 250));
      estrela4(cx, cy + 8 * s, 5 * s, COR(255, 205, 80));
      break;
    case 32: case 33: /* vento / furacao */
      for (int k = 0; k < 3; k++) {
        int yy = cy + (k - 1) * 6 * s;
        linha_grossa(cx - 10 * s, yy, cx + (4 - k * 2) * s, yy,
                     COR(170, 240, 255));
        circ_contorno(cx + (6 - k * 2) * s, yy - 2 * s, 3 * s,
                      COR(220, 250, 255));
      }
      if (chip == 33) estrela4(cx, cy, 5 * s, COR(255, 255, 255));
      break;
    case 34: /* nuvem toxica */
      circ(cx - 6 * s, cy + 2 * s, 6 * s, COR(120, 200, 80));
      circ(cx + 5 * s, cy + 2 * s, 7 * s, COR(100, 185, 70));
      circ(cx, cy - 3 * s, 7 * s, COR(150, 225, 105));
      circ(cx - 3 * s, cy - 2 * s, 2 * s, COR(60, 110, 45));
      circ(cx + 4 * s, cy, 2 * s, COR(60, 110, 45));
      break;
    case 35: /* dreno vital */
      circ(cx - 4 * s, cy - 4 * s, 5 * s, COR(240, 80, 110));
      circ(cx + 4 * s, cy - 4 * s, 5 * s, COR(240, 80, 110));
      triangulo(cx - 8 * s, cy - 2 * s, cx + 8 * s, cy - 2 * s,
                cx, cy + 10 * s, COR(220, 55, 90));
      estrela4(cx - 7 * s, cy - 8 * s, 3 * s, COR(140, 255, 170));
      break;
    case 36: case 37: /* painel lava / gelo */
      ret(cx - 11 * s, cy - 7 * s, 22 * s, 14 * s,
          chip == 36 ? COR(230, 110, 40) : COR(170, 225, 250));
      moldura(cx - 11 * s, cy - 7 * s, 22 * s, 14 * s,
              chip == 36 ? COR(255, 190, 90) : COR(255, 255, 255));
      if (chip == 36) {
        circ(cx - 4 * s, cy, 3 * s, COR(255, 220, 110));
        circ(cx + 5 * s, cy + 2 * s, 2 * s, COR(255, 240, 160));
      } else {
        linha(cx - 7 * s, cy + 5 * s, cx + 2 * s, cy - 5 * s,
              COR(255, 255, 255));
        linha(cx - 1 * s, cy + 5 * s, cx + 8 * s, cy - 5 * s,
              COR(255, 255, 255));
      }
      break;
    case 38: /* reparo: chave */
      circ_contorno(cx + 5 * s, cy - 6 * s, 5 * s, COR(200, 210, 230));
      linha_grossa(cx + 2 * s, cy - 3 * s, cx - 7 * s, cy + 8 * s,
                   COR(170, 182, 205));
      estrela4(cx - 8 * s, cy - 7 * s, 4 * s, COR(140, 255, 170));
      break;
    case 39: /* fantasma aliado */
      circ(cx, cy - 3 * s, 8 * s, COR(242, 247, 255));
      ret(cx - 8 * s, cy - 3 * s, 16 * s, 9 * s, COR(242, 247, 255));
      circ(cx - 3 * s, cy - 4 * s, 2 * s, COR(38, 34, 78));
      circ(cx + 3 * s, cy - 4 * s, 2 * s, COR(38, 34, 78));
      circ(cx - 5 * s, cy + 7 * s, 3 * s, COR(242, 247, 255));
      circ(cx + 5 * s, cy + 7 * s, 3 * s, COR(242, 247, 255));
      break;
    case 40: /* golem */
      ret(cx - 8 * s, cy - 10 * s, 16 * s, 14 * s, COR(150, 130, 105));
      ret(cx - 8 * s, cy - 10 * s, 16 * s, 4 * s, COR(190, 168, 135));
      circ(cx - 4 * s, cy - 4 * s, 2 * s, COR(255, 210, 90));
      circ(cx + 4 * s, cy - 4 * s, 2 * s, COR(255, 210, 90));
      ret(cx - 12 * s, cy - 4 * s, 5 * s, 12 * s, COR(130, 112, 88));
      ret(cx + 7 * s, cy - 4 * s, 5 * s, 12 * s, COR(130, 112, 88));
      break;
    case 41: /* torre vigia */
      ret(cx - 6 * s, cy - 2 * s, 12 * s, 12 * s, COR(110, 120, 165));
      ret(cx - 8 * s, cy - 8 * s, 16 * s, 7 * s, COR(80, 90, 140));
      circ(cx, cy - 5 * s, 3 * s, COR(255, 120, 110));
      ret(cx + 4 * s, cy - 6 * s, 8 * s, 3 * s, COR(60, 66, 110));
      break;
    case 42: /* buster turbo */
      ret(cx - 10 * s, cy - 3 * s, 14 * s, 7 * s, COR(90, 200, 245));
      circ(cx + 7 * s, cy, 5 * s, COR(255, 225, 110));
      estrela4(cx + 7 * s, cy, 8 * s, COR(255, 245, 180));
      break;
    case 43: /* passo rapido */
      triangulo(cx - 10 * s, cy + 6 * s, cx + 2 * s, cy - 8 * s,
                cx + 4 * s, cy + 6 * s, COR(120, 235, 190));
      ret(cx - 10 * s, cy + 6 * s, 20 * s, 4 * s, COR(70, 190, 150));
      linha_grossa(cx - 12 * s, cy - 4 * s, cx - 4 * s, cy - 4 * s,
                   COR(190, 255, 225));
      break;
    case 44: /* relogio parado */
      circ(cx, cy, 10 * s, COR(240, 225, 180));
      circ_contorno(cx, cy, 10 * s, COR(170, 130, 60));
      linha_grossa(cx, cy, cx, cy - 7 * s, COR(90, 70, 40));
      linha_grossa(cx, cy, cx + 5 * s, cy + 2 * s, COR(90, 70, 40));
      break;
    case 45: /* meteoros */
      for (int k = 0; k < 3; k++) {
        int ox = (k - 1) * 8 * s, oy = (k % 2) * 7 * s;
        circ(cx + ox + 3 * s, cy + oy + 3 * s, 4 * s, COR(200, 120, 80));
        linha_grossa(cx + ox + 1 * s, cy + oy + 1 * s,
                     cx + ox - 6 * s, cy + oy - 8 * s, COR(255, 170, 80));
      }
      break;
    case 46: /* eco */
      circ_contorno(cx, cy, 9 * s, COR(170, 140, 255));
      circ_contorno(cx, cy, 6 * s, COR(210, 190, 255));
      circ_contorno(cx, cy, 3 * s, COR(255, 255, 255));
      break;
    case 47: /* ima de moedas */
      ret(cx - 8 * s, cy - 9 * s, 6 * s, 12 * s, COR(230, 70, 70));
      ret(cx + 2 * s, cy - 9 * s, 6 * s, 12 * s, COR(230, 70, 70));
      ret(cx - 8 * s, cy + 1 * s, 16 * s, 5 * s, COR(200, 55, 55));
      ret(cx - 8 * s, cy - 9 * s, 6 * s, 4 * s, COR(245, 245, 250));
      ret(cx + 2 * s, cy - 9 * s, 6 * s, 4 * s, COR(245, 245, 250));
      circ(cx, cy + 9 * s, 3 * s, COR(255, 214, 80));
      break;
    default:
      estrela4(cx, cy, 9 * s, COR(255, 225, 130));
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
  estrela4(268, 14, 5, COR(190, 240, 255));  /* pontos */
  snprintf(buf, sizeof buf, "%d", pontuacao);
  texto_contorno(276, 9, 1, COR(210, 245, 255), COR(10, 14, 44), buf);
  circ(332, 14, 6, COR(190, 140, 40));       /* Moedas de Dados */
  circ(332, 14, 4, COR(255, 214, 80));
  circ(332, 14, 2, COR(255, 242, 180));
  snprintf(buf, sizeof buf, "%d", moedas);
  texto_contorno(341, 9, 1, COR(255, 232, 140), COR(10, 14, 44), buf);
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
  /* efeitos ativos em texto curto */
  {
    char buffs[64] = "";
    if (barreira_hp > 0) { char b[24];
      snprintf(b, sizeof b, "BARREIRA %d ", barreira_hp); strcat(buffs, b); }
    if (reflexo_timer > 0) strcat(buffs, "ESPELHO ");
    if (buster_timer > 0) strcat(buffs, "TURBO ");
    if (passo_timer > 0) strcat(buffs, "PASSO ");
    if (j_lento > 0) strcat(buffs, "LENTO!");
    if (buffs[0]) texto_contorno(12, 60, 1, COR(190, 255, 220),
                                 COR(10, 14, 44), buffs);
  }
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
  } else if (t->tipo == 8) { /* tiro pesado gigante */
    circ(x, y, 13, COR(30, 34, 70));
    circ(x, y, 11, COR(120, 160, 240));
    circ(x + 3, y, 7, COR(190, 230, 255));
    circ(x + 5, y, 3, COR(255, 255, 255));
    estrela4(x, y, 15, COR(255, 235, 160));
  } else if (t->tipo == 12) { /* teia da aranha */
    circ_contorno(x, y, 8, COR(240, 248, 255));
    circ_contorno(x, y, 5, COR(200, 225, 250));
    linha(x - 8, y, x + 8, y, COR(240, 248, 255));
    linha(x, y - 8, x, y + 8, COR(240, 248, 255));
  } else if (t->tipo == 13) { /* moeda do ladrao */
    circ(x, y, 7, COR(190, 140, 40));
    circ(x, y, 5, COR(255, 214, 80));
    circ(x, y, 2, COR(255, 240, 170));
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
  for (int k = 0; k < 6; k++) if (minas[k].ativo) {
    int x = centro_x(minas[k].col), y = centro_y(minas[k].lin) - 6;
    elipse(x, y, 11, 5, COR(40, 60, 48));
    elipse(x, y - 2, 8, 4, COR(70, 110, 84));
    circ(x, y - 4, 3, (quadro / 6) % 2 ? COR(255, 90, 80)
                                       : COR(160, 50, 50));
  }
  if (aliado_tipo == 1) { /* fantasma aliado ao lado */
    int ax = (int)j_x - 34, ay = (int)j_y - 6 +
             (int)(sinf(quadro * 0.12f) * 3);
    desenhar_fantasma(ax, ay, 10, COR(210, 245, 255), COR(38, 90, 140),
                      0, 0);
  } else if (aliado_tipo == 2) { /* torre vigia */
    int ax = (int)j_x - 34, ay = (int)j_y;
    ret(ax - 8, ay - 26, 16, 26, COR(80, 90, 140));
    ret(ax - 10, ay - 34, 20, 10, COR(58, 66, 110));
    circ(ax, ay - 29, 4, (quadro / 8) % 2 ? COR(255, 120, 110)
                                          : COR(190, 70, 70));
    ret(ax + 6, ay - 31, 12, 4, COR(44, 50, 90));
  }
  if (barreira_hp > 0) {
    for (int a = 0; a < 6; a++) {
      float r1 = a * 3.14159f / 3.0f, r2 = (a + 1) * 3.14159f / 3.0f;
      linha((int)(j_x + cosf(r1) * 27), (int)(j_y - 27 + sinf(r1) * 31),
            (int)(j_x + cosf(r2) * 27), (int)(j_y - 27 + sinf(r2) * 31),
            COR(140, 235, 255));
    }
  }
  if (j_lento > 0) { /* teia grudada */
    circ_contorno((int)j_x, (int)j_y - 24, 20, COR(240, 248, 255));
    linha((int)j_x - 20, (int)j_y - 24, (int)j_x + 20, (int)j_y - 24,
          COR(240, 248, 255));
    linha((int)j_x, (int)j_y - 44, (int)j_x, (int)j_y - 4,
          COR(240, 248, 255));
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
  texto_contorno((FB_W - largura_texto("CAÇADOR DE VIRUS", 2)) / 2, cy + 30, 2,
                 COR(255, 232, 120), COR(70, 44, 8), "CAÇADOR DE VIRUS");
}
static void desenhar_titulo(void) {
  fundo_rede();
  desenhar_paineis();
  painel_texto(52, 10, 296, 82);
  desenhar_logo(22);
  texto_c(76, 1, COR(205, 230, 255), "BATALHA EM GRADE COM CHIPS");
  /* fantasmas atras e lutadores emoldurando o menu */
  Inimigo g; memset(&g, 0, sizeof g);
  g.ativo = 1; g.tipo = E_FANTASMA; g.hp = g.hp_max = 40;
  g.col = 0; g.lin = 0; g.x = 42; g.y = 122;
  desenhar_inimigo(&g);
  g.x = 358; desenhar_inimigo(&g);
  desenhar_personagem(0, 42, 196, 1, 0, 0);
  desenhar_personagem(5, 358, 196, 1, 0, 0);
  int tem_continuar = cont_fase > 0;
  int n_opcoes = tem_continuar ? 5 : 4;
  painel_texto(88, 118, 224, tem_continuar ? 104 : 92);
  char op_continuar[40];
  snprintf(op_continuar, sizeof op_continuar, "CONTINUAR - FASE %d",
           cont_fase);
  const char *opcoes[5] = {op_continuar, "NOVO JOGO - 8 FASES",
                           "MODO INFINITO", "COMO JOGAR", "LOJA DE CHIPS"};
  for (int i = 0; i < n_opcoes; i++) {
    const char *rotulo = opcoes[tem_continuar ? i : i + 1];
    int y = (tem_continuar ? 126 : 132) + i * (tem_continuar ? 19 : 20);
    if (i == menu_sel) {
      ret_grad(98, y - 5, 204, 19, COR(46, 90, 180), COR(24, 48, 120));
      cantos(98, y - 5, 204, 19, 8, COR(255, 232, 120));
      triangulo(108 + (quadro / 8) % 3, y, 116 + (quadro / 8) % 3, y + 4,
                108 + (quadro / 8) % 3, y + 8, COR(255, 232, 120));
    }
    texto_c(y, 1, i == menu_sel ? COR(255, 255, 255) : COR(165, 198, 235),
            rotulo);
  }
  char buf[72];
  snprintf(buf, sizeof buf, "RECORDE %d  MOEDAS %d  BY DARKNESSMETAL7",
           recorde, moedas);
  texto_c_contorno(224, 1, COR(255, 235, 150), COR(10, 14, 44), buf);
}
static void desenhar_selecao(void) {
  fundo_rede();
  texto_c_contorno(12, 2, COR(175, 242, 255), COR(16, 30, 84),
                   "ESCOLHA SEU LUTADOR");
  for (int i = 0; i < 6; i++) {
    int x = 22 + (i % 3) * 124, y = 40 + (i / 3) * 84;
    if (i == pers_sel) {
      ret_alpha(x - 4, y - 4, 120, 84, COR(255, 220, 110), 70);
      painel_texto(x - 2, y - 2, 116, 80);
      cantos(x - 5, y - 5, 122, 86, 12, COR(255, 236, 150));
    } else {
      ret_grad(x, y, 112, 76, COR(22, 38, 92), COR(10, 18, 54));
      moldura(x, y, 112, 76, COR(52, 110, 180));
    }
    elipse(x + 56, y + 62, 26, 6, COR(16, 40, 96));
    elipse(x + 56, y + 62, 19, 4, COR(30, 72, 150));
    desenhar_personagem(i, x + 56, y + 60, 1, 0, 0);
    int w = largura_texto(PERSONAGENS[i].nome, 1);
    texto_contorno(x + 56 - w / 2, y + 66, 1,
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
    "DERROTAR INIMIGO DÁ MOEDAS DE DADOS",
    "GASTE AS MOEDAS NA LOJA DE CHIPS",
    "SEM DANO NA FASE = BÔNUS DE MOEDAS",
    "SOMBRA SÓ CAI P/ ESPADA OU GARRA",
    "START: PAUSA (X ABRE A LOJA)",
  };
  for (int i = 0; i < 13; i++) {
    losango(42, 55 + i * 12, 3, COR(110, 230, 255));
    texto(54, 52 + i * 12, 1, COR(232, 244, 255), linhas[i]);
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
    /* "RECUPERA+" (9 letras, 53px) vazava do cartao de 52px:
       sem espaco e largo demais, quebra antes do "+" final */
    if (!espaco && largura_texto(nome, 1) > 50) {
      char *mais = strchr(nome, '+');
      if (mais && mais > nome) {
        memmove(mais + 1, mais, strlen(mais) + 1);
        *mais = 0; espaco = mais; /* linha 1 nome, linha 2 "+" */
      }
    }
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
  snprintf(buf, sizeof buf, "FILA ATUAL: %d - MARCADOS: %d",
           fila_n, marcados);
  texto_c(178, 1, COR(190, 238, 255), buf);
  texto_c(192, 1, COR(165, 198, 235),
          "B: VOLTAR SEM TROCAR A FILA");
  if ((quadro / 20) % 2)
    texto_c_contorno(206, 1, COR(255, 255, 255), COR(10, 14, 44),
                     "START: TROCAR A FILA E LUTAR!");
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
  char buf[80];
  snprintf(buf, sizeof buf, "PONTOS %d   RECORDE %d", pontuacao, recorde);
  texto_c_contorno(190, 1, COR(255, 235, 150), COR(10, 14, 44), buf);
  snprintf(buf, sizeof buf, "MOEDAS %d (+%d NA PARTIDA)", moedas,
           moedas_ganhas_partida);
  texto_c_contorno(203, 1, COR(255, 232, 140), COR(10, 14, 44), buf);
  if ((quadro / 24) % 2)
    texto_c_contorno(218, 1, COR(255, 255, 255), COR(10, 14, 44),
                     "APERTE A PARA O TÍTULO");
}


static void desenhar_loja(void) {
  fundo_rede();
  desenhar_paineis();
  ret_alpha(0, 0, FB_W, FB_H, COR(4, 8, 34), 120);
  painel_texto(14, 10, 372, 220);
  texto_c_contorno(17, 2, COR(255, 236, 150), COR(80, 52, 8),
                   "LOJA DE CHIPS");
  /* saldo de Moedas de Dados */
  circ(286, 24, 7, COR(190, 140, 40));
  circ(286, 24, 5, COR(255, 214, 80));
  circ(286, 24, 2, COR(255, 242, 180));
  char buf[80];
  snprintf(buf, sizeof buf, "%d", moedas);
  texto_contorno(297, 20, 1, COR(255, 232, 140), COR(10, 14, 44), buf);
  snprintf(buf, sizeof buf, "PASTA %d/%d", chips_tem_n(), TOTAL_CHIPS);
  texto_contorno(24, 20, 1, COR(190, 238, 255), COR(10, 14, 44), buf);
  if (loja_msg_timer > 0 && loja_msg[0])
    texto_c(38, 1, COR(255, 240, 190), loja_msg);
  /* lista rolavel: 6 chips por vez */
  int inicio = loja_sel - 2;
  if (inicio < 0) inicio = 0;
  if (inicio > TOTAL_CHIPS - 6) inicio = TOTAL_CHIPS - 6;
  for (int v = 0; v < 6; v++) {
    int i = inicio + v;
    int x = 24, y = 52 + v * 24;
    int sel = i == loja_sel;
    if (sel) {
      ret_grad(x, y - 3, 196, 22, COR(52, 96, 190), COR(28, 54, 132));
      cantos(x, y - 3, 196, 22, 8, COR(255, 232, 120));
      triangulo(x + 4 + (quadro / 8) % 3, y + 4, x + 12 + (quadro / 8) % 3,
                y + 8, x + 4 + (quadro / 8) % 3, y + 12, COR(255, 232, 120));
    } else ret_alpha(x, y - 3, 196, 22, COR(16, 28, 74), 150);
    ret_grad(x + 16, y - 1, 20, 17, COR(252, 247, 224), COR(232, 218, 178));
    ret(x + 16, y - 1, 20, 4, COR(245, 175, 45));
    desenhar_icone_chip(i, x + 26, y + 9, 0);
    texto_contorno(x + 42, y + 4, 1,
                   chip_tem(i) ? COR(170, 235, 190) : COR(255, 255, 255),
                   COR(10, 14, 44), CHIPS[i].nome);
    if (chip_tem(i))
      texto(x + 150, y + 4, 1, COR(140, 235, 170), "JÁ TEM");
    else {
      circ(x + 152, y + 8, 5, COR(190, 140, 40));
      circ(x + 152, y + 8, 3, COR(255, 214, 80));
      snprintf(buf, sizeof buf, "%d", CHIPS[i].preco);
      texto_contorno(x + 160, y + 4, 1,
                     moedas >= CHIPS[i].preco ? COR(255, 232, 140)
                                              : COR(255, 150, 150),
                     COR(10, 14, 44), buf);
    }
  }
  /* detalhe do chip selecionado */
  int i = loja_sel;
  painel_texto(232, 49, 144, 146);
  ret_grad(262, 58, 84, 62, COR(252, 247, 224), COR(232, 218, 178));
  ret_grad(262, 58, 84, 14, COR(255, 196, 80), COR(232, 158, 36));
  moldura(262, 58, 84, 62, COR(150, 118, 60));
  circ(304, 65, 8, COR(120, 80, 20));
  circ(304, 65, 7, COR(255, 240, 190));
  char codigo[2] = {CHIPS[i].codigo == 5 ? '*'
                                         : (char)('A' + CHIPS[i].codigo), 0};
  texto(302, 62, 1, COR(96, 62, 12), codigo);
  desenhar_icone_chip(i, 304, 96, 1);
  texto(304 - largura_texto(CHIPS[i].nome, 1) / 2, 126, 1,
        COR(255, 255, 255), CHIPS[i].nome);
  if (CHIPS[i].dano) snprintf(buf, sizeof buf, "DANO %d", CHIPS[i].dano);
  else snprintf(buf, sizeof buf, "CHIP DE APOIO");
  texto(304 - largura_texto(buf, 1) / 2, 138, 1, COR(255, 190, 130), buf);
  /* descricao em duas linhas */
  {
    char desc[64];
    snprintf(desc, sizeof desc, "%s", CHIPS[i].desc);
    char *nl = strchr(desc, '\n');
    if (nl) {
      *nl = 0;
      texto(304 - largura_texto(desc, 1) / 2, 152, 1,
            COR(214, 234, 255), desc);
      texto(304 - largura_texto(nl + 1, 1) / 2, 163, 1,
            COR(214, 234, 255), nl + 1);
    } else texto(304 - largura_texto(desc, 1) / 2, 157, 1,
                 COR(214, 234, 255), desc);
  }
  if (chip_tem(i)) {
    const char *ja = "JÁ ESTÁ NA PASTA";
    texto(304 - largura_texto(ja, 1) / 2, 178, 1, COR(140, 235, 170), ja);
  } else {
    snprintf(buf, sizeof buf, "PREÇO: %d MOEDAS", CHIPS[i].preco);
    texto(304 - largura_texto(buf, 1) / 2, 178, 1,
          moedas >= CHIPS[i].preco ? COR(255, 232, 140)
                                   : COR(255, 150, 150), buf);
  }
  texto_c(202, 1, COR(214, 234, 255),
          loja_volta == T_LUTA ? "A: COMPRAR   B: IR PRA PRÓXIMA FASE"
                               : "A: COMPRAR   B: VOLTAR   L/R: PÁGINA");
  texto_c(214, 1, COR(165, 198, 235),
          "CHIPS COMPRADOS ENTRAM NA TELA DE CHIPS");
  if (loja_confirmando) { /* confirmacao de compra */
    ret_alpha(0, 0, FB_W, FB_H, COR(4, 8, 34), 170);
    painel_texto(70, 78, 260, 84);
    texto_c_contorno(90, 1, COR(255, 255, 255), COR(10, 14, 44),
                     "COMPRAR ESTE CHIP?");
    desenhar_icone_chip(i, 200, 110, 0);
    snprintf(buf, sizeof buf, "%s - %d MOEDAS", CHIPS[i].nome,
             CHIPS[i].preco);
    texto_c(124, 1, COR(255, 236, 150), buf);
    texto_c(140, 1, COR(190, 255, 205), "A: SIM, COMPRAR    B: NÃO");
  }
}
static void sair_da_loja(void) {
  loja_confirmando = 0;
  if (loja_volta == T_LUTA) {
    iniciar_fase(loja_proxima_fase);
    estado = T_LUTA;
  } else if (loja_volta == T_PAUSA) {
    estado = T_PAUSA;
  } else {
    estado = T_TITULO; musica_pedida = 0;
  }
}
static void atualizar_loja(Entrada in) {
  if (loja_msg_timer > 0 && loja_msg_timer < 9000) loja_msg_timer--;
  if (loja_confirmando) {
    /* aperto simultaneo: cancelar vence comprar (A+B nao compra) */
    if ((in.b && !ant.b) || (in.select && !ant.select)) {
      loja_confirmando = 0; som(0);
    } else if (in.a && !ant.a) {
      int i = loja_sel;
      moedas -= CHIPS[i].preco;
      chip_dar(i); salvar(); som(7);
      snprintf(loja_msg, sizeof loja_msg, "CHIP NOVO NA PASTA: %s!",
               CHIPS[i].nome);
      loja_msg_timer = 300;
      loja_confirmando = 0;
    }
    return;
  }
  /* uma acao por quadro: navegar nao confirma o chip novo
     junto, e sair (B/START/SELECT) vence o A simultaneo */
  if (in.baixo && !ant.baixo) {
    loja_sel = (loja_sel + 1) % TOTAL_CHIPS; som(0); return;
  }
  if (in.cima && !ant.cima) {
    loja_sel = (loja_sel + TOTAL_CHIPS - 1) % TOTAL_CHIPS; som(0); return;
  }
  if (in.r && !ant.r) {
    loja_sel = (loja_sel + 6) % TOTAL_CHIPS; som(0); return;
  }
  if (in.l && !ant.l) {
    loja_sel = (loja_sel + TOTAL_CHIPS - 6) % TOTAL_CHIPS; som(0); return;
  }
  if ((in.b && !ant.b) || (in.start && !ant.start) ||
      (in.select && !ant.select)) {
    som(7); sair_da_loja(); return;
  }
  if (in.a && !ant.a) {
    int i = loja_sel;
    if (chip_tem(i)) {
      snprintf(loja_msg, sizeof loja_msg, "VOCÊ JÁ TEM ESSE CHIP");
      loja_msg_timer = 240; som(8);
    } else if (moedas < CHIPS[i].preco) {
      snprintf(loja_msg, sizeof loja_msg,
               "MOEDAS INSUFICIENTES: FALTAM %d", CHIPS[i].preco - moedas);
      loja_msg_timer = 240; som(8);
    } else {
      loja_confirmando = 1; som(7);
    }
  }
}

/* ---------- fluxo principal ---------- */
int motor_iniciar(const char *dir) {
  if (dir) snprintf(dir_save, sizeof dir_save, "%s", dir);
  else dir_save[0] = 0;
  carregar();
  motor_ligado = 1;
  estado = T_TITULO; menu_sel = 0; pers_sel = 0; jogador = 0;
  continuar_pendente = 0; modo_infinito = 0;
  j_hp = j_hp_max = PERSONAGENS[0].hp;
  memset(&ant, 0, sizeof ant);
  musica_pedida = 0;
  return 0;
}
/* HOME/fechar e o jeito normal de sair no 3DS: sem guardar
   aqui, as moedas ganhas na fase atual (e um recorde novo)
   sumiam, porque salvar() so rodava ao morrer, desistir,
   comprar ou fechar a fase -- fechar na pausa, no Custom ou
   na loja da pausa perdia o ganho da fase sem aviso. O
   checkpoint do Continuar nao muda: continua sendo o inicio
   da fase, so moedas/recorde/pasta ficam guardados, igual
   ao morrer/desistir. Antes do motor_iniciar (HOME no logo)
   nao salva nada, senao gravava o estado zerado por cima. */
void motor_encerrar(void) {
  if (!motor_ligado) return;
  if (estado != T_LUTA && estado != T_CUSTOM && estado != T_PAUSA &&
      estado != T_LOJA && estado != T_FIM)
    return; /* titulo/ajuda/selecao: nada novo pra guardar */
  if (pontuacao > recorde) recorde = pontuacao;
  salvar();
}
void motor_frame(Entrada in) {
  quadro++;
  if (aviso_timer > 0) aviso_timer--;
  switch (estado) {
    case T_TITULO: {
      /* Continuar so aparece com checkpoint salvo; sem ele o
         menu e o de sempre, nas mesmas posicoes */
      int n_opcoes = cont_fase > 0 ? 5 : 4;
      if (menu_sel >= n_opcoes) menu_sel = 0;
      /* uma acao por quadro: navegar nao ativa o item novo junto */
      if (in.baixo && !ant.baixo) {
        menu_sel = (menu_sel + 1) % n_opcoes; som(0);
      } else if (in.cima && !ant.cima) {
        menu_sel = (menu_sel + n_opcoes - 1) % n_opcoes; som(0);
      } else if ((in.a && !ant.a) || (in.start && !ant.start)) {
        som(7);
        int acao = cont_fase > 0 ? menu_sel : menu_sel + 1;
        if (acao == 0) iniciar_continuar();
        else if (acao == 3) estado = T_AJUDA;
        else if (acao == 4) {
          loja_volta = T_TITULO; loja_confirmando = 0;
          loja_msg[0] = 0; loja_msg_timer = 0; estado = T_LOJA;
        } else {
          modo_infinito = acao == 2;
          continuar_pendente = 0;
          estado = T_SELECAO;
        }
      }
      if (estado == T_TITULO) desenhar_titulo();
      else if (estado == T_SELECAO) desenhar_selecao();
      else if (estado == T_LUTA) desenhar_luta();
      else if (estado == T_LOJA) desenhar_loja();
      else desenhar_ajuda();
      break;
    }
    case T_AJUDA:
      if ((in.a && !ant.a) || (in.b && !ant.b) || (in.select && !ant.select))
        estado = T_TITULO;
      if (estado == T_AJUDA) desenhar_ajuda();
      else desenhar_titulo();
      break;
    case T_SELECAO:
      /* uma acao por quadro; SELECT (voltar) vence o A simultaneo */
      if (in.dir && !ant.dir) pers_sel = (pers_sel + 1) % 6;
      else if (in.esq && !ant.esq) pers_sel = (pers_sel + 5) % 6;
      else if (in.baixo && !ant.baixo) pers_sel = (pers_sel + 3) % 6;
      else if (in.cima && !ant.cima) pers_sel = (pers_sel + 3) % 6;
      else if (in.select && !ant.select) {
        continuar_pendente = 0; estado = T_TITULO;
      } else if ((in.a && !ant.a) || (in.start && !ant.start)) {
        som(7);
        if (continuar_pendente)
          iniciar_partida(cont_fase, cont_pontos, cont_hp);
        else iniciar_jogo();
      }
      /* SELECT volta pro titulo: desenhar a luta aqui piscava
         a arena por um quadro antes do titulo aparecer */
      if (estado == T_SELECAO) desenhar_selecao();
      else if (estado == T_TITULO) desenhar_titulo();
      else desenhar_luta();
      break;
    case T_LUTA:
      atualizar_luta(in);
      desenhar_luta();
      break;
    case T_CUSTOM:
      /* uma acao por quadro: navegar nao marca o chip novo junto,
         marcar nao confirma junto. B/SELECT volta sem trocar
         a fila nem gastar a barra (antes nao tinha volta:
         abrir o Custom sem querer obrigava a confirmar e
         jogava fora a fila que ja tinha, chip coletado e
         sobra da fase anterior inclusos); voltar vence o
         A/START simultaneo, igual a loja. A mao fica
         guardada e o X reabre ela igual, sem sortear. */
      if ((in.b && !ant.b) || (in.select && !ant.select)) {
        if (in.b) b_espera_soltar = 1; /* B segurado nao atira */
        estado = T_LUTA; som(0);
        avisar("FILA MANTIDA! X REABRE OS CHIPS");
      }
      else if (in.dir && !ant.dir) mao_cursor = (mao_cursor + 1) % 5;
      else if (in.esq && !ant.esq) mao_cursor = (mao_cursor + 4) % 5;
      else if (in.a && !ant.a) {
        if (mao_sel[mao_cursor]) mao_sel[mao_cursor] = 0;
        else if (selecao_valida(mao_cursor)) { mao_sel[mao_cursor] = 1; som(7); }
        else { avisar("CODIGO DIFERENTE!"); som(8); }
      }
      else if (in.start && !ant.start) {
        /* B apertado aqui dentro e segurado ao voltar nao
           carrega sozinho: so vale depois de solto na luta */
        if (in.b) b_espera_soltar = 1;
        confirmar_custom();
      }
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
      texto_c(132, 1, COR(214, 234, 255), "START: CONTINUAR");
      texto_c(144, 1, COR(255, 236, 150), "X: LOJA DE CHIPS");
      texto_c(156, 1, COR(255, 190, 190), "SELECT: DESISTIR");
      /* uma acao por quadro, na ordem da tela; desistir (SELECT)
         nunca vence START/X apertados junto */
      if (in.start && !ant.start) {
        if (in.b) b_espera_soltar = 1; /* idem Custom */
        estado = T_LUTA;
      }
      else if (in.x && !ant.x) {
        loja_volta = T_PAUSA; loja_confirmando = 0;
        loja_msg[0] = 0; loja_msg_timer = 0; estado = T_LOJA; som(7);
      }
      else if (in.select && !ant.select) {
        /* desistir nao pode perder moedas/recorde da partida */
        if (pontuacao > recorde) recorde = pontuacao;
        salvar();
        estado = T_TITULO; musica_pedida = 0;
      }
      break;
    case T_LOJA:
      atualizar_loja(in);
      if (estado == T_LOJA) desenhar_loja();
      else if (estado == T_LUTA || estado == T_PAUSA) desenhar_luta();
      else desenhar_titulo();
      break;
    case T_FIM:
      fim_timer++;
      desenhar_fim();
      if (fim_timer > 40 && ((in.a && !ant.a) || (in.start && !ant.start)))
        estado = T_TITULO;
      break;
  }
  /* status da tela de baixo */
  if (estado == T_LOJA)
    snprintf(status_txt, sizeof status_txt,
             "LOJA DE CHIPS\nMoedas de Dados: %d\nPasta: %d/%d chips\n"
             "A comprar  B voltar  L/R pagina",
             moedas, chips_tem_n(), TOTAL_CHIPS);
  else if (estado == T_LUTA || estado == T_CUSTOM || estado == T_PAUSA)
    snprintf(status_txt, sizeof status_txt,
             "%s\nHP %d/%d  PONTOS %d  MOEDAS %d\nB buster (segure p/ carga)\n"
             "A chip  X tela de chips  Y especial\nL/R gira chips  START pausa",
             PERSONAGENS[jogador].nome, j_hp, j_hp_max, pontuacao, moedas);
  else
    snprintf(status_txt, sizeof status_txt,
             "REDE FANTASMA - CAÇADOR DE VIRUS\nBy DarknessMetal7\n"
             "6 lutadores - 8 fases - infinito\nRecorde: %d  Moedas: %d",
             recorde, moedas);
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
           "abat_f=%d abat_v=%d fila=%d custom=%d especial=%d pers=%d "
           "moedas=%d chips=%d cenario=%d loja_sel=%d bonus=%d recorde=%d "
           "fila0=%d mao0=%d mao1=%d mao2=%d mao3=%d mao4=%d",
           estado, fase, etapa, j_hp, pontuacao, inimigos_vivos(),
           abatidos_f, abatidos_v, fila_n, custom_medidor,
           especial_medidor, jogador, moedas, chips_tem_n(),
           cenario_atual() + 1, loja_sel, ultimo_bonus, recorde,
           fila_n ? fila_chips[0] : -1, mao_chip[0], mao_chip[1],
           mao_chip[2], mao_chip[3], mao_chip[4]);
}
