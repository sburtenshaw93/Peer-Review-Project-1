#include <gtest/gtest.h> // google test framework
#include "emu4380.h"

// ---- Unit tests for init_mem function ----
TEST(InitMem, ReturnsTrueWithDefaultSize) {
    bool result = init_mem(131072); // 128 KB
    EXPECT_TRUE(result);
}

// ---- Unit test to check if memory is zeroed out ----
TEST(InitMem, ZeroTheMemory) {
    init_mem(131072);
    EXPECT_EQ(prog_mem[0], 0); // Check the first byte
    EXPECT_EQ(prog_mem[100], 0); // Check a byte in the middle
    EXPECT_EQ(prog_mem[131071], 0); // Check the last byte  
}

// ---- Unit tests for mov and movi functions ----
TEST(Mov, MovesValueFromRSToRD) {
    init_mem(131072);
    reg_file[R5] = 42;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R5; // Source register
    mov();
    EXPECT_EQ(reg_file[R3], 42u); // Check if the value was moved correctly
}

// ---- Unit test for movi function ----
TEST (Movi, MovesImmediateValueToRD) {
    init_mem(131072);
    cntrl_regs[OPERAND_1] = R7; // Destination register
    cntrl_regs[IMMEDIATE] = 12345; // Immediate value
    movi();
    EXPECT_EQ(reg_file[R7], 12345u); // Check if the immediate value was moved correctly
}

// ---- Unit tests for add, sub, mul, div, sdiv functions ----
TEST(InitMem, ReturnsTrueWithCustomSize) {
      bool result = init_mem(65536); // 64 KB
      EXPECT_TRUE(result);
  }

// ---- Unit test for add function ----  
TEST(Add, AddsTwoRegisters) {
    init_mem(131072);
    reg_file[R1] = 10;
    reg_file[R2] = 20;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[OPERAND_3] = R2; // Second operand register
    add();
    EXPECT_EQ(reg_file[R3], 30u); // 10 + 20 = 30
}

// ---- Unit test for sub function ----
TEST(Sub, SubtractsRS2FromRS1) {
    init_mem(131072);
    reg_file[R1] = 50;
    reg_file[R2] = 20;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[OPERAND_3] = R2; // Second operand register
    sub();
    EXPECT_EQ(reg_file[R3], 30u); // 50 - 20 = 30
}

// ---- Unit test for mul function ----
TEST(Mul, MultipliesTwoRegisters) {
    init_mem(131072);
    reg_file[R1] = 6;
    reg_file[R2] = 7;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[OPERAND_3] = R2; // Second operand register
    mul();
    EXPECT_EQ(reg_file[R3], 42u); // 6 * 7 = 42
}

// ---- Unit test for decode function ----
TEST(Decode, RejectsInvalidOpcode) {
    init_mem(131072);
    cntrl_regs[OPERATION] = 99; // not a valid opcode
    bool result = decode();
    EXPECT_FALSE(result); // Should return false for invalid opcode
}

// ---- Unit test for sdiv function ----
TEST(Div, DivisionByZeroReturnsFalse) {
    init_mem(131072);
    reg_file[R1] = 100;
    reg_file[R2] = 0;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[OPERAND_3] = R2; // Second operand register
    bool result = div();
    EXPECT_FALSE(result); // 100 / 0 = undefined
}

// ---- Unit test for sdiv function ----
TEST(Sdiv, DivisionByZeroReturnsFalse) {
    init_mem(131072);
    reg_file[R1] = 100;
    reg_file[R2] = 0;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[OPERAND_3] = R2; // Second operand register
    bool result = sdiv();
    EXPECT_FALSE(result); // 100 / 0 = undefined
}

// ---- Unit test for divi function ----
TEST(Divi, DivisionByZeroReturnsFalse) {
    init_mem(131072);
    reg_file[R1] = 100;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[IMMEDIATE] = 0; // Immediate value for divisor
    bool result = divi();
    EXPECT_FALSE(result); // 100 / 0 = undefined
}