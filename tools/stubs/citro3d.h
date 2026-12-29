/* Stub citro3d SO p/ gcc -fsyntax-only (ver 3ds.h). */
#ifndef STUB_CITRO3D_H
#define STUB_CITRO3D_H
#include "3ds.h"
#define C3D_DEFAULT_CMDBUF_SIZE 0x40000
#define C3D_FRAME_SYNCDRAW 1
enum { GPU_NEAREST, GPU_LINEAR, GPU_RGBA8 };
typedef struct C3D_RenderTarget C3D_RenderTarget;
typedef struct { void *data; } C3D_Tex;
typedef struct {
  u16 width, height;
  float left, top, right, bottom;
} Tex3DS_SubTexture;
static inline bool C3D_Init(u32 a) { (void)a; return true; }
static inline void C3D_Fini(void) {}
static inline void C3D_FrameBegin(u8 a) { (void)a; }
static inline void C3D_FrameEnd(u8 a) { (void)a; }
static inline void C3D_FrameSync(void) {}
static inline void C3D_RenderTargetDelete(C3D_RenderTarget *a) {
  (void)a;
}
static inline bool C3D_TexInit(C3D_Tex *tex, u16 w, u16 h, int fmt) {
  (void)tex; (void)w; (void)h; (void)fmt; return true;
}
static inline void C3D_TexDelete(C3D_Tex *tex) { (void)tex; }
static inline void C3D_TexFlush(C3D_Tex *tex) { (void)tex; }
static inline void C3D_TexSetFilter(C3D_Tex *tex, int mag, int min) {
  (void)tex; (void)mag; (void)min;
}
#endif
