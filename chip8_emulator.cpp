#include "chip8_emulator.hpp"
#include <cstring>

/*
MEMORY 

CHIP-8 was most commonly implemented on 4K systems,
These machines had 4096 (0x000 to 0xFFF address space) memory locations, all of which are 8 bits 
However, the CHIP-8 interpreter itself occupies the first 512 bytes of the memory space on these machines.


For this reason, most programs written for the original system begin at memory location 512 (0x200) and do not access any of the memory
below the location 512 (0x200). 

The uppermost 256 bytes (0xF00-0xFFF) are reserved for display refresh, and the 96 bytes below that (0xEA0-0xEFF) 
were reserved for the call stack, internal use, and other variables.

The address space is segmented into three sections:

0x000-0x1FF: Originally reserved for the CHIP-8 interpreter, 
but in this case we will just never write to or read from that area. Except for…

0x050-0x0A0: Storage space for the 16 built-in characters (0 through F), 
which we will need to manually put into our memory because ROMs will be looking for those characters.

0x200-0xFFF: Instructions from the ROM will be stored starting at 0x200, 
and anything left after the ROM’s space is free to use.
*/
/*
REGISTERS 

CHIP-8 has 16 8-bit data registers named V0 to VF. [V0, V1, V2, V3, V4, V5, V6, V7, V8, V9, VA, VB, VC, VD, VE, VF]
# NOTE: each register can hold any value from 0x00 to 0xFF

The VF register doubles as a flag to hold information about the result of operations; thus, it should be avoided.

In an addition operation, VF is the carry flag, while in subtraction, it is the "no borrow" flag. 
In the draw instruction VF is set upon pixel collision.

The address register, which is named I, is 12 bits wide and is used with several opcodes that involve memory operations.
*/
/*
TIMERS 

CHIP-8 has two 8-bit timers. They both count down at 60 hertz, until they reach 0.

Delay timer: This timer is intended to be used for timing the events of games. Its value can be set and read.
Sound timer: This timer is used for sound effects. When its value is nonzero, a beeping sound is made. Its value can only be set.

*/
/*
INPUTS

Input is done with a hex keyboard that has 16 keys ranging 0 to F. The "8", "4", "6", and "2" keys are typically used for directional input. 
Three opcodes are used to detect input. One skips an instruction if a specific key is pressed, while another does the same if a specific key is not pressed. 
The third waits for a key press, and then stores it in one of the data registers.
*/
/*
OPCODE 

CHIP-8 has 35 opcodes, which are all two bytes long and stored big-endian. The opcodes are listed below, in hexadecimal and with the following symbols:

NNN: address
NN: 8-bit constant
N: 4-bit constant
X and Y: 4-bit register identifier
PC : Program Counter
I : 12bit register (For memory address) (Similar to void pointer);
VN: One of the 16 available variables. N may be 0 to F (hexadecimal);
*/


// initializing PC to 0x200 
Chip8::Chip8() : randGen(std::chrono::system_clock::now().time_since_epoch().count()) {

    PC = START_ADDRESS;     
    //initializing fonts into memory
    for(unsigned int i = 0; i < FONT_SIZE; ++i){

        memory[FONT_START_ADDRESS + i] = fontset[i]; 
    }
    //getting random number from 0 to 255 by initializing random number generator
    randByte = std::uniform_int_distribution<uint8_t>(0, 255U); 
}

void Chip8::LoadROM(char const* filename){

    // Opening the file as a stream of binary and move the file pointer to the end
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if(file.is_open()){
        
        //get size of file and allocate a buffer to hold its contents. 
        std::streampos size = file.tellg(); 
        char* buffer = new char[size]; 

        //Filling the buffer with file contents
        file.seekg(0, std::ios::beg);
        file.read(buffer, size);
        file.close(); 

        //Loading ROM contents into CHIP8's memory, starting at 0x200
        for(long contents = 0; contents < size; ++contents){

            memory[START_ADDRESS + contents] = buffer[contents]; 
        }

        delete[] buffer;
    }
}

//clears screen
void Chip8::OP_00E0(){
    memset(videoDisplay, 0, sizeof(videoDisplay)); 
}

