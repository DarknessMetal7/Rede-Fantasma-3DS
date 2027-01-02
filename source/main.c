/* Rede Fantasma - Caçador de Virus (3DS): jogo original EMBUTIDO.
   Motor proprio desenha 400x240 na tela de cima; tela de baixo
   mostra status/comandos em pt-BR. Musica chiptune e efeitos
   sintetizados no aparelho (sem dspfirm abre mudo, sem crash).
   Old/New 3DS, 2DS e New 2DS XL: SystemMode 64MB, sem 3D. */
#include <3ds.h>
#include <citro2d.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "motor.h"
#include "logo_som.h"
#include "logo_efeito.h" /* fade/zoom/brilho da logo */ /* riff oficial da logo Team Darkness Metal */
#include "log_jogo.h"
#include "sprites_t3x.h" /* atlas gfx/sprites.t3s (logo_team = idx 0) */
#define PI_D 3.14159265358979323846
/* Versao nomeada: 3.1.0 foi a do .cia da renomeacao
 * (2026-12-20); a 3.2.0 junta o Continuar (2026-12-28, antes
 * marcador dev-2026-12-28) e o logo Team Darkness Metal na
 * abertura. O makerom do workflow acompanha (-major 3 -minor 2). */
#define RF_VERSAO "3.2.1"

static C3D_RenderTarget *topT, *botT;
static C2D_TextBuf buf;
static C3D_Tex fbTex;
static Tex3DS_SubTexture fbSub;
static C2D_Image fbImg;
/* O que ja ligou, pra desligar cada servico uma vez so
 * em qualquer saida (normal, HOME ou erro na abertura). */
static int g_gfx_ok, g_c3d_ok, g_c2d_ok, g_tex_ok, g_loop_ok;

static void texto(float x, float y, float s, u32 c, const char *t) {
  if (!buf || !t) return;
  C2D_Text tx; C2D_TextBufClear(buf); C2D_TextParse(&tx, buf, t);
  C2D_TextOptimize(&tx);
  C2D_DrawText(&tx, C2D_WithColor, x, y, 0.9f, s, s, c);
}
/* framebuffer 400x240 -> textura 512x256 (tiles 8x8 Morton).
   Motor empacota R<<24|G<<16|B<<8|A; em memoria little-endian
   vira bytes A,B,G,R = formato GPU_RGBA8. Nao inverter. */
static void subir_fb(void) {
  uint32_t *fb = motor_fb();
  uint32_t *dst = (uint32_t *)fbTex.data;
  for (int y = 0; y < FB_H; y++)
    for (int x = 0; x < FB_W; x++) {
      int m = (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) | ((y & 2) << 2) |
              ((x & 4) << 2) | ((y & 4) << 3);
      dst[((y >> 3) * 64 + (x >> 3)) * 64 + m] = fb[y * FB_W + x];
    }
  C3D_TexFlush(&fbTex);
}

/* ---------- audio sintetizado: 3 temas chiptune originais ---------- */
static int g_ndsp = 0;
static ndspWaveBuf g_musica_wb, g_som_wb[8];
static void *g_musica_buf = NULL, *g_som_buf[8];
static int dsp_disponivel(void) {
  FILE *f = fopen("sdmc:/3ds/dspfirm.cdc", "rb");
  if (!f) return 0;
  fclose(f); return 1;
}
static void audio_iniciar(void) {
  if (!dsp_disponivel()) {
    logJogo("AVISO", "audio_mudo", "sem sdmc:/3ds/dspfirm.cdc");
    return;
  }
  if (ndspInit() != 0) {
    logJogo("AVISO", "audio_mudo", "ndspInit falhou");
    return;
  }
  ndspSetOutputMode(NDSP_OUTPUT_STEREO);
  g_ndsp = 1;
}
/* titulo calmo, batalha agitada, chefe tenso (notas MIDI) */
static const int TEMAS[3][32] = {
 {64,67,71,67, 62,66,69,66, 60,64,67,64, 59,62,66,62,
  64,67,71,74, 71,67,66,62, 60,64,69,66, 64,0,64,0},
 {69,72,76,72, 69,72,76,79, 77,74,71,74, 76,72,69,72,
  69,72,76,72, 81,79,76,72, 74,71,74,77, 76,0,76,0},
 {57,57,60,57, 56,56,59,56, 57,57,60,63, 62,60,59,56,
  57,57,60,57, 65,63,60,59, 56,59,62,65, 64,0,57,0}};
