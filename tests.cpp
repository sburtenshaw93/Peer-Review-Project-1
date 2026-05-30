#include <gtest/gtest.h>
#include "emu4380.h"
#include <sstream>
#include <iostream>

// InitMem -- allocates memory, sets MEM_SIZE, and zeroes the buffer
TEST(InitMem, AllocatesAndZeroMemory) {
    bool result = init_mem(131072);

    EXPECT_TRUE(result);
    EXPECT_NE(prog_mem, nullptr);
    EXPECT_EQ(MEM_SIZE, 131072u);

    // check that the bytes are zero when it starts, then middle then end
    EXPECT_EQ(prog_mem[0], 0);
    EXPECT_EQ(prog_mem[65536], 0);
    EXPECT_EQ(prog_mem[131071], 0);
}

// Test for the fetch function
TEST(Fetch, ReadsInstructionAndAdvancesPC) {
    init_mem(131072);

    // Place an 8 byte instruction starting with offset 4
    reg_file[PC] = 4;
    prog_mem[4] = 7; // OPERATION = MOV (7)
    prog_mem[5] = 3; // OPERAND_1 = R3
    prog_mem[6] = 5; // OPERAND_2 = R5
    prog_mem[7] = 0; // OPERAND_3 = DC
    prog_mem[8] = 0xEF; // IMMEDIATE byte 0 --> lowest
    prog_mem[9] = 0xBE; // IMMEDIATE byte 1
    prog_mem[10] = 0xAD; // IMMEDIATE byte 2
    prog_mem[11] = 0xDE; // IMMEDIATE byte 3 --> highest
    // bytes combined --> 0xDEADBEEF 💀🐄 

    // Fetch the instruction
    bool result = fetch();

    EXPECT_TRUE(result);
    EXPECT_EQ(reg_file[PC], 12); // PC should be advanced by 8
    EXPECT_EQ(cntrl_regs[OPERATION], 7);
    EXPECT_EQ(cntrl_regs[OPERAND_1], 3u);
    EXPECT_EQ(cntrl_regs[OPERAND_2], 5u);
    EXPECT_EQ(cntrl_regs[OPERAND_3], 0u);
}

// Test for the fetch function when the PC is out of bounds
TEST(Fetch, ReturnsFalseOnOutOfBounds) {
    init_mem(131072);

    // Positions the PC so that PC + 8 exceeds our MEM_SIZE
    reg_file[PC] = MEM_SIZE - 7;

    // Fetch the instruction
    bool result = fetch();

    EXPECT_FALSE(result);
}

// Test for the decode function with a valid MOV instruction
TEST(Decode, ValidMovInstruction) {
    cntrl_regs[OPERATION] = MOV;
    cntrl_regs[OPERAND_1] = R3; // destination
    cntrl_regs[OPERAND_2] = R5; // where it came from
    EXPECT_TRUE(decode());
}

// Test for the decode function with an unknown opcode
TEST(Decode, RejectsUnknownOpcode) {
    cntrl_regs[OPERATION] = 99; // Unknown opcode
    EXPECT_FALSE(decode());
}

// Test for the decode function with an invalid opcode
TEST(Decode, RejectsInvalidOpcode) {
    init_mem(131072);
    cntrl_regs[OPERATION] = 99; // not a valid opcode
    bool result = decode();
    EXPECT_FALSE(result); // Should return false for invalid opcode
}

// Tests MOV with an invalid register 
TEST(Decode, RejectsMovWithInvalidRegister) {
    cntrl_regs[OPERATION] = MOV;
    cntrl_regs[OPERAND_1] = 55; // invalid register index
    cntrl_regs[OPERAND_2] = R5;
    EXPECT_FALSE(decode());
}

// Test for the decode function with a valid TRP instruction
TEST(Decode, ValidTrpImmediate) {
    cntrl_regs[OPERATION] = TRP;
    cntrl_regs[IMMEDIATE] = 98; // print all of the registers please
    EXPECT_TRUE(decode());
}

// Decode rejects an invalid TRP immediate --> only 0, 1, 2, 3, 4, 98 are valid
TEST(Decode, RejectsInvalidTrpImmediate) {
    cntrl_regs[OPERATION] = TRP;
    cntrl_regs[IMMEDIATE] = 99; // not in my valid TRP set --> 0, 1, 2, 3, 4, 98
    EXPECT_FALSE(decode());
}

