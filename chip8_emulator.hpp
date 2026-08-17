#pragma once


#include <iostream>
#include <cstdint>
#include <fstream>
#include <memory>
#include <chrono>
#include <random>

const unsigned int START_ADDRESS = 0X200; 
const unsigned int  KEY_COUNT = 16;
const unsigned int STACK_LEVELS = 16; 
const unsigned int REGISTER_COUNT = 16;
const unsigned int MAX_MEMORY_SIZE = 4096;
const unsigned int VIDEO_WIDTH = 64;
const unsigned int VIDEO_HEIGHT = 32; 
const unsigned int FONT_SIZE = 80; 
const unsigned int FONT_START_ADDRESS = 0X50; 

uint8_t fontset[FONT_SIZE] = {

    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F

};

class Chip8{

    public: 
        Chip8::Chip8();
        void LoadROM(char const* filename); 


    private: 

        //Clears the screen 
        void OP_00E0(); 

        //Returns from a subroutine
        void OP_00EE(); 

        //Jumps to address NNN
        void OP_1NNN(); 

        //Calls subroutine at NNN.
        void OP_2NNN(); 

        //Skips the next instruction if VX equals NN
        void OP_3XNN();

        //Skips the next instruction if VX does not equal NN 
        void OP_4XNN();

        //Skips the next instruction if VX equals VY
        void OP_5XY0(); 

        //Sets VX to NN
        void OP_6XNN(); 

        //Adds NN to VX
        void OP_7XNN(); 

        //Sets VX to the value of VY
        void OP_8XY0(); 

        //Sets VX to VX or VY. 
        void OP_8XY1();

        //Sets VX to VX and VY. 
        void OP_8XY2(); 

        //Sets VX to VX xor VY.
        void OP_8XY3(); 

        //Adds VY to VX. VF is set to 1 when there's an overflow, and to 0 when there is not.
        void OP_8XY4(); 

        //VY is subtracted from VX. VF is set to 0 when there's an underflow, and 1 when there is not. (i.e. VF set to 1 if VX >= VY and 0 if not)
        void OP_8XY5(); 

        //Shifts VX to the right by 1, then stores the least significant bit of VX prior to the shift into VF.
        void OP_8XY6(); 

        //Sets VX to VY minus VX. VF is set to 0 when there's an underflow, and 1 when there is not. (i.e. VF set to 1 if VY >= VX).
        void OP_8XY7(); 

        //Shifts VX to the left by 1, then sets VF to 1 if the most significant bit of VX prior to that shift was set, or to 0 if it was unset.
        void OP_8XYE(); 

        //Skips the next instruction if VX does not equal VY. (Usually the next instruction is a jump to skip a code block).
        void OP_9XYO();

        //Sets I to the address NNN.
        void OP_ANNN(); 

        //Jumps to the address NNN plus V0.
        void OP_BNNN(); 

        //Sets VX to the result of a bitwise and operation on a random number (Typically: 0 to 255) and NN.
        void OP_CXNN(); 

        //Draws a sprite at coordinate (VX, VY) that has a width of 8 pixels and a height of N pixels. 
        void OP_DXYN(); 

        //Skips the next instruction if the key stored in VX(only consider the lowest nibble) is pressed (usually the next instruction is a jump to skip a code block).
        void OP_EX9E(); 

        //Skips the next instruction if the key stored in VX(only consider the lowest nibble) is not pressed (usually the next instruction is a jump to skip a code block).
        void OP_EXA1(); 

        //Sets VX to the value of the delay timer.
        void OP_FX07(); 

        //A key press is awaited, and then stored in VX (blocking operation, all instruction halted until next key event, delay and sound timers should continue processing).
        void OP_FX0A(); 

        //Sets the delay timer to VX
        void OP_FX15(); 

        //Sets the sound timer to VX
        void OP_FX18(); 

        //Adds VX to I. VF is not affected
        void OP_FX1E(); 

        //Sets I to the location of the sprite for the character in VX(only consider the lowest nibble). Characters 0-F (in hexadecimal) are represented by a 4x5 font.
        void OP_FX29(); 

        //Stores the binary-coded decimal representation of VX, with the hundreds digit in memory at location in I, the tens digit at location I+1, and the ones digit at location I+2.
        void OP_FX33(); 

        //Stores from V0 to VX (including VX) in memory, starting at address I. The offset from I is increased by 1 for each value written, but I itself is left unmodified.
        void OP_FX55(); 

        //Fills from V0 to VX (including VX) with values from memory, starting at address I.
        void OP_FX65(); 
        
        uint8_t registers[16]{}; 
        uint8_t memory[4096]{};
        uint16_t stack[16]{}; 
        uint16_t index{}; 
        uint16_t PC{}; //holds address of the next instruction! 
        uint8_t SP{}; //Tells us where in the 16-levles of stack our most recent value was placed! 
        uint8_t delayTimer{}; 
        uint8_t soundTimer{}; 
        uint8_t keyboad[16]{}; 
        uint32_t videoDisplay[64*32]{}; 
        uint16_t opcode{}; 

        std::default_random_engine randGen; 
        std::uniform_int_distribution<uint8_t> randByte; 


};