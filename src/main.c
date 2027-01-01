#include "wasm4.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#define HERO_SIZE 8
#define TAPE_SIZE 8
#define MAX_ECHOES 20
#define HUD_HEIGHT 16
#define FPS 60
#define ECHO_HITBOX 6
#define GOAL 1
#define LETTER_DELAY 3
#define FALLING_NOTES 14
#define GOAL_NOTE_DELAY 6
#define ECHO_DELAY (1 * FPS)
#define ECHO_GRACE (1 * FPS)
#define DEATH_PAUSE (1 * FPS)
#define GOAL_EFFECT (2 * FPS)
#define TAPE_LIFE (6 * FPS)
#define HISTORY_SIZE (MAX_ECHOES * ECHO_DELAY)
#define VICTORY_TIME (8 * FPS)

typedef struct {
    int32_t x;
    int32_t y;
} Position;

typedef struct {
    const char* message;
    int32_t y;
    int32_t time;
    int32_t color;
} Line;

typedef enum {
    TITLE,
    INTRO,
    RULES,
    TRANSITION,
    PLAYING,
    DYING,
    GAME_OVER
} State;

const uint8_t note_sprite[8] = { 0xc0,0xde,0xc0,0xde,0xde,0x9c,0x18,0x18 };
const uint8_t tape_sprite[16] = { 0xff,0xff,0x00,0x00,0x2a,0xa8,0x2c,0x38,0x2a,0xa8,0x15,0x54,0x00,0x00,0xff,0xff };
const Line page_1[6] = {
    {"Congratulations!", 24, 0, 0},
    {"You beat the echoes", 40, 90, 0},
    {"But...", 64, VICTORY_TIME, 4},
    {"You don't think", 88, VICTORY_TIME + 90, 4},
    {"it's over", 100, VICTORY_TIME + 135, 4},
    {"do you?", 124, VICTORY_TIME + 210, 4}
};

const Line page_2[6] = {
    {"There is still", 20, 0, 4},
    {"something you", 32, 42, 4},
    {"need to do", 44, 81, 4},
    {"It's not easy", 68, 150, 4},
    {"Few may succeed", 84, 270, 4},
    {"Can you help me?", 108, 420, 4}
};

const Line page_3[8] = {
    {"Good...", 8, 0, 4},
    {"Now, listen to me", 24, 90, 4},
    {"A world of nothing", 44, 240, 4},
    {"lies ahead", 56, 294, 4},
    {"There is only...", 76, 420, 4},
    {"SILENCE", 90, 540, 2},
    {"waiting for you", 104, 630, 4},
    {"Are you ready?", 124, 750, 4},
};

Position hero = {76, 76};
Position tape = {50, 50};
Position history[HISTORY_SIZE];
int32_t frame_counter = 0;
int32_t echo_counter = 0;
State state = TITLE;
int32_t score = 0;
int32_t tape_timer = TAPE_LIFE;
int32_t echo_grace[MAX_ECHOES + 1];
int32_t title_timer = 0;
int32_t high_score = 0;
const int32_t scale[5] = {523, 587, 659, 784, 880};
int32_t note_history[HISTORY_SIZE]; 
uint8_t previous_gamepad = 0;
uint8_t pressed = 0;
int32_t transition_timer = 0;
int32_t transition_page = 0;
int32_t death_timer = 0;
int32_t goal_timer = 0;
const int32_t goal_notes[4] = {523, 659, 784, 1047};

bool is_colliding(Position a, Position b, int32_t size) {
    return (a.x + (size - 1) >= b.x) && (a.y + (size - 1) >= b.y) && (a.x <= b.x + (size - 1)) && (a.y <= b.y + (size - 1));
}

void reset_game() {
    hero.x = 76;
    hero.y = 76;
    tape.x = 50;
    tape.y = 50;
    frame_counter = 0;
    echo_counter = 0;
    score = 0;
    goal_timer = 0;
    tape_timer = TAPE_LIFE;
    state = PLAYING;
}

void draw_text(const char* message, int32_t x, int32_t y) {
    *DRAW_COLORS = 2;
    text(message, x + 1, y);
    *DRAW_COLORS = 3;
    text(message, x - 1, y);
    *DRAW_COLORS = 4;
    text(message, x, y);
}