// Execute MOV -- copies the value in RS into RD
TEST(Execute, MovCopiesRegister) {
    reg_file[R5] = 42;
    cntrl_regs[OPERATION] = MOV;
    cntrl_regs[OPERAND_1] = R3; // end
    cntrl_regs[OPERAND_2] = R5; // start
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], 42u);
}

// Test for the execute function with a valid MOVI instruction
TEST(Execute, MoviLoadsImmediate) {
    cntrl_regs[OPERATION] = MOVI;
    cntrl_regs[OPERAND_1] = R7;
    cntrl_regs[IMMEDIATE] = 12345;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R7], 12345u);
}

// Test for the execute function with a valid LDA instruction
TEST(Execute, LdaLoadsAddress) {
    cntrl_regs[OPERATION] = LDA;
    cntrl_regs[OPERAND_1] = R4;
    cntrl_regs[IMMEDIATE] = 0x1000u;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R4], 0x1000u);
}

// Test for the execute function with a valid JMP instruction
TEST(Execute, JmpSetsPC) {
    cntrl_regs[OPERATION] = JMP;
    cntrl_regs[IMMEDIATE] = 0x500u;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[PC], 0x500u);
}

// Test for the execute function with a valid STR and LDR instruction
TEST(Execute, StrLdrRoundTrip) {
    init_mem(131072);
    reg_file[R5] = 0xCAFEBABE;

    // str stores R5 to address 100
    cntrl_regs[OPERATION] = STR;
    cntrl_regs[OPERAND_1] = R5;
    cntrl_regs[IMMEDIATE] = 100;
    EXPECT_TRUE(execute());

    // ldr loads the value from address 100 into R3
    cntrl_regs[OPERATION] = LDR;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[IMMEDIATE] = 100;
    EXPECT_TRUE(execute());

    EXPECT_EQ(reg_file[R3], 0xCAFEBABE); // ☕️ 👩‍🦰
}

// Test for the execute function with a valid STB and LDB instruction
TEST(Execute, StbLdbRoundTrip) {
    init_mem(131072);
    reg_file[R5] = 0x12345678;

    // stb stores low byte of R5 0x78 to address 200
    cntrl_regs[OPERATION] = STB;
    cntrl_regs[OPERAND_1] = R5;
    cntrl_regs[IMMEDIATE] = 200;
    EXPECT_TRUE(execute());
    EXPECT_EQ(prog_mem[200], 0x78);

    // ldb loads the value from address 200 into R7
    cntrl_regs[OPERATION] = LDB;
    cntrl_regs[OPERAND_1] = R7;
    cntrl_regs[IMMEDIATE] = 200;
    EXPECT_TRUE(execute());

    EXPECT_EQ(reg_file[R7], 0x78u);
}


// Test for the execute function with a valid DIV instruction
TEST(Execute, DivBasicCase) {
    reg_file[R1] = 100;
    reg_file[R2] = 4;
    cntrl_regs[OPERATION] = DIV;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[OPERAND_2] = R1;
    cntrl_regs[OPERAND_3] = R2;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], 25u);
}

// Test for the execute function with a valid DIV instruction when dividing by zero
TEST(Execute, DivByZeroReturnsFalse) {
    reg_file[R1] = 100;
    reg_file[R2] = 0;
    cntrl_regs[OPERATION] = DIV;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[OPERAND_2] = R1;
    cntrl_regs[OPERAND_3] = R2;
    EXPECT_FALSE(execute());
}

// Test for the execute function with a valid SDIV instruction
TEST(Execute, SDivWithNegativeOperand) {
    reg_file[R1] = static_cast<unsigned int>(-20);
    reg_file[R2] = 4;
    cntrl_regs[OPERATION] = SDIV;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[OPERAND_2] = R1;
    cntrl_regs[OPERAND_3] = R2;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], static_cast<unsigned int>(-5));
}

// Test for the execute function with a valid ADDI instruction
TEST(Execute, AddiAddsImmediate) {
    reg_file[R1] = 10;
    cntrl_regs[OPERATION] = ADDI;
    cntrl_regs[OPERAND_1] = R3;   // destination
    cntrl_regs[OPERAND_2] = R1;   // source register
    cntrl_regs[IMMEDIATE] = 5;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], 15u); // 10 + 5 = 15
}

// Test for the execute function with a valid SUBI instruction
TEST(Execute, SubiSubtractsImmediate) {
    reg_file[R1] = 50;
    cntrl_regs[OPERATION] = SUBI;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[OPERAND_2] = R1;
    cntrl_regs[IMMEDIATE] = 20;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], 30u); // 50 - 20 = 30
}

