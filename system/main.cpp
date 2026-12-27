#include "chip8.hpp"
#include <SDL2/SDL.h>
#include <unordered_map>
#include <iostream>
#include <chrono>

int main(int argc, char* argv[]){
    Chip8 chip8;
    chip8.initialize();

    if(!chip8.loadROM("roms/spacejam.ch8")){
        std::cout << "Failed to load ROM!" << std::endl;
        return 1;
    }

    if(SDL_Init(SDL_INIT_VIDEO) < 0){
        std::cerr << "SDL initializaion failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640,
        320,
        SDL_WINDOW_SHOWN
    );

    if(window == nullptr){
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, 
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if(renderer == nullptr){
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_RenderSetLogicalSize(renderer, 64, 32);

    // computer keyboard to Chip-8 keyboard mapping
    std::unordered_map<SDL_Keycode, uint8_t> keyMapping = { 
        {SDLK_1, 0x1},
        {SDLK_2, 0x2},
        {SDLK_3, 0x3},
        {SDLK_4, 0xC},

        {SDLK_q, 0x4},
        {SDLK_w, 0x5},
        {SDLK_e, 0x6},
        {SDLK_r, 0xD},

        {SDLK_a, 0x7},
        {SDLK_s, 0x8},
        {SDLK_d, 0x9},
        {SDLK_f, 0xE},

        {SDLK_z, 0xA},
        {SDLK_x, 0x0},
        {SDLK_c, 0xB},
        {SDLK_v, 0xF},
    };

    bool running = true;

    constexpr double CPU_INTERVAL = 1.0 / 2000.0;

    auto lastCPUUpdate = std::chrono::steady_clock::now();

    double cpuAccumulator = 0.0;

    SDL_Event event;

    while(running){
        // process keyboard events
        while(SDL_PollEvent(&event)){
            if(event.type == SDL_QUIT){
                running = false;
            }

            if(event.type == SDL_KEYDOWN || event.type == SDL_KEYUP){
                if(event.key.repeat) continue;

                auto key = keyMapping.find(event.key.keysym.sym);

                if(key != keyMapping.end()){
                    chip8.setKey(key->second, event.type == SDL_KEYDOWN);
                }
            }
        }

        // execute cpu cycles
        auto currentTime = std::chrono::steady_clock::now();

        double elapsed = std::chrono::duration<double>(
            currentTime - lastCPUUpdate
        ).count();

        lastCPUUpdate = currentTime;
        cpuAccumulator += elapsed;

        while(cpuAccumulator >= CPU_INTERVAL){
            chip8.cycle();
            cpuAccumulator -= CPU_INTERVAL;
        }

        chip8.timerCycle();

        // render screen
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        for(int y = 0; y < 32; y++){
            for(int x = 0; x < 64; x++){
                if(chip8.getFrameBuffer()[y][x] == 1){
                    SDL_RenderDrawPoint(renderer, x, y);
                }
            }
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}