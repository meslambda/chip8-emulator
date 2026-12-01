#include "cpu.hpp"
#include "constants.hpp"

#include <cstring>
#include <execution>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>

int randByte()
{
    static std::mt19937                       gen(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 255);
    return dist(gen);
}

Cpu::Cpu(const std::string& file) : graphics{},
                                    keys{},
                                    mem{},
                                    memIndex(0),
                                    memOpIndex(0x200),
                                    stack{},
                                    stackPtr(0),
                                    registers{},
                                    opcode(0),
                                    delayTimer(0),
                                    soundTimer(0)

{
    std::memcpy(&mem, &Constants::fonts, sizeof(Constants::fonts));

    std::ifstream rom(file, std::ios::binary | std::ios::ate);
    if (!rom.is_open())
    {
        throw std::runtime_error("Failed to open ROM file");
    }

    auto size = rom.tellg();
    if (size <= 0)
    {
        throw std::runtime_error("ROM file is empty or error reading size");
    }
    rom.seekg(0, std::ios::beg);
    rom.read(reinterpret_cast<char*>(mem.data() + 0x200), size);
}

inline void Cpu::incrementMemOpIndex()
{
    memOpIndex += 2u; // Opcodes are 2 bytes but each mem address data is only 1 byte
}

void Cpu::cycle()
{
    // Get 2 bytes from memory and store them as one 2 byte opcode
    opcode                 = (mem[memOpIndex] << 8u) | mem[memOpIndex + 1];
    const auto firstNibble = opcode >> 12u;
    std::cout << std::hex << " OPCODE: " << opcode << std::endl;

    std::invoke(instructions[firstNibble], this, opcode);
}

void Cpu::op0(uint16_t opcode)
{
    if (opcode == 0x00E0)
    {
        graphics.fill(0);
    }
    else if (opcode == 0x00EE)
    {
        memOpIndex = stack[stackPtr];
        stackPtr -= 1;
    }
    incrementMemOpIndex();
}

void Cpu::op1(uint16_t opcode)
{
    memOpIndex = opcode & 0x0FFF;
    // could be made to have some halt flag here if prev memOpIndex is the same as new
}

void Cpu::op2(uint16_t opcode)
{
    stackPtr += 1;
    stack[stackPtr] = memOpIndex;
    memOpIndex      = opcode & 0x0FFF;
}

void Cpu::op3(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    if (registers[x] == (opcode & 0x00FF))
    {
        incrementMemOpIndex();
    }
    incrementMemOpIndex();
}

void Cpu::op4(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    if (registers[x] != (opcode & 0x00FF))
    {
        incrementMemOpIndex();
    }
    incrementMemOpIndex();
}

void Cpu::op5(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    const auto y = (opcode & 0x00F0) >> 4;
    if (registers[x] == registers[y])
    {
        incrementMemOpIndex();
    }
    incrementMemOpIndex();
}

void Cpu::op6(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    registers[x] = opcode & 0x00FF;
    incrementMemOpIndex();
}

void Cpu::op7(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    registers[x] += (opcode & 0x00FF);
    incrementMemOpIndex();
}

void Cpu::op8(uint16_t opcode)
{
    const auto x          = (opcode & 0x0F00) >> 8;
    const auto y          = (opcode & 0x00F0) >> 4;
    const auto lastNibble = opcode & 0x000F;
    switch (lastNibble)
    {
    case 0x0:
        registers[x] = registers[y];
        break;
    case 0x1:
        registers[x] |= registers[y];
        break;
    case 0x2:
        registers[x] &= registers[y];
        break;
    case 0x3:
        registers[x] ^= registers[y];
        break;
    case 0x4:
    {
        const auto sum = registers[x] + registers[y];
        registers[0xF] = sum > 255;
        registers[x]   = sum & 0xFF;
        break;
    }
    case 0x5:
    {
        registers[0xF] = registers[x] >= registers[y];
        registers[x] -= registers[y];
        break;
    }
    case 0x6:
        registers[0xF] = registers[x] & 0b1;
        registers[x] >>= 1;
        break;
    case 0x7:
    {
        registers[0xF] = registers[y] >= registers[x];
        registers[x]   = registers[y] - registers[x];
        break;
    }
    case 0xE:
        registers[0xF] = registers[x] >> 7;
        registers[x] <<= 1;
        break;
    }
    incrementMemOpIndex();
}