// Test for the execute function with a valid MULI instruction
TEST(Execute, MuliMultipliesImmediate) {
    reg_file[R1] = 6;
    cntrl_regs[OPERATION] = MULI;
    cntrl_regs[OPERAND_1] = R3;
    cntrl_regs[OPERAND_2] = R1;
    cntrl_regs[IMMEDIATE] = 7;
    EXPECT_TRUE(execute());
    EXPECT_EQ(reg_file[R3], 42u); // 6 * 7 = 42
}

// ---- Unit tests for init_mem function ----
TEST(InitMem, ReturnsTrueWithDefaultSize) {
    bool result = init_mem(131072); // 128 KB
    EXPECT_TRUE(result);
}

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

TEST (Movi, MovesImmediateValueToRD) {
    init_mem(131072);
    cntrl_regs[OPERAND_1] = R7; // Destination register
    cntrl_regs[IMMEDIATE] = 12345; // Immediate value
    movi();
    EXPECT_EQ(reg_file[R7], 12345u); // Check if the immediate value was moved correctly
}

// ---- init_mem with a custom size ----
TEST(InitMem, ReturnsTrueWithCustomSize) {
      bool result = init_mem(65536); // 64 KB
      EXPECT_TRUE(result);
  }

// ---- Basic tests for happy path for Add ----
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

// ---- Basic tests for happy path for Sub ----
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

// ---- Basic tests for happy path for Mul ----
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

// ---- Unit tests for div and divi functions ----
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

// ---- sdiv: divide-by-zero returns false ----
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

// ---- divi: divide-by-zero returns false ----
TEST(Divi, DivisionByZeroReturnsFalse) {
    init_mem(131072);
    reg_file[R1] = 100;
    cntrl_regs[OPERAND_1] = R3; // Destination register
    cntrl_regs[OPERAND_2] = R1; // First operand register
    cntrl_regs[IMMEDIATE] = 0; // Immediate value for divisor
    bool result = divi();
    EXPECT_FALSE(result); // 100 / 0 = undefined
}

//-------------------TRP tests-------------------
// TRP 0 -- stop/exit routine, should exit with code 0
TEST(Trp, Trp0ExitsWithZero) {
    EXPECT_EXIT(trp0(), ::testing::ExitedWithCode(0), "");
}

// TRP 1 -- write the int in R3 to stdout --> no extra whitespace
TEST(Trp, Trp1PrintsIntFromR3) {
      reg_file[R3] = 42;
      testing::internal::CaptureStdout();
      trp1();
      std::string output = testing::internal::GetCapturedStdout();
      EXPECT_EQ(output, "42");
}

// TRP 2 -- read an integer from stdin into R3
TEST(Trp, Trp2ReadsIntIntoR3) {
      std::istringstream fake_input("123");
      std::streambuf* old_cin = std::cin.rdbuf(fake_input.rdbuf());
      trp2();
      std::cin.rdbuf(old_cin);
      EXPECT_EQ(reg_file[R3], 123u);
}

// TRP 3 -- write the char in R3 to stdout
TEST(Trp, Trp3PrintsCharFromR3) {
      reg_file[R3] = 65;   // 65 is the ASCII code for --> 'A'
      testing::internal::CaptureStdout();
      trp3();
      std::string output = testing::internal::GetCapturedStdout();
      EXPECT_EQ(output, "A");
}

// TRP 4 -- read a single char from stdin into R3
TEST(Trp, Trp4ReadsCharIntoR3) {
      std::istringstream fake_input("z");
      std::streambuf* old_cin = std::cin.rdbuf(fake_input.rdbuf());
      trp4();
      std::cin.rdbuf(old_cin);
      EXPECT_EQ(reg_file[R3], static_cast<unsigned int>('z'));
}

// TRP 98 -- print all 22 registers, one "NAME\t<value>" per line 
TEST(Trp, Trp98PrintsAllRegisters) {
      for (int i = 0; i < 22; i++) {
          reg_file[i] = 0;
      }
      std::string expected =
          "R0\t0\nR1\t0\nR2\t0\nR3\t0\nR4\t0\nR5\t0\nR6\t0\nR7\t0\n"
          "R8\t0\nR9\t0\nR10\t0\nR11\t0\nR12\t0\nR13\t0\nR14\t0\nR15\t0\n"
          "PC\t0\nSL\t0\nSB\t0\nSP\t0\nFP\t0\nHP\t0\n";
      testing::internal::CaptureStdout();
      trp98();
      std::string output = testing::internal::GetCapturedStdout();
      EXPECT_EQ(output, expected);
}