static void tocar_musica(int faixa) {
  if (!g_ndsp || faixa < 0 || faixa > 2) return;
  int amostras = 22050 * 8;
  int16_t *pcm = linearAlloc(amostras * 2);
  if (!pcm) return;
  float freq_nota[32], freq_baixo[32];
  for (int p = 0; p < 32; p++) {
    int nota = TEMAS[faixa][p];
    int baixo = TEMAS[faixa][p & ~3] - 12;
    freq_nota[p] = nota ? (float)(440.0 * pow(2.0, (nota - 69) / 12.0)) : 0;
    freq_baixo[p] = baixo > 20 ? (float)(440.0 * pow(2.0, (baixo - 69) / 12.0)) : 0;
  }
  for (int s = 0; s < amostras; s++) {
    float t = s / 22050.0f;
    int passo = (int)(t * 4) % 32;
    float v = 0;
    if (freq_nota[passo] > 0) {
      float env = 1.0f - fmodf(t * 4, 1.0f) * 0.55f;
      float onda = sinf(2 * (float)PI_D * freq_nota[passo] * t) >= 0 ? 1.0f : -1.0f;
      v += onda * 0.14f * env; /* onda quadrada = clima chiptune */
      v += sinf(2 * (float)PI_D * freq_nota[passo] * 2 * t) * 0.10f * env;
    }
    if (freq_baixo[passo] > 0)
      v += sinf(2 * (float)PI_D * freq_baixo[passo] * t) * 0.22f;
    if (v > 0.9f) v = 0.9f;
    if (v < -0.9f) v = -0.9f;
    pcm[s] = (int16_t)(v * 32767);
  }
  ndspChnReset(0);
  if (g_musica_buf) linearFree(g_musica_buf);
  g_musica_buf = pcm;
  float mix[12] = {0.7f, 0.7f};
  ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
  ndspChnSetRate(0, 22050.0f);
  ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
  ndspChnSetMix(0, mix);
  DSP_FlushDataCache(pcm, amostras * 2);
  memset(&g_musica_wb, 0, sizeof g_musica_wb);
  g_musica_wb.data_vaddr = pcm;
  g_musica_wb.nsamples = amostras;
  g_musica_wb.looping = true;
  ndspChnWaveBufAdd(0, &g_musica_wb);
}
static void tocar_som(int id) {
  if (!g_ndsp || id < 0) return;
  static const double FREQ[] = {660, 990, 440, 220, 180, 1320, 880, 1560, 140, 520};
  double f0 = FREQ[id % 10];
  int amostras = 22050 / 5;
  int16_t *pcm = linearAlloc(amostras * 2);
  if (!pcm) return;
  for (int s = 0; s < amostras; s++) {
    double t = s / 22050.0;
    double f = f0 * (id == 1 || id == 5 || id == 7 ? 1.0 + t * 2.0
                                                    : 1.0 - t * 0.9);
    double env = 1.0 - t * 5;
    if (env < 0) env = 0;
    double v = sinf((float)(2 * PI_D * f * t)) * 0.45 * env;
    pcm[s] = (int16_t)(v * 32767);
  }
  static int canal = 1;
  canal = 1 + (canal % 7);
  ndspChnReset(canal);
  if (g_som_buf[canal]) linearFree(g_som_buf[canal]);
  g_som_buf[canal] = pcm;
  float mix[12] = {0.8f, 0.8f};
  ndspChnSetInterp(canal, NDSP_INTERP_LINEAR);
  ndspChnSetRate(canal, 22050.0f);
  ndspChnSetFormat(canal, NDSP_FORMAT_MONO_PCM16);
  ndspChnSetMix(canal, mix);
  DSP_FlushDataCache(pcm, amostras * 2);
  memset(&g_som_wb[canal], 0, sizeof g_som_wb[canal]);
  g_som_wb[canal].data_vaddr = pcm;
  g_som_wb[canal].nsamples = amostras;
  g_som_wb[canal].looping = false;
  ndspChnWaveBufAdd(canal, &g_som_wb[canal]);
}
static void audio_encerrar(void) {
  if (g_ndsp) {
    for (int ch = 0; ch < 8; ch++) { ndspChnSetPaused(ch, true); ndspChnWaveBufClear(ch); }
    ndspExit();
    g_ndsp = 0;
  }
  if (g_musica_buf) { linearFree(g_musica_buf); g_musica_buf = NULL; }
  for (int ch = 0; ch < 8; ch++)
    if (g_som_buf[ch]) { linearFree(g_som_buf[ch]); g_som_buf[ch] = NULL; }
}

/* Desliga tudo que ligou, uma vez so, na mesma ordem da
 * saida normal ja auditada em 2026-12-22 (sincronizar a
 * GPU antes de apagar textura/target). Antes, a saida de
 * erro na abertura vazava topT/botT/fbTex ja criados e
 * cada caminho desligava um conjunto diferente. */
static void encerrar_tudo(void) {
  if (g_c3d_ok && g_loop_ok) C3D_FrameSync();
  audio_encerrar();
  if (g_tex_ok) { C3D_TexDelete(&fbTex); g_tex_ok = 0; }
  if (buf) { C2D_TextBufDelete(buf); buf = NULL; }
  if (g_c2d_ok) { C2D_Fini(); g_c2d_ok = 0; }
  if (topT) { C3D_RenderTargetDelete(topT); topT = NULL; }
  if (botT) { C3D_RenderTargetDelete(botT); botT = NULL; }
  if (g_c3d_ok) { C3D_Fini(); g_c3d_ok = 0; }
  if (g_gfx_ok) { gfxExit(); g_gfx_ok = 0; }
}
/* Migalha de tela pro log (estado do motor, sem dado
 * pessoal). logJogoTela ignora repetida, entao pode
 * chamar todo quadro. */
static void log_tela_atual(void) {
  static const char *nomes[] = {"TITULO", "AJUDA", "SELECAO",
                                "LUTA",   "CUSTOM", "PAUSA",
                                "FIM",    "LOJA"};
  char debug[512];
  motor_debug(debug, sizeof debug);
  const char *p = strstr(debug, "estado=");
  int estado = p ? atoi(p + 7) : -1;
  if (estado >= 0 && estado < 8) logJogoTela(nomes[estado]);
}

/* Logo da desenvolvedora (Team Darkness Metal, aprovada pelo
 * Guigo em 2026-12-29 p/ todos os projetos): tela de cima cheia
 * 400x240 por ~144 quadros (2,4 s, igual ao Aquela Galera), com
 * fade nas pontas; botao/toque nao pula. Vem do atlas
 * embutido (gfx/sprites.t3s, so o logo no indice 0) — sem
 * romfs, como o resto do jogo. Falha ao carregar NAO impede o
 * jogo: segue direto pro titulo. HOME/fechar durante o logo
 * devolve 0 e o main cai na limpeza unica (encerrar_tudo).
 * A folha e liberada aqui mesmo, depois de sincronizar a GPU
 * (nunca apagar textura com quadro na fila). */
