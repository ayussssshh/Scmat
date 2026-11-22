#include "framebuffer.h"
#include "log.h"
#include "pixel.h"

#include <stddef.h>
#include <stdlib.h>

Framebuffer *fb_create(int width, int height) {

  if (width <= 0 || height <= 0) {
    LOG_ERROR("fb_create: invalid size %dx%d", width, height);
    return NULL;
  }

  Pixel *pixels = malloc((size_t)width * (size_t)height * sizeof(Pixel));

  if (!pixels) {
    LOG_ERROR("fb_create: pixel memory allocation failed");
    return NULL;
  }

  Framebuffer *framebuffer = malloc(sizeof(Framebuffer));

  if (!framebuffer) {
    LOG_ERROR("fb_create: struct framebuffer memory allocation failed");
    free(pixels);
    return NULL;
  }

  framebuffer->height = height;
  framebuffer->width = width;
  framebuffer->pitch = width * (int)sizeof(Pixel);
  framebuffer->pixels = pixels;

  fb_clear(framebuffer, PIXEL_BLACK);

  return framebuffer;
}

void fb_clear(Framebuffer *framebuffer, Pixel bg_color) {
  for (size_t i = 0;
       i < (size_t)framebuffer->width * (size_t)framebuffer->height; i++) {
    framebuffer->pixels[i] = bg_color;
  }
}

void fb_destroy(Framebuffer *framebuffer) {
  if (!framebuffer) {
    return;
  }
  free(framebuffer->pixels);
  free(framebuffer);
}

void fb_put_pixel(Framebuffer *framebuffer, int x, int y, Pixel pixel) {

  if (x < 0 || x >= framebuffer->width || y < 0 || y >= framebuffer->height) {
    return;
  }

  size_t index = (y * framebuffer->width) + x;

  framebuffer->pixels[index] = pixel;
}