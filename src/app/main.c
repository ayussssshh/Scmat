#include <stdio.h>

#include "graphic/pixel.h"
#include "graphic/window.h"
#include "graphic/framebuffer.h"

#define FB_W 800
#define FB_H 600

int main(void)
{
    Window *win = window_create("scmat", FB_W, FB_H);
    if (!win) return 1;

    Framebuffer *fb = fb_create(FB_W, FB_H);
    if (!fb) {
        window_destroy(win);
        return 1;
    }

    fb_clear(fb, PIXEL_BLACK);

    /* Test 1: diagonal line, deliberately runs past the bottom edge (600). */
    for (int i = 0; i < 1000; i++)
        fb_put_pixel(fb, i, i, pixel_rgb(255, 255, 255));

    /* Test 2: negative and too-large coordinates must be ignored, no crash. */
    fb_put_pixel(fb, -5, 10, pixel_rgb(255, 0, 0));
    fb_put_pixel(fb, 10, -5, pixel_rgb(255, 0, 0));
    fb_put_pixel(fb, FB_W, 10, pixel_rgb(255, 0, 0));
    fb_put_pixel(fb, 10, FB_H, pixel_rgb(255, 0, 0));

    /* Test 3: the four corners, the exact edge cases for the bounds check. */
    fb_put_pixel(fb, 0, 0, pixel_rgb(0, 255, 0));
    fb_put_pixel(fb, FB_W - 1, 0, pixel_rgb(0, 255, 0));
    fb_put_pixel(fb, 0, FB_H - 1, pixel_rgb(0, 255, 0));
    fb_put_pixel(fb, FB_W - 1, FB_H - 1, pixel_rgb(0, 255, 0));

    while (window_poll_events(win)) {
        if (!window_present(win, fb->pixels, fb->width, fb->height, fb->pitch))
            break;
    }

    fb_destroy(fb);
    window_destroy(win);
    return 0;
}