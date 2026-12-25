#ifndef RENDER
#define RENDER

#include <stdint.h>
#include "game_types.h"

extern void overlay_message_ultimate(uint32_t *dest, const uint32_t *src, const uint32_t text_w, const uint32_t text_h, const int32_t displacement_x, const int32_t displacement_y);
extern void draw_message(message *message, const int32_t displacement_x, const int32_t displacement_y, const uint32_t scale);
extern void render(const struct app_state *state);
extern message create_message(uint32_t *msg_buf, uint8_t *msg_content);

#endif