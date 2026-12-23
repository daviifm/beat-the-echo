#include "wasm4.h"
#include <stdlib.h>
#define HERO_SIZE 8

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

int32_t hero_x = 76;
int32_t hero_y = 76;
int32_t coin_x = 50;
int32_t coin_y = 50;

void update () {
    
    uint8_t gamepad = *GAMEPAD1;
    if (gamepad & BUTTON_LEFT) {
        hero_x -= 1;
    }

    if (gamepad & BUTTON_RIGHT) {
        hero_x += 1;
    }

    if (gamepad & BUTTON_UP) {
        hero_y -= 1;
    }

    if (gamepad & BUTTON_DOWN) {
        hero_y += 1;
    }

    if ((hero_x) > SCREEN_SIZE - HERO_SIZE)
        hero_x = SCREEN_SIZE - HERO_SIZE;
    if ((hero_x) < 0)
        hero_x = 0;
    if ((hero_y) > SCREEN_SIZE - HERO_SIZE)
        hero_y = SCREEN_SIZE - HERO_SIZE;
    if ((hero_y) < 0)
        hero_y = 0;

    if ((hero_x + (HERO_SIZE - 1) >= coin_x) && (hero_y + (HERO_SIZE - 1) >= coin_y) && (hero_x <= coin_x + (HERO_SIZE - 1)) && (hero_y <= coin_y + (HERO_SIZE - 1))) {
        coin_x = rand() % (SCREEN_SIZE - HERO_SIZE);
        coin_y = rand() % (SCREEN_SIZE - HERO_SIZE);
    }

    blit(smiley, hero_x, hero_y, 8, 8, BLIT_1BPP);
    oval(coin_x, coin_y, 8, 8);
}
