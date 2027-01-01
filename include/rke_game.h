#ifndef RKE_GAME_H
#define RKE_GAME_H

#include <stdint.h>

/* Camera positions and step are in the caller's coordinates: characters
 * for MAP, or mosaic dots for the software renderer. */
typedef struct {
    uint16_t x, y;
    uint16_t max_x, max_y;
} RkeCamera;

void rke_camera_follow(RkeCamera *camera, uint16_t x, uint16_t y, uint8_t step);

typedef struct {
    const uint8_t *cells;
    uint8_t width, height;
    uint16_t x, y;           /* Positive scroll offsets, in mosaic dots. */
} RkeLayer;

/* Draw one repeating 2x2 mosaic layer. A zero pixel lets the lower layer
 * show through when overlay is set. Destination cells are mosaic masks,
 * such as the buffer returned by rke_ginit(RKE_ROMFONT). */
void rke_layer_draw(uint8_t *dest, uint8_t stride, uint8_t width, uint8_t height,
    const RkeLayer *layer, uint8_t overlay);

#define RKE_PAGER_SIZE 512
#define RKE_PAGER_EOF 256
#define RKE_PAGER_ERROR 65535u
typedef struct {
    const char *path;
    uint16_t start, length;
    uint8_t valid;
    uint8_t data[RKE_PAGER_SIZE];
} RkePager;

void rke_pager_open(RkePager *pager, const char *path);
uint16_t rke_pager_byte(RkePager *pager, uint16_t offset);

#endif
