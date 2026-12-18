/* 2D sprite draw configuration default initializer. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/sprite_config.h"

EnbSpriteDrawConfig *EnbSpriteDrawConfig_Init(EnbSpriteDrawConfig *config) {
    config->vtable_address = kEnbSpriteDrawConfig_Vtable;
    config->texture_slot = -1;
    config->clut_slot = -1;
    config->material_slot = -1;
    config->draw_priority = 0;
    config->color_red = 0x80;
    config->color_green = 0x80;
    config->color_blue = 0x80;
    config->color_alpha = 0x80;
    return config;
}
