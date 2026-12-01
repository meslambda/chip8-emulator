#pragma once

#include <array>
#include <cstdint>
#include <string>

class Cpu
{
  public:
    Cpu(const std::string& file);

    void incrementMemOpIndex();

    void cycle();

    std::array<uint8_t, 64 * 32> graphics;
    std::array<uint8_t, 16>      keys;

  private:
    std::array<uint8_t, 4096> mem;
    uint16_t                  memIndex;
    uint16_t                  memOpIndex;

    std::array<uint16_t, 16> stack;
    uint16_t                 stackPtr;

    std::array<uint8_t, 16> registers;

    uint16_t opcode;
    uint8_t  delayTimer;
    uint8_t  soundTimer;

    void op0(uint16_t opcode);
    void op1(uint16_t opcode);
    void op2(uint16_t opcode);
    void op3(uint16_t opcode);
    void op4(uint16_t opcode);
    void op5(uint16_t opcode);
    void op6(uint16_t opcode);
    void op7(uint16_t opcode);
    void op8(uint16_t opcode);
    void op9(uint16_t opcode);
    void opA(uint16_t opcode);
    void opB(uint16_t opcode);
    void opC(uint16_t opcode);
    void opD(uint16_t opcode);
    void opE(uint16_t opcode);
    void opF(uint16_t opcode);

    typedef void (Cpu::*OpcodeHandler)(uint16_t opcode);
    std::array<OpcodeHandler, 16> instructions = {
        &Cpu::op0, &Cpu::op1, &Cpu::op2, &Cpu::op3,
        &Cpu::op4, &Cpu::op5, &Cpu::op6, &Cpu::op7,
        &Cpu::op8, &Cpu::op9, &Cpu::opA, &Cpu::opB,
        &Cpu::opC, &Cpu::opD, &Cpu::opE, &Cpu::opF};
};
