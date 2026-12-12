#include "gb.h"
#include "interrupts.h"
#include <stdio.h>
#include <SDL2/SDL.h>

//#include "instructions.h"
//#include "memory.h"
#define FRAMERATE 59.722
#define WINDOW_SIZE_MULTIPLIER 6

extern uint8_t oam, data, h, v;

int main(int argc, char *argv[]) {

    GB gb;

    if (argc != 2) {
        fprintf(stderr, "Use ./test ROM_Name\n");
        return 1;
    }

    init_mem(&gb.mem);
    if (load_rom(&gb.cart, argv[1])) return 0;
    init_cpu(&gb.cpu);
    init_timer(&gb.timer);
    init_ppu(&gb.ppu);
    gb.joypad_reg = 0xFF;
    for (int m=0; m<8; ++m) {
        gb.keys[m] = 0;
    }


    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "Error initializing SDL\n");
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Beni Boy", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH*WINDOW_SIZE_MULTIPLIER, HEIGHT*WINDOW_SIZE_MULTIPLIER, 0);
    if (!window) {
        fprintf(stderr, "Error creating a window\n");
        return 1;
    }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, 0);
    SDL_Texture *framebuffer = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    int timerFps;
    SDL_Event e;

    int frames = 240;
    uint8_t new_key_pressed;
    //int cycles = 10000;

    FILE *f;
    uint8_t byte;

    char tmp;
    uint32_t cycle_count = 0;
    while (frames) {

        timerFps = SDL_GetTicks();

        oam=0; data=0; h=0; v=0;

        for (size_t c=0; c<70224; ++c) {
            update_timer(&gb);
            execute_cpu_cycle(&gb);
            tick_ppu(&gb);
        }

        //printf("FRAME\n");
        //printf("%d %d - OAM: %ld  DATA: %ld  H: %ld  V: %ld  \n", gb.ppu.state, gb.ppu.ly, oam, data, h, v);
        //printf("%d %d", gb.ppu.state, gb.ppu.ly);

        SDL_UpdateTexture(framebuffer , NULL, gb.ppu.lcd, WIDTH * sizeof (uint32_t));
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, framebuffer , NULL, NULL);
        SDL_RenderPresent(renderer);

        new_key_pressed = 0;
        //Handle events on queue
        while( SDL_PollEvent( &e ) != 0 ) {
            //User requests quit
            if ( e.type == SDL_QUIT ) {
                frames = 0;
            }

            //User presses a key
            else if( e.type == SDL_KEYDOWN ) {
                //Select surfaces based on key press
                switch( e.key.keysym.sym ) {
                    case SDLK_UP:
                        if (!gb.keys[UP]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[UP] = 1;
                    break;

                    case SDLK_DOWN:
                        if (!gb.keys[DOWN]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[DOWN] = 1;
                    break;

                    case SDLK_LEFT:
                        if (!gb.keys[LEFT]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[LEFT] = 1;
                    break;

                    case SDLK_RIGHT:
                        if (!gb.keys[RIGHT]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[RIGHT] = 1;
                    break;

                    case SDLK_a:
                        if (!gb.keys[A]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[A] = 1;
                    break;

                    case SDLK_d:
                        if (!gb.keys[B]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[B] = 1;
                    break;

                    case SDLK_q:
                        if (!gb.keys[START]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[START] = 1;
                    break;

                    case SDLK_e:
                        if (!gb.keys[SELECT]) {
                            new_key_pressed = 1;
                        }
                        gb.keys[SELECT] = 1;
                    break;

                    /*case SDLK_p:
                        
                        f = fopen("Games/hack.sav", "rb");
                        if (!f) {
                            printf("NULL\n");
                        } else {
                            for (int i=0; i<32768; ++i) {
                                fread(&byte, 1, 1, f);
                                gb.cart.external_ram[i] = byte;
                                printf("%02X %02X\n", byte, gb.cart.external_ram[i]);
                            }
                            printf("MEM MODIFIED\n");
                            fclose(f);
                        }
                        

                    break;*/
                }

            } else if (e.type == SDL_KEYUP) {

                switch( e.key.keysym.sym ) {
                    case SDLK_UP:
                        gb.keys[UP] = 0;
                    break;

                    case SDLK_DOWN:
                        gb.keys[DOWN] = 0;
                    break;

                    case SDLK_LEFT:
                        gb.keys[LEFT] = 0;
                    break;

                    case SDLK_RIGHT:
                        gb.keys[RIGHT] = 0;
                    break;

                    case SDLK_a:
                        gb.keys[A] = 0;
                    break;

                    case SDLK_d:
                        gb.keys[B] = 0;
                    break;

                    case SDLK_q:
                        gb.keys[START] = 0;
                    break;

                    case SDLK_e:
                        gb.keys[SELECT] = 0;
                    break;
                }

            }
        }

        if (new_key_pressed) {
            joypad_interrupt(&gb);
            //printf("EEE\n");
        }


        timerFps = SDL_GetTicks() - timerFps;
        if(timerFps < 1000.0/FRAMERATE) {
            SDL_Delay((1000.0/FRAMERATE) - timerFps); //delay the frame to be in time
        }
        

    }

    SDL_DestroyTexture(framebuffer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    free_mem(&gb.mem);
    free_ppu(&gb.ppu);
    free_cartridge(&gb.cart);

    SDL_Quit();

    return 0;
}
