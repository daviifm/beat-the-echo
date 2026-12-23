#include "wasm4.h"

const uint8_t smiley[] = {
    0b11000011,
    0b10000001,
    0b00100100,
    0b00100100,
    0b00000000,
    0b00100100,
    0b10011001,
    0b11000011,
};

int32_t x_pos = 76;
int32_t y_pos = 76;

void update () {
    
    uint8_t gamepad = *GAMEPAD1;
    if (gamepad & BUTTON_LEFT) {
        x_pos -= 1;
    }

    if (gamepad & BUTTON_RIGHT) {
        x_pos += 1;
    }

    if (gamepad & BUTTON_UP) {
        y_pos -= 1;
    }

    if (gamepad & BUTTON_DOWN) {
        y_pos += 1;
    }

    if ((x_pos) > SCREEN_SIZE - HERO_SIZE)
        x_pos = SCREEN_SIZE - HERO_SIZE;
    if ((x_pos) < 0)
        x_pos = 0;
    if ((y_pos) > SCREEN_SIZE - HERO_SIZE)
        y_pos = SCREEN_SIZE - HERO_SIZE;
    if ((y_pos) < 0)
        y_pos = 0;

    blit(smiley, x_pos, y_pos, 8, 8, BLIT_1BPP);
}