static int mostrar_logo_team(void) {
  /* Etapa 1 da intro da desenvolvedora (2026-12-30): texto
   * "Team Darkness Metal Apresenta" por 90 quadros (1,5 s),
   * fade de entrada/saida, fundo preto (sem branco), ANTES
   * da logo com o riff (etapa 2, logo abaixo). NAO pulavel:
   * botao/toque e consumido e ignorado (nao vaza pra UI);
   * so o HOME do sistema fecha: aptMainLoop falso devolve o
   * retorno de saida e o main vai pra limpeza, sem UI/BGM. */
  if (topT != NULL && botT != NULL) {
      int qa;
      for (qa = 0; qa < LOGO_APRESENTA_QUADROS; qa++) {
          int alfa;
          if (!aptMainLoop()) return 0; /* HOME */
          hidScanInput();
          (void)hidKeysDown(); /* consome: nao pula */
          alfa = logo_apresenta_alfa(qa);
          g_loop_ok = 1; /* desenho rodou */
          C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
          C2D_TargetClear(topT, C2D_Color32(0, 0, 0, 255));
          C2D_SceneBegin(topT);
          float w1 = 0.0f, h1 = 0.0f, w2 = 0.0f, h2 = 0.0f;
          if (buf) { C2D_Text tx; C2D_TextBufClear(buf);
          C2D_TextParse(&tx, buf, "Team Darkness Metal");
          C2D_TextOptimize(&tx);
          C2D_TextGetDimensions(&tx, 0.70f, 0.70f, &w1, &h1);
          C2D_TextBufClear(buf);
          C2D_TextParse(&tx, buf, "Apresenta");
          C2D_TextOptimize(&tx);
          C2D_TextGetDimensions(&tx, 0.52f, 0.52f, &w2, &h2); }
          texto(200.0f - w1 / 2.0f, 96.0f, 0.70f,
              C2D_Color32(248, 246, 255, 255), "Team Darkness Metal");
          texto(200.0f - w2 / 2.0f, 132.0f, 0.52f,
              C2D_Color32(147, 82, 255, 255), "Apresenta");
          if (alfa > 0)
              C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, 400.0f, 240.0f,
                                C2D_Color32(0, 0, 0, (u8)alfa));
          C2D_TargetClear(botT, C2D_Color32(0, 0, 0, 255));
          C2D_SceneBegin(botT);
          C3D_FrameEnd(0);
      }
  }
  C2D_SpriteSheet folha =
      C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
  if (folha == NULL) {
    logJogo("AVISO", "logo_falhou", "atlas nao carregou; segue sem logo");
    return 1;
  }
  C2D_Image img = C2D_SpriteSheetGetImage(folha, 0);
  if (!img.subtex || img.subtex->width == 0 ||
      img.subtex->height == 0) {
    logJogo("AVISO", "logo_falhou", "imagem do logo invalida; segue sem logo");
    C2D_SpriteSheetFree(folha);
    return 1;
  }
  int continuar = 1;
  logo_som_tocar(); /* riff junto da logo, antes da UI/BGM */
  for (int quadro = 0; quadro < 144; quadro++) {
    if (!aptMainLoop()) { continuar = 0; break; } /* HOME */
    hidScanInput();
    (void)hidKeysDown(); /* nao pulavel: consome o botao */
    int alfa = logo_efeito_alfa(quadro);
    int brilho = logo_efeito_brilho(quadro);
    float escala = logo_efeito_escala(quadro);
    g_loop_ok = 1; /* desenho rodou: encerrar_tudo sincroniza */
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topT, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(topT);
    C2D_DrawImageAt(img, (400.0f - 400.0f * escala) / 2.0f,
                    (240.0f - 240.0f * escala) / 2.0f, 0.1f, NULL,
                    400.0f * escala / img.subtex->width,
                    240.0f * escala / img.subtex->height);
    if (brilho > 0)
      C2D_DrawRectSolid(0, 0, 0.45f, 400, 240,
                        C2D_Color32(255, 255, 255, (u8)brilho));
    if (alfa > 0)
      C2D_DrawRectSolid(0, 0, 0.5f, 400, 240,
                        C2D_Color32(0, 0, 0, (u8)alfa));
    C2D_TargetClear(botT, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(botT);
    C3D_FrameEnd(0);
  }
  logo_som_parar(); /* HOME/fim corta o riff antes da BGM */
  C3D_FrameSync(); /* GPU parada antes de liberar a textura */
  C2D_SpriteSheetFree(folha);
  logJogo("INFO", "logo_team", "continuar=%d", continuar);
  return continuar;
}

