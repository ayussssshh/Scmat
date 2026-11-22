#pragma once

#include "pixel.h"


typedef struct{
    Pixel *pixels;
    int width, height, pitch;
    /* TODO(rasterizer): add `float *depth` here (width*height floats).
       Allocate in fb_create, free in fb_destroy, reset in fb_clear.
       Update Convention.MD at the same time. */
} Framebuffer;

Framebuffer *fb_create(int width, int height);
void fb_clear(Framebuffer *framebuffer, Pixel bg_color);
void fb_destroy(Framebuffer *framebuffer);
void fb_put_pixel(Framebuffer *framebuffer, int x, int y, Pixel pixel);