void Cpu::op9(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    const auto y = (opcode & 0x00F0) >> 4;
    if (registers[x] != registers[y])
    {
        incrementMemOpIndex();
    }
    incrementMemOpIndex();
}

void Cpu::opA(uint16_t opcode)
{
    memIndex = opcode & 0x0FFF;
    incrementMemOpIndex();
}

void Cpu::opB(uint16_t opcode)
{
    memOpIndex = registers[0] + (opcode & 0x0FFF);
    incrementMemOpIndex();
}

void Cpu::opC(uint16_t opcode)
{
    const auto x = (opcode & 0x0F00) >> 8;
    registers[x] = randByte() & (opcode & 0x00FF);
    incrementMemOpIndex();
}

void Cpu::opD(uint16_t opcode)
{
    const auto x      = (opcode & 0x0F00) >> 8;
    const auto y      = (opcode & 0x00F0) >> 4;
    const auto xCoord = registers[x] % 64;
    const auto yCoord = registers[y] % 32;
    const auto height = opcode & 0x000F;
    registers[0xF]    = 0;
    for (int row = 0; row < height; ++row)
    {
        uint8_t spriteByte = mem[memIndex + row];
        for (int col = 0; col < 8; ++col)
        {
            if ((spriteByte & (0x80 >> col)) != 0)
            {
                int px  = (xCoord + col) % 64;
                int py  = (yCoord + row) % 32;
                int idx = px + py * 64;
                if (graphics[idx])
                    registers[0xF] = 1;
                graphics[idx] ^= 1;
            }
        }
    }
    incrementMemOpIndex();
}

void Cpu::opE(uint16_t opcode)
{
    const uint16_t x = (opcode & 0x0F00) >> 8;
    if ((opcode & 0X00FF) == 0x009E && keys[registers[x]])
    {
        incrementMemOpIndex();
    }
    else if ((opcode & 0X00FF) == 0x00A1 && !keys[registers[x]])
    {
        incrementMemOpIndex();
    }
    incrementMemOpIndex();
}

void Cpu::opF(uint16_t opcode)
{
    const uint16_t x               = (opcode & 0x0F00) >> 8;
    const auto     firstOpcodeByte = opcode & 0x00FF;
    switch (firstOpcodeByte)
    {
    case 0x07:
        registers[x] = delayTimer;
        break;
    case 0x0A: // should this be done with more efficient sleep?
        for (auto i = 0u; i < keys.size(); ++i)
        {
            if (keys[i])
            {
                registers[x] = keys[i];
                break;
            }
            return;
        }
        break;
    case 0x15:
        delayTimer = registers[x];
        break;
    case 0x18:
        soundTimer = registers[x];
        break;
    case 0x1E:
        // registers[0xF] = memIndex + registers[x] > 0xFFF; // not in docs, but should it?
        memIndex += registers[x];
        break;
    case 0x29:
        memIndex = registers[x] * 0x5;
        break;
    case 0x33:
        mem[memIndex]     = registers[x] / 100;
        mem[memIndex + 1] = (registers[x] / 10) % 10;
        mem[memIndex + 2] = registers[x] % 10;
        break;
    case 0x55:
        for (auto i = 0u; i <= x; ++i)
        {
            mem[memIndex + i] = registers[i];
        }
        break;
    case 0x65:
        for (auto i = 0u; i <= x; ++i)
        {
            registers[i] = mem[memIndex + i];
        }
        break;
    }
    incrementMemOpIndex();
}