void draw_dark_text(const char* message, int32_t x, int32_t y) {
    *DRAW_COLORS = 2;
    text(message, x + 1, y + 1);
    *DRAW_COLORS = 4;
    text(message, x, y);
}

void draw_silence(const char* message, int32_t x, int32_t y) {
    int32_t shift = (transition_timer / 4) % 3 - 1;
    *DRAW_COLORS = 3;
    text(message, x + shift, y + 1);
    *DRAW_COLORS = 2;
    text(message, x, y);
}

void draw_number(int32_t number, int32_t x, int32_t y) {
    char number_text[3];
    number_text[0] = (char)((number / 10) + '0');
    number_text[1] = (char)((number % 10) + '0');
    number_text[2] = '\0';
    draw_text(number_text, x, y);
}

void draw_score() {
    *DRAW_COLORS = 4;
    hline(0, HUD_HEIGHT - 1, SCREEN_SIZE);
    rect(0, 13, (uint32_t)((tape_timer * SCREEN_SIZE) / TAPE_LIFE), 2);
    if (goal_timer > 0) {
        if (goal_timer % 20 < 14) {
            draw_text("Goal reached!", 28, 3);
        }
        goal_timer -= 1;
    }
    else {
        draw_text("Score: ", 46, 3);
        draw_number(score, 98, 3);
    }
}

void draw_falling_notes(int32_t timer) {
    for (int32_t i = 0; i < FALLING_NOTES; i++) {
        int32_t x = (i * 105) % (SCREEN_SIZE - HERO_SIZE);
        int32_t speed = 2 + i % 3;
        int32_t y = (i * 79 + timer * speed / 3) % (SCREEN_SIZE + HERO_SIZE) - HERO_SIZE;
        *DRAW_COLORS = (uint16_t)(2 + i % 2);
        blit(note_sprite, x, y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    }
}

void draw_page(const Line* lines, int32_t count) {
    for (int32_t i = 0; i < count && transition_timer >= lines[i].time; i++) {

        int32_t length = (int32_t)strlen(lines[i].message);
        int32_t x = ((SCREEN_SIZE / 2) - 4 * length);
        int32_t elapsed = (transition_timer - lines[i].time);
        int32_t visible =  elapsed / LETTER_DELAY + 1;
        if (lines[i].color == 4 && (elapsed < (length*LETTER_DELAY)) && elapsed % LETTER_DELAY == 0) {
            char letter = lines[i].message[visible - 1];
            if (letter != ' ') 
                tone(330, 1 | (2 << 8), 25, TONE_PULSE1 | TONE_MODE3);
        }
        if (visible > length || lines[i].color == 0) {
            visible = length;
        }
        
        char visible_text[21];
        memcpy(visible_text, lines[i].message, (size_t)visible);
        visible_text[visible] = '\0';
        
        if (lines[i].color == 0) {
            draw_text(visible_text, x, lines[i].y);
        }
        else if (lines[i].color == 2) {
            draw_silence(visible_text, x, lines[i].y);
        }
        else {
            draw_dark_text(visible_text, x, lines[i].y);
        }
    }
}

void next_tape() {
    tape.x = rand() % (SCREEN_SIZE - TAPE_SIZE);
    tape.y = rand() % (SCREEN_SIZE - TAPE_SIZE - HUD_HEIGHT) + HUD_HEIGHT;
    if (echo_counter < MAX_ECHOES) {
            echo_counter += 1;
            echo_grace[echo_counter] = ECHO_GRACE;
    }
    tape_timer = TAPE_LIFE;
}

void start () {
    diskr(&high_score, sizeof(high_score));
    PALETTE[0] = 0x1f171d;
    PALETTE[1] = 0x6a4fe6;
    PALETTE[2] = 0xfc3080;
    PALETTE[3] = 0xe8f0c4;
}

void update_title() {

    draw_text("Beat the", 48, 40);

    *DRAW_COLORS = 2;
    text("Echo", 64, 56);
    *DRAW_COLORS = 3;
    text("Echo", 64, 55);
    *DRAW_COLORS = 4;
    text("Echo", 64, 54);

    int32_t blink = title_timer % 60;
    if (blink < 40)
        draw_text("Press X to Start", 16, 100);

    if (pressed & BUTTON_1) {
        srand((uint32_t)title_timer);
        state = INTRO;
    }

    title_timer += 1;
}

void update_intro() {
    draw_text("Welcome!", 48, 20);
    *DRAW_COLORS = 3;
    blit(note_sprite, 4, 52, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    draw_text("This is you", 20, 52);
    *DRAW_COLORS = 0x0234;
    blit(tape_sprite, 4, 76, TAPE_SIZE, TAPE_SIZE, BLIT_2BPP);
    draw_text("This is a tape", 20, 76);
    *DRAW_COLORS = 2;
    blit(note_sprite, 4, 100, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    draw_text("This is your echo", 20, 100);
    int32_t blink = title_timer % 60;
    if (blink < 40)
        draw_text("Press X", 52, 136);

    title_timer += 1;

    if (pressed & BUTTON_1) {
        state = RULES;
    }
}

void update_rules() {
    draw_text("Grab more than", 24, 24);
    draw_text("15 tapes to win", 20, 36);
    draw_text("Avoid your echoes", 12, 60);
    draw_text("Watch the timer", 20, 84);
    draw_text("Good luck!", 40, 108);
    int32_t blink = title_timer % 60;
    if (blink < 40)
        draw_text("Press X", 52, 136);

    title_timer += 1;

    if (pressed & BUTTON_1) {
        reset_game();
    }
}

void update_transition() {
    int32_t last_time = 0;

    if (transition_page == 1) {
        if (transition_timer < VICTORY_TIME) {
            draw_falling_notes(transition_timer);
            if (transition_timer > 150 && (transition_timer % 60 < 40)) {
                draw_text("Press X", 52, 108);
            }
        }
        draw_page(page_1, 6);
        last_time = VICTORY_TIME + 231;
    }

    if (transition_page == 2) {
        draw_page(page_2, 6);
        last_time = 510;
    }

    if (transition_page == 3) {
        draw_page(page_3, 8);
        last_time = 840;
    }

    if(pressed & BUTTON_1) {
        if (transition_page == 1 && transition_timer < VICTORY_TIME) {
            transition_timer = VICTORY_TIME;
        }
        else if (transition_timer < last_time) {
            transition_timer = last_time;
        }
        else if (transition_page < 3) {
            transition_page += 1;
            transition_timer = 0;
        }
        else {
            state = TITLE;
        }
    }

    if (transition_page == 1 && transition_timer == (VICTORY_TIME + 330)) {
        transition_page += 1;
        transition_timer = 0;
    }

    int32_t blink = (transition_timer - last_time) % 60;

    if (transition_page > 1 && transition_timer >= last_time && blink < 40) {
        draw_dark_text("Press X", 52, 144);
    }
    
    transition_timer += 1;
}

void update_game_over() {

    draw_text("Game Over!", 40, 56);
    draw_text("Score: ", 46, 3);
    draw_number(score, 98, 3);
    draw_text("High Score: ", 26, 76);
    draw_number(high_score, 118, 76);

    int32_t blink = title_timer % 60;
    if (blink < 40)
        draw_text("Press X to Restart", 8, 136);

    title_timer += 1;

    if (pressed & BUTTON_1) {
        reset_game();
    }
}

void update_playing() {

    int32_t slot = frame_counter % HISTORY_SIZE;

    uint8_t gamepad = *GAMEPAD1;

    if (gamepad & BUTTON_LEFT) {
        hero.x -= 1;
    }

    if (gamepad & BUTTON_RIGHT) {
        hero.x += 1;
    }

    if (gamepad & BUTTON_UP) {
        hero.y -= 1;
    }

    if (gamepad & BUTTON_DOWN) {
        hero.y += 1;
    }

    if ((hero.x) > SCREEN_SIZE - HERO_SIZE)
        hero.x = SCREEN_SIZE - HERO_SIZE;
    if ((hero.x) < 0)
        hero.x = 0;
    if ((hero.y) > SCREEN_SIZE - HERO_SIZE)
        hero.y = SCREEN_SIZE - HERO_SIZE;
    if ((hero.y) < HUD_HEIGHT)
        hero.y = HUD_HEIGHT;

    tape_timer -= 1;
    int32_t played = 0;

    if (is_colliding(hero, tape, HERO_SIZE)) {
        played = scale[score % 5];
        tone((uint32_t)played, 5 | (20 << 8), 40, TONE_PULSE1 | TONE_MODE3);
        score += 1;
        if (score == (GOAL + 1)) {
            goal_timer = GOAL_EFFECT;
        }
        next_tape();
    }
    else if (tape_timer <= 0) {
        tone(440 | (110 << 16), 5 | (30 << 8), 80, TONE_TRIANGLE);
        next_tape();
    }

    int32_t goal_elapsed = GOAL_EFFECT - goal_timer;

    if (goal_timer > 0 && goal_elapsed % GOAL_NOTE_DELAY == 0 && (goal_elapsed / GOAL_NOTE_DELAY) < 4) {
        tone((uint32_t)goal_notes[goal_elapsed / GOAL_NOTE_DELAY], 5 | (20 << 8), 40, TONE_PULSE1 | TONE_MODE3);
    }
    
    for (int32_t i = 1; i <= echo_counter; i++) {
            int32_t past_frame = (frame_counter - i*ECHO_DELAY);
            if (past_frame >= 0) {
                *DRAW_COLORS = 2;
                int32_t echo_slot = past_frame % HISTORY_SIZE;
                if (note_history[echo_slot] > 0 && i <= 3)
                    tone((uint32_t)note_history[echo_slot], 5 | (20 << 8), (uint32_t)(32 - i*8), TONE_PULSE2 | TONE_MODE3);
                int32_t blink = echo_grace[i] % 10;
                if (blink < 5)
                    blit(note_sprite, history[echo_slot].x, history[echo_slot].y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
                if (echo_grace[i] > 0) {
                    echo_grace[i] -= 1; 
                } 
                else if (is_colliding(hero, history[echo_slot], ECHO_HITBOX)) {
                    state = DYING;
                    death_timer = 0;
                    *SYSTEM_FLAGS = SYSTEM_PRESERVE_FRAMEBUFFER;
                    tone(400 | (80 << 16), 10 | (50 << 8), 50, TONE_PULSE2 | TONE_MODE3);
                    if (score > high_score) {
                        high_score = score;
                        diskw(&high_score, sizeof(high_score));
                    }
                }
            }
    }

    history[slot] = hero;
    note_history[slot] = played; 

    frame_counter += 1;

    *DRAW_COLORS = 3;
    blit(note_sprite, hero.x, hero.y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    *DRAW_COLORS = 0x0234;
    blit(tape_sprite, tape.x, tape.y, TAPE_SIZE, TAPE_SIZE, BLIT_2BPP);

    draw_score();
}

void update_dying() {
    if (death_timer % 10 < 5) {
        *DRAW_COLORS = 4;
        blit(note_sprite, hero.x, hero.y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    } 
    else {
        *DRAW_COLORS = 3;
        blit(note_sprite, hero.x, hero.y, HERO_SIZE, HERO_SIZE, BLIT_1BPP);
    }

    death_timer += 1;

    if (death_timer >= DEATH_PAUSE) {
        *SYSTEM_FLAGS = 0;
        if (score > GOAL) {
            state = TRANSITION;
            transition_page = 1;
            transition_timer = 0;
        }
        else {
            state = GAME_OVER;
        }
    }
}

void update () {
    uint8_t gamepad = *GAMEPAD1;
    pressed = gamepad & ~previous_gamepad;
    previous_gamepad = gamepad;

    if ((pressed & BUTTON_1) && state != PLAYING && state != TRANSITION && state != DYING) {
        tone(784, 2 | (10 << 8), 40, TONE_PULSE1 | TONE_MODE3);
    }

    switch (state) {
        case TITLE:
            update_title();
            break;
        case INTRO:
            update_intro();
            break;
        case RULES:
            update_rules();
            break;
        case TRANSITION:
            update_transition();
            break;
        case PLAYING:
            update_playing();
            break;
        case DYING:
            update_dying();
            break;
        case GAME_OVER:
            update_game_over();
            break;
    }

}
