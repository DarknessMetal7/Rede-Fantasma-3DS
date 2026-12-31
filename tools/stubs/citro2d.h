/* Stub citro2d SO p/ gcc -fsyntax-only (ver 3ds.h). */
#ifndef STUB_CITRO2D_H
#define STUB_CITRO2D_H
#include "3ds.h"
#include "citro3d.h"
#define C2D_DEFAULT_MAX_OBJECTS 4096
#define C2D_WithColor 1
typedef struct {
  C3D_Tex *tex;
  const Tex3DS_SubTexture *subtex;
} C2D_Image;
typedef struct C2D_SpriteSheet_s *C2D_SpriteSheet;
typedef struct C2D_TextBuf_s *C2D_TextBuf;
typedef struct { void *buf; } C2D_Text;
static inline u32 C2D_Color32(u8 r, u8 g, u8 b, u8 a) {
  return ((u32)a << 24) | ((u32)b << 16) | ((u32)g << 8) | r;
}
static inline bool C2D_Init(u32 a) { (void)a; return true; }
static inline void C2D_Fini(void) {}
static inline void C2D_Prepare(void) {}
static inline C3D_RenderTarget *C2D_CreateScreenTarget(int tela,
                                                       int lado) {
  (void)tela; (void)lado; return 0;
}
static inline void C2D_TargetClear(C3D_RenderTarget *a, u32 cor) {
  (void)a; (void)cor;
}
static inline void C2D_SceneBegin(C3D_RenderTarget *a) { (void)a; }
static inline bool C2D_DrawImageAt(C2D_Image img, float x, float y,
                                   float z, const void *tint,
                                   float sx, float sy) {
  (void)img; (void)x; (void)y; (void)z; (void)tint;
  (void)sx; (void)sy; return true;
}
static inline C2D_SpriteSheet C2D_SpriteSheetLoadFromMem(
    const void *mem, size_t size) {
  (void)mem; (void)size; return 0;
}
static inline void C2D_SpriteSheetFree(C2D_SpriteSheet sheet) {
  (void)sheet;
}
static inline C2D_Image C2D_SpriteSheetGetImage(
    C2D_SpriteSheet sheet, size_t index) {
  C2D_Image img = {0, 0};
  (void)sheet; (void)index; return img;
}
static inline bool C2D_DrawRectSolid(float x, float y, float z,
                                     float w, float h, u32 cor) {
  (void)x; (void)y; (void)z; (void)w; (void)h; (void)cor;
  return true;
}
static inline C2D_TextBuf C2D_TextBufNew(size_t max) {
  (void)max; return 0;
}
static inline void C2D_TextBufDelete(C2D_TextBuf buf) { (void)buf; }
static inline void C2D_TextBufClear(C2D_TextBuf buf) { (void)buf; }
static inline size_t C2D_TextParse(C2D_Text *texto, C2D_TextBuf buf,
                                   const char *str) {
  (void)texto; (void)buf; (void)str; return 0;
}
static inline void C2D_TextOptimize(C2D_Text *texto) { (void)texto; }
static inline void C2D_TextGetDimensions(const C2D_Text *texto,
    float scaleX, float scaleY, float *outWidth, float *outHeight) {
  (void)texto; (void)scaleX; (void)scaleY;
  if (outWidth) *outWidth = 0.0f;
  if (outHeight) *outHeight = 0.0f;
}
static inline void C2D_DrawText(const C2D_Text *texto, u32 flags,
                                float x, float y, float z,
                                float sx, float sy, ...) {
  (void)texto; (void)flags; (void)x; (void)y; (void)z;
  (void)sx; (void)sy;
}
#endif
