#include "wasm4.h"
#include <stdlib.h>
#define HERO_SIZE 8
#define COIN_SIZE 8
#define MAX_ECHOES 20
#define ECHO_DELAY 60
#define HISTORY_SIZE (MAX_ECHOES * ECHO_DELAY)

typedef struct {
    int32_t x;
    int32_t y;
} Position;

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
Position history[HISTORY_SIZE];
int32_t frame_counter = 0;
int32_t echo_counter = 0;

void update () {

    int32_t slot = frame_counter % HISTORY_SIZE;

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
        if (echo_counter < MAX_ECHOES)
            echo_counter += 1;
    }
    
    for (int32_t i = 1; i <= echo_counter; i++) {
            int32_t past_frame = (frame_counter - i*ECHO_DELAY);
            if (past_frame >= 0) {
                *DRAW_COLORS = 4;
                int32_t echo_slot = past_frame % HISTORY_SIZE;
                blit(smiley, history[echo_slot].x, history[echo_slot].y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
            }
    }

    history[slot].x = hero_x;
    history[slot].y = hero_y;

    frame_counter += 1;

    *DRAW_COLORS = 2;
    blit(smiley, hero_x, hero_y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    *DRAW_COLORS = 3;
    oval(coin_x, coin_y, COIN_SIZE, COIN_SIZE);
}
