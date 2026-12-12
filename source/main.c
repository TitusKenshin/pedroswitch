#include <stdlib.h>
#include <time.h>
#include <switch.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#define NUM_SPRITES 1024
#define LOGICAL_W   640
#define LOGICAL_H   480
#define SPRITE_SIZE 32

typedef struct {
    int x, y;   // 8-bit fixed-point coordinates
    int dx, dy; // 8-bit fixed-point velocity
    int image;  // quadrant index (0-3)
} Sprite;

static Sprite sprites[NUM_SPRITES];

int main(int argc, char **argv) {
    if (R_FAILED(romfsInit())) {
        return 1;
    }

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        romfsExit();
        return 1;
    }

    if ((IMG_Init(IMG_INIT_JPG) & IMG_INIT_JPG) == 0) {
        SDL_Quit();
        romfsExit();
        return 1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    SDL_Window *window = SDL_CreateWindow(
        "pedroswitch",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280,
        720,
        0
    );
    if (!window) {
        IMG_Quit();
        SDL_Quit();
        romfsExit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!renderer) {
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        romfsExit();
        return 1;
    }

    // Stretch the original 640x480 canvas to fill the 1280x720 16:9 screen
    SDL_RenderSetScale(renderer, 1280.0f / LOGICAL_W, 720.0f / LOGICAL_H);

    SDL_Texture *tex = IMG_LoadTexture(renderer, "romfs:/sanchez.jpg");
    if (!tex) {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        SDL_Quit();
        romfsExit();
        return 1;
    }

    // Slice sanchez.jpg into a 2x2 grid to match pedrowii's leftover ballsprites UVs
    int texW = 0, texH = 0;
    SDL_QueryTexture(tex, NULL, NULL, &texW, &texH);
    int halfW = texW / 2;
    int halfH = texH / 2;

    SDL_Rect srcRects[4] = {
        { 0,     0,     halfW,        halfH        }, // top-left
        { halfW, 0,     texW - halfW, halfH        }, // top-right
        { 0,     halfH, halfW,        texH - halfH }, // bottom-left
        { halfW, halfH, texW - halfW, texH - halfH }  // bottom-right
    };

    srand((unsigned int)time(NULL));

    for (int i = 0; i < NUM_SPRITES; i++) {
        sprites[i].x = (rand() % (LOGICAL_W - SPRITE_SIZE)) << 8;
        sprites[i].y = (rand() % (LOGICAL_H - SPRITE_SIZE)) << 8;
        sprites[i].dx = (rand() & 0xFF) + 0x100;
        sprites[i].dy = (rand() & 0xFF) + 0x100;
        sprites[i].image = rand() & 3;

        if (rand() & 1) sprites[i].dx = -sprites[i].dx;
        if (rand() & 1) sprites[i].dy = -sprites[i].dy;
    }

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);
        if (kDown & HidNpadButton_Plus) {
            break;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        for (int i = 0; i < NUM_SPRITES; i++) {
            sprites[i].x += sprites[i].dx;
            sprites[i].y += sprites[i].dy;

            if (sprites[i].x < (1 << 8) || sprites[i].x > ((LOGICAL_W - SPRITE_SIZE) << 8)) {
                sprites[i].dx = -sprites[i].dx;
            }
            if (sprites[i].y < (1 << 8) || sprites[i].y > ((LOGICAL_H - SPRITE_SIZE) << 8)) {
                sprites[i].dy = -sprites[i].dy;
            }

            SDL_Rect dst = {
                sprites[i].x >> 8,
                sprites[i].y >> 8,
                SPRITE_SIZE,
                SPRITE_SIZE
            };
            SDL_RenderCopy(renderer, tex, &srcRects[sprites[i].image], &dst);
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    romfsExit();

    return 0;
}