//RET
void Chip8::OP_00EE(){
    --SP; 
    PC = stack[SP];
}

//JP addr
void Chip8::OP_1NNN(){
    uint16_t address = opcode & 0x0FFFu; 
    PC = address; 
}

//CALL Addr
void Chip8::OP_2NNN(){
    uint16_t address = opcode & 0x0FFFu; 
    stack[SP] = address; 
    ++SP;
    PC = address; 
}

void Chip8::OP_3XNN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; // X = 4bit register identifier found in bits 8-11
    uint8_t byte = opcode & 0x00FFu; //8 bit constant NN

    if(registers[VX] == byte){
        PC+=2; 
    }
}

void Chip8::OP_4XNN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t byte = opcode & 0x00FFu; 
    
    if(registers[VX] != byte){
        PC+=2; // we increment by 2 to skip to next instruction. 
    }
}

void Chip8::OP_5XY0(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u; // Y = 4bit register identifier found in bits 4-7

    if(registers[VX] == registers[VY]){
        PC += 2; 
    }
}

void Chip8::OP_6XNN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu; 

    registers[VX] = byte;
}

void Chip8::OP_7XNN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu;
    
    registers[VX] += byte; 
}

void Chip8::OP_8XY0(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    registers[VX] = registers[VY]; 
}

void Chip8::OP_8XY1(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    registers[VX] |= registers[VY];
}

void Chip8::OP_8XY2(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    registers[VX] &= registers[VY]; 
} 


void Chip8::OP_8XY3(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    registers[VX] ^= registers[VY]; 
}

void Chip8::OP_8XY4(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    uint16_t sum = registers[VX] + registers[VY]; 

    if(sum > 255U){
        registers[0xF] = 1; 
    }else{
        registers[0xF] = 0;
    }

    //Only lowest 8 bits are kept and stored in VX hence the & 0xFFu
    registers[VX] = sum & 0xFFu; 
} 

void Chip8::OP_8XY5(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    if(registers[VX] > registers[VY]){
        registers[0xF] = 1;
    }else{
        registers[0xF] = 0;
    }

    registers[VX] -= registers[VY];
}

//Shifts VX to the right by 1, then stores the least significant bit of VX prior to the shift into VF.
void Chip8::OP_8XY6(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    
    registers[0xF] = (registers[VX] & 0x1u);

    registers[VX] >>= 1; 
}

//Sets VX to VY minus VX. VF is set to 0 when there's an underflow, and 1 when there is not. (i.e. VF set to 1 if VY >= VX).
void Chip8::OP_8XY7(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    
    if(registers[VX] < registers[VY]){
        registers[0xF] = 1; 
    }else{
        registers[0x1] = 0;
    }
    
    registers[VX] = registers[VY] - registers[VX]; 
}

//Shifts VX to the left by 1, then sets VF to 1 if the most significant bit of VX prior to that shift was set, or to 0 if it was unset.
void Chip8::OP_8XYE(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    
    // REMEMBER, the register is 8 BITS LONG! THEREFOR, THE MOST SIGNIFICANT BIT IS 10000000 OR 0X80 and then move 10000000 down by 7 -> 00000001, 
    // So we end up getting an end result of 0, if the most significan bit was not set, and 1 if it was set!
    registers[0xF] = (registers[VX] & 0x80u) >> 7u; 
    registers[VX] <<= 1; 
}

//Skips the next instruction if VX does not equal VY. (Usually the next instruction is a jump to skip a code block).
void Chip8::OP_9XYO(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;

    if(registers[VX] != registers[VY]){
        PC += 2; 
    }
}

//Sets I to the address NNN.
void Chip8::OP_ANNN(){
    uint16_t address = opcode & 0x0FFFu;
    
    index = address; 
}

//Jumps to the address NNN plus V0.
void Chip8::OP_BNNN(){
    uint16_t address = opcode & 0x0FFFu;

    PC = address + registers[0]; 

}

//Sets VX to the result of a bitwise and operation on a random number (Typically: 0 to 255) and NN.
void Chip8::OP_CXNN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t byte = opcode & 0x00FFu; //8 bit constant NN

    registers[VX] = randByte(randGen) & byte; 

}

