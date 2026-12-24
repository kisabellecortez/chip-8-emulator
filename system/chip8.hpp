#include <array>
#include <cstdint>

class Chip8{
    public:
        void initialize();
        void cycle();

    private:
        std::array<uint8_t, 4096> memory{};
        std::array<uint8_t, 16> V{};
        std::array<uint16_t, 16> stack{};

        uint16_t I = 0;
        uint16_t PC = 0x200;
        uint8_t SP = 0;

        uint8_t delayTimer = 0;
        uint8_t soundTimer = 0;

        void timerCycle();

        std::array<bool, 16> keys{};

        void executeOpcode(uint16_t opcode);

        std::array<std::array<uint8_t, 64>, 32> framebuffer{};

        void drawSprite(uint8_t x, uint8_t y, uint8_t height);
};