int main(void) {
  /* Log primeiro de tudo: se fechar na abertura, a
   * proxima vez o log conta onde parou. */
  logJogoIniciar(NULL, RF_VERSAO);
  gfxInitDefault();
  g_gfx_ok = 1;
  gfxSet3D(false);
  if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
    logJogo("ERRO", "abertura_falhou", "C3D_Init");
    encerrar_tudo();
    logJogoEncerrar("erro_abertura");
    return 1;
  }
  g_c3d_ok = 1;
  if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) {
    logJogo("ERRO", "abertura_falhou", "C2D_Init");
    encerrar_tudo();
    logJogoEncerrar("erro_abertura");
    return 1;
  }
  g_c2d_ok = 1;
  C2D_Prepare();
  topT = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
  botT = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
  buf = C2D_TextBufNew(8192);
  g_tex_ok = C3D_TexInit(&fbTex, 512, 256, GPU_RGBA8) ? 1 : 0;
  if (!topT || !botT || !buf || !g_tex_ok) {
    logJogo("ERRO", "abertura_falhou",
            "target_cima=%d target_baixo=%d texto=%d textura=%d",
            topT != NULL, botT != NULL, buf != NULL, g_tex_ok);
    encerrar_tudo();
    logJogoEncerrar("erro_abertura");
    return 1;
  }
  C3D_TexSetFilter(&fbTex, GPU_NEAREST, GPU_NEAREST);
  fbSub.width = FB_W; fbSub.height = FB_H;
  fbSub.left = 0; fbSub.top = 1.0f;
  fbSub.right = FB_W / 512.0f; fbSub.bottom = 1.0f - FB_H / 256.0f;
  fbImg.tex = &fbTex; fbImg.subtex = &fbSub;

  /* Logo Team Darkness Metal depois do C2D/targets e antes do
   * titulo (motor/audio so ligam depois: a musica comeca no
   * menu). HOME no logo: limpeza unica e encerramento limpo,
   * igual a saida pelo HOME no jogo. */
  if (!mostrar_logo_team()) {
    logJogo("INFO", "saida_loop", "aptMainLoop falso no logo (HOME/fechar)");
    encerrar_tudo();
    logJogoEncerrar("home_ou_fechar");
    return 0;
  }

  motor_iniciar(NULL);
  audio_iniciar();
  logJogo("INFO", "abertura_ok", "audio=%d log=%s", g_ndsp,
          logJogoCaminho());

  while (aptMainLoop()) {
    g_loop_ok = 1;
    hidScanInput();
    u32 held = hidKeysHeld();
    circlePosition cp; hidCircleRead(&cp);
    Entrada in = {0};
    in.esq = (held & KEY_LEFT) || cp.dx < -40;
    in.dir = (held & KEY_RIGHT) || cp.dx > 40;
    in.cima = (held & KEY_UP) || cp.dy > 40;
    in.baixo = (held & KEY_DOWN) || cp.dy < -40;
    in.a = !!(held & KEY_A);
    in.b = !!(held & KEY_B);
    in.x = !!(held & KEY_X);
    in.y = !!(held & KEY_Y);
    in.l = !!(held & KEY_L);
    in.r = !!(held & KEY_R);
    /* START e pausa/confirmar no motor (nao e sair);
     * sair e pelo HOME, que faz aptMainLoop devolver
     * falso e cair na limpeza abaixo. */
    in.start = !!(held & KEY_START);
    in.select = !!(held & KEY_SELECT);
    motor_frame(in);
    log_tela_atual();
    int musica = motor_musica_pedido();
    if (musica >= 0) tocar_musica(musica);
    int som;
    while ((som = motor_som_pedido()) >= 0) tocar_som(som);

    subir_fb();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topT, C2D_Color32(10, 18, 60, 255));
    C2D_SceneBegin(topT);
    C2D_DrawImageAt(fbImg, 0, 0, 0.5f, NULL, 1.0f, 1.0f);
    C2D_TargetClear(botT, C2D_Color32(12, 24, 74, 255));
    C2D_SceneBegin(botT);
    char status[512];
    const char *st = motor_status();
    snprintf(status, sizeof status, "%s", st ? st : "");
    int y = 24;
    for (char *l = status; *l && y < 214; y += 26) {
      char *fim = strchr(l, '\n');
      if (fim) *fim = '\0';
      texto(24, y, 0.58f, C2D_Color32(255, 255, 255, 255), l);
      if (!fim) break;
      l = fim + 1;
    }
    C3D_FrameEnd(0);
  }
  /* HOME/fechar: aptMainLoop falso. Limpeza unica e so
   * depois o encerramento_limpo no log (se travar na
   * limpeza, a proxima abertura acusa sessao aberta). */
  logJogo("INFO", "saida_loop", "aptMainLoop falso (HOME/fechar)");
  motor_encerrar(); /* guarda moedas/recorde da fase atual */
  encerrar_tudo();
  logJogoEncerrar("home_ou_fechar");
  return 0;
}
