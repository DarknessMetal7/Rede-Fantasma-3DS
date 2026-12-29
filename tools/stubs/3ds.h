/* Stub libctru SO p/ gcc -fsyntax-only no PC (sem
 * devkitARM local). Nao substitui o build do CI nem o
 * teste no 3DS real. So declara o que main.c e
 * log_jogo.c usam. */
#ifndef STUB_3DS_H
#define STUB_3DS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;
typedef int32_t Result;
#define R_SUCCEEDED(r) ((r) >= 0)
enum { GFX_TOP, GFX_BOTTOM, GFX_LEFT, GFX_RIGHT };
enum { KEY_A = 1 << 0, KEY_B = 1 << 1, KEY_SELECT = 1 << 2,
       KEY_START = 1 << 3, KEY_RIGHT = 1 << 4, KEY_LEFT = 1 << 5,
       KEY_UP = 1 << 6, KEY_DOWN = 1 << 7, KEY_R = 1 << 8,
       KEY_L = 1 << 9, KEY_X = 1 << 10, KEY_Y = 1 << 11,
       KEY_TOUCH = 1 << 20 };
typedef struct { s16 dx, dy; } circlePosition;
static inline void gfxInitDefault(void) {}
static inline void gfxExit(void) {}
static inline void gfxSet3D(bool ligado) { (void)ligado; }
static inline bool aptMainLoop(void) { return false; }
static inline void hidScanInput(void) {}
static inline u32 hidKeysHeld(void) { return 0; }
static inline u32 hidKeysDown(void) { return 0; }
static inline void hidCircleRead(circlePosition *p) { p->dx = p->dy = 0; }
static inline void *linearAlloc(size_t n) { (void)n; return 0; }
static inline void linearFree(void *p) { (void)p; }
static inline size_t linearSpaceFree(void) { return 0; }
static inline void DSP_FlushDataCache(const void *a, u32 b) {
  (void)a; (void)b;
}
enum { NDSP_OUTPUT_STEREO, NDSP_INTERP_LINEAR,
       NDSP_FORMAT_MONO_PCM16 };
typedef struct {
  const void *data_vaddr;
  u32 nsamples;
  bool looping;
} ndspWaveBuf;
static inline Result ndspInit(void) { return 0; }
static inline void ndspExit(void) {}
static inline void ndspSetOutputMode(int a) { (void)a; }
static inline void ndspChnReset(int a) { (void)a; }
static inline void ndspChnSetInterp(int a, int b) { (void)a; (void)b; }
static inline void ndspChnSetRate(int a, float b) { (void)a; (void)b; }
static inline void ndspChnSetFormat(int a, int b) { (void)a; (void)b; }
static inline void ndspChnSetMix(int a, const float *b) {
  (void)a; (void)b;
}
static inline void ndspChnSetPaused(int a, bool b) { (void)a; (void)b; }
static inline void ndspChnWaveBufClear(int a) { (void)a; }
static inline void ndspChnWaveBufAdd(int a, ndspWaveBuf *b) {
  (void)a; (void)b;
}
static inline Result cfguInit(void) { return 0; }
static inline void cfguExit(void) {}
static inline Result CFGU_GetSystemModel(u8 *modelo) {
  *modelo = 0; return 0;
}
static inline bool envIsHomebrew(void) { return false; }
enum { MEMREGION_APPLICATION };
static inline u32 osGetMemRegionSize(int regiao) {
  (void)regiao; return 0;
}
#endif