//Draws a sprite at coordinate (VX, VY) that has a width of 8 pixels and a height of N pixels. 
void Chip8::OP_DXYN(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t VY = (opcode & 0x00F0u) >> 4u;
    uint8_t height = opcode * 0x000Fu; 

    uint8_t yPos = registers[VY] % VIDEO_HEIGHT; 
    uint8_t xPos = registers[VX] %  VIDEO_WIDTH; 

    registers[0xF] = 0; 

    for(unsigned int row = 0; row < height; ++row){

        // defining a single sprite. (one sprite is 8 pixels wide)
        uint8_t spriteByte = memory[index + row]; 

        for(unsigned int cols = 0; cols < 8; ++cols){
            uint8_t spritePixel = spriteByte & (0x80u >> cols);
            uint32_t* screenPixel = &videoDisplay[(yPos + row) + VIDEO_WIDTH + (xPos + cols)]; 

            if(spritePixel){

                if(*screenPixel == 0xFFFFFFFF){
                    registers[0xF] = 1;
                }
                *screenPixel ^= 0xFFFFFFFF; 
            }
        }
    }

}

//Skips the next instruction if the key stored in VX(only consider the lowest nibble) is pressed (usually the next instruction is a jump to skip a code block).
void Chip8::OP_EX9E(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t key = registers[VX];
    
    if(keyboad[key]){
        PC +=2; 
    }

}

//Skips the next instruction if the key stored in VX(only consider the lowest nibble) is not pressed (usually the next instruction is a jump to skip a code block).
void Chip8::OP_EXA1(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u; 
    uint8_t key = registers[VX];
    
    if(!keyboad[key]){
        PC +=2; 
    }

}

//Set Vx = delay timer value.
void Chip8::OP_FX07(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    
    registers[VX] = delayTimer; 

}

//Wait for a key press, store the value of the key in Vx.
void Chip8::OP_FX0A(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;

    if(keyboad[0]){
        registers[VX] = 0; 

    }else if(keyboad[1]){
        registers[VX] = 1; 
    }else if(keyboad[2]){
        registers[VX] = 2; 

    }else if(keyboad[3]){
        registers[VX] = 3; 

    }else if(keyboad[4]){
        registers[VX] = 4; 

    }else if(keyboad[5]){
        registers[VX] = 5; 

    }else if(keyboad[6]){
        registers[VX] = 6; 

    }else if(keyboad[7]){
        registers[VX] = 7; 

    }else if(keyboad[8]){
        registers[VX] = 8; 

    }else if(keyboad[9]){
        registers[VX] = 9; 

    }else if(keyboad[10]){
        registers[VX] = 10; 

    }else if(keyboad[11]){
        registers[VX] = 11; 

    }else if(keyboad[12]){
        registers[VX] = 12; 

    }else if(keyboad[13]){
        registers[VX] = 13; 

    }else if(keyboad[14]){
        registers[VX] = 14; 

    }else if(keyboad[15]){
        registers[VX] = 15; 

    }else{
        PC -= 2;
    }

}

void Chip8::OP_FX15(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    delayTimer = registers[VX];
}

void Chip8::OP_FX18(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    soundTimer = registers[VX]; 
}

void Chip8::OP_FX1E(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    index += registers[VX]; 
}

void Chip8::OP_FX29(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    uint8_t digit = registers[VX];

    index = FONT_START_ADDRESS + (5*digit); 
}

void Chip8::OP_FX33(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;
    uint8_t value = registers[VX]; 

    memory[index + 2] = value % 10;
    value /= 10; 

    memory[index + 1] = value % 10; 
    value /= 10; 

    memory[index] = value%10; 
}

void Chip8::OP_FX55(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;

    for(uint8_t i = 0; i <= VX ; ++i){
        memory[index + 1] = registers[i];
    }

}

void Chip8::OP_FX65(){
    uint8_t VX = (opcode & 0x0F00u) >> 8u;

    for(uint8_t i = 0; i <= VX; ++i){
        registers[i] = memory[index+i]; 
    }
}