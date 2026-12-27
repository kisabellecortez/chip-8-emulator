#include "chip8.hpp"
#include <stdlib.h>
#include <chrono>
#include <thread>
#include <fstream>
#include <string>

using Clock = std::chrono::steady_clock;

Clock::time_point lastTimerUpdate;

void Chip8::initialize(){
    lastTimerUpdate = Clock::now();
}

// load ROM file
bool Chip8::loadROM(const std::string& filename){
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if(!file.is_open()){
        return false;
    }

    std::streamsize size = file.tellg();

    if(size <= 0 || size > memory.size() - 0x200){
        return false;
    }

    file.seekg(0, std::ios::beg);

    file.read(
        reinterpret_cast<char*>(&memory[0x200]),
        size
    );

    PC = 0x200;

    return file.good();
}

// perform one step of the fetch-decode-execute cycle
void Chip8::cycle(){
    uint16_t opcode = (memory[PC] << 8) | memory[PC + 1];

    PC += 2;

    executeOpcode(opcode);
}

// decrement delay and sound timer while they're active at a frequency of 60 Hz
void Chip8::timerCycle(){
    auto currentTime = Clock::now();

    auto elapsed = std::chrono::duration<double>{
        currentTime - lastTimerUpdate
    }.count();

    if(elapsed >= 1.0 / 60.0){
        if(delayTimer > 0){
            --delayTimer;
        }
        
        if(soundTimer > 0){
            --soundTimer;
        }
        lastTimerUpdate = currentTime;
    }
}

// set key pressed value
void Chip8::setKey(uint8_t key, bool pressed){
    if(key < 16){
        keys[key] = pressed;
    }
}

// reference framebuffer
const std::array<std::array<uint8_t, 64>, 32>& Chip8::getFrameBuffer() const{
    return framebuffer;
}

// decode and execute opcode
void Chip8::executeOpcode(uint16_t opcode){
    uint8_t a = (opcode & 0x0F00) >> 8;
    uint8_t b = (opcode & 0x00F0) >> 4;
    uint8_t c = (opcode & 0x000F);

    uint8_t kk = opcode & 0x00FF;
    uint16_t nnn = opcode & 0x0FFF;

    switch(opcode & 0xF000){
        case 0x0000:
            switch(opcode & 0x00FF){
                case 0x00E0:
                    for(int i = 0 ; i < 32;  i++){
                        for(int j = 0; j < 64; j++){
                            framebuffer[i][j] = 0; 
                        }
                    }
                    break;

                case 0x00EE:
                    --SP;
                    PC = stack[SP];
                    break;

                default:
                    break;
            }
            break;
        
        case 0x1000:
            PC = nnn;
            break;

        case 0x2000:
            stack[SP] = PC;
            ++SP;
            PC = nnn;
            break;

        case 0x3000:
            if(V[a] == kk){
                PC += 2;
            }
            break;

        case 0x4000:
        if(V[a] != kk){
            PC += 2;
        }
            break;

        case 0x5000:
            if(c == 0 && V[a] == V[b]){
                PC += 2;
            }
            break;

        case 0x6000:
            V[a] = kk;
            break;

        case 0x7000:
            V[a] += kk;
            break;

        case 0x8000:
            switch(opcode & 0x000F){
                case 0x0:
                    V[a] = V[b];
                    break;

                case 0x1:
                    V[a] |= V[b];
                    break;

                case 0x2:
                    V[a] &= V[b];
                    break;

                case 0x3:
                    V[a] ^= V[b];
                    break;

                case 0x4: {
                    uint16_t result = V[a] + V[b];
                    V[0xF] = (result > 0xFF);
                    V[a] = result & 0xFF;
                    break;
                }

                case 0x5: {
                    uint8_t va = V[a];
                    uint8_t vb = V[b];
                    V[0xF] = (va >= vb);
                    V[a] = va - vb;
                    break;
                }

                case 0x6: {
                    uint8_t va = V[a];
                    V[0xF] = va & 0x01;
                    V[a] = va >> 1;
                    break;
                }

                case 0x7: {
                    uint8_t va = V[a];
                    uint8_t vb = V[b];
                    V[0xF] = (vb >= va);
                    V[a] = vb - va;
                    break;
                }

                case 0xE: {
                    uint8_t va = V[a];
                    V[0xF] = (va & 0x80) >> 7;
                    V[a] = va << 1;
                    break;
                }
            }
            break;

        case 0x9000:
            if(c == 0 && V[a] != V[b]){
                PC += 2;
            }
            break;

        case 0xA000:
            I = nnn;
            break;

        case 0xB000:
            PC = nnn + V[0];
            break;

        case 0xC000:
            V[a] = (rand() % 256) & kk;
            break;

        case 0xD000:
            drawSprite(V[a], V[b], c);
            break;

        case 0xE000:
            switch(opcode & 0x00FF){
                case 0x9E:
                    if(V[a] < 16 && keys[V[a]]){
                            PC += 2;
                    }
                    break;

                case 0xA1:
                    if(V[a] < 16 && !keys[V[a]]){
                        PC += 2;
                    }
                    break;
            }
            break;

        case 0xF000:
            switch(opcode & 0x00FF){
                case 0x07:
                    V[a] = delayTimer;
                    break;

                case 0x0A: {
                    bool keyPressed = false;
                    for(int i = 0; i < 16; i++){
                        if(keys[i]){
                            V[a] = i;
                            keyPressed = true;
                            break;
                        }
                    }
                    if(!keyPressed){
                        PC -= 2;
                    }
                    break;
                }

                case 0x15:
                    delayTimer = V[a];
                    break;

                case 0x18:
                    soundTimer = V[a];
                    break;

                case 0x1E:
                    I += V[a];
                    break;

                case 0x29:
                    I = 0x50 + (V[a] * 5);
                    break;

                case 0x33:
                    memory[I] = V[a] / 100;
                    memory[I + 1] = (V[a] / 10) % 10;
                    memory[I + 2] = V[a] % 10;
                    break;

                case 0x55:
                    for(int i = 0; i <= a; i++){
                        memory[I + i] = V[i];
                    }
                    break;

                case 0x65:
                    for(int i = 0; i <= a; i++){
                        V[i] = memory[I + i];
                    }
                    break;
            }
            break;
    }
}

// draw height number of rows starting at column x and row y
void Chip8::drawSprite(uint8_t x, uint8_t y, uint8_t height){
    V[0xF] = 0;

    for(int i = 0; i < height; i++){
        uint8_t row = memory[I + i];

        for(int j = 7; j >= 0; j--){
            uint8_t bit = (row >> j) & 1;

            // bits are wrapped around if they fall off the screen
            int screenY = (y + i) % 32;
            int screenX = (x + (7 - j)) % 64;

            if(bit == 1){
                if(framebuffer[screenY][screenX] == 1){ // collision detection 
                    V[0xF] = 1;
                }

                framebuffer[screenY][screenX] ^= 1;
            }
        }
    }
}