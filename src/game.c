#include "rke.h"
#include "rke_game.h"

static uint16_t approach(uint16_t now, uint16_t target, uint8_t step)
{
    if (target > now && target - now > step) return now + step;
    if (now > target && now - target > step) return now - step;
    return target;
}

void rke_camera_follow(RkeCamera *camera, uint16_t x, uint16_t y, uint8_t step)
{
    if (x > camera->max_x) x = camera->max_x;
    if (y > camera->max_y) y = camera->max_y;
    camera->x = approach(camera->x, x, step);
    camera->y = approach(camera->y, y, step);
}

void rke_layer_draw(uint8_t *dest, uint8_t stride, uint8_t width, uint8_t height,
    const RkeLayer *layer, uint8_t overlay)
{
    uint8_t first_x, source_y, row, col, x, next_x, next_y, mask;
    uint8_t half_x = layer->x & 1, half_y = layer->y & 1;
    const uint8_t *top, *bottom;
    if (!layer->width || !layer->height || width > stride) return;
    first_x = (layer->x >> 1) % layer->width;
    source_y = (layer->y >> 1) % layer->height;
    for (row = 0; row < height; row++) {
        next_y = source_y + 1;
        if (next_y == layer->height) next_y = 0;
        top = layer->cells + (uint16_t)source_y * layer->width;
        bottom = layer->cells + (uint16_t)next_y * layer->width;
        x = first_x;
        for (col = 0; col < width; col++) {
            next_x = x + 1;
            if (next_x == layer->width) next_x = 0;
            mask = top[x] & 15;
            if (half_y) mask = ((mask & 12) >> 2) | ((bottom[x] & 3) << 2);
            if (half_x) {
                uint8_t right = top[next_x] & 15;
                if (half_y) right = ((right & 12) >> 2) | ((bottom[next_x] & 3) << 2);
                mask = ((mask & 10) >> 1) | ((right & 5) << 1);
            }
            dest[col] = overlay ? (dest[col] | mask) : mask;
            x = next_x;
        }
        dest += stride;
        source_y = next_y;
        rke_poll();
    }
}

void rke_pager_open(RkePager *pager, const char *path)
{
    pager->path = path;
    pager->valid = 0;
}

uint16_t rke_pager_byte(RkePager *pager, uint16_t offset)
{
    uint16_t base = offset & 0xfe00;
    uint16_t in_page = offset & 0x01ff;
    if (!pager->valid || base != pager->start) {
        pager->valid = 0;
        rke_fpos(base);
        uint16_t size = rke_fread(pager->path, pager->data, RKE_PAGER_SIZE);
        if (size > RKE_PAGER_SIZE) return RKE_PAGER_ERROR;
        pager->start = base;
        pager->length = size;
        pager->valid = 1;
    }
    return in_page < pager->length ? pager->data[in_page] : RKE_PAGER_EOF;
}
