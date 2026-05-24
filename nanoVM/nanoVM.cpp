// nanoVM.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include "iniparser.hpp"
#include <iomanip>

#define PROGRAM_START 0x0000
#define PROGRAM_END 0x7FFF
#define RAM_START 0x8000
#define RAM_END 0xFDFF
#define STACK_START 0xFE00
#define STACK_END 0xFEFF
#define MMIO_START 0xFF00
#define MMIO_END 0xFFFF
#define KB_IN 0xFF00
#define TERMINAL_OUT 0xFF01
#define SYS_TIMER 0xFF02


void dump_memory(const uint8_t* memory, size_t start_addr, size_t length) {
	std::cout << "--- RAM Dump (0x" << std::hex << start_addr << ") --- \n";

	for (size_t i = 0; i < length; ++i) {
		size_t current_addr = start_addr + i;

		// Print the memory address at the start of every 16-byte row
		if (i % 16 == 0) {
			std::cout << "\n0x" << std::hex << std::setw(4) << std::setfill('0') << current_addr << ": ";
		}

		// static_cast<int> forces it to print as a numeric hex value, not a char
		std::cout << std::hex << std::setw(2) << std::setfill('0')
			<< static_cast<int>(memory[current_addr]) << " ";
	}
	std::cout << std::dec << "\n"; // Reset stream back to normal decimal mode
}


uint8_t ram[65536];
uint16_t r[16];
uint16_t pc;

int main(int argc, char* argv[])
{

	std::string filename = argv[1];
	std::ifstream ProgramFile(filename, std::ios::binary | std::ios::ate);

	if (!ProgramFile.is_open())
	{
		std::cerr << "Error: Could not open file " << filename << std::endl;
		return 1;
	}
	std::streamsize fileSize = ProgramFile.tellg();

	ProgramFile.seekg(0, std::ios::beg);

	std::streamsize maxAllowedSize = (PROGRAM_END - PROGRAM_START) + 1;
	if (fileSize > maxAllowedSize)
	{
		std::cerr << "Error: Program size (" << fileSize
			<< " bytes) exceeds maximum code segment capacity ("
			<< maxAllowedSize << " bytes)!" << std::endl;
		return 1;
	}

	if (ProgramFile.read(reinterpret_cast<char*>(&ram[PROGRAM_START]), fileSize))
	{
		std::cout << "Successfully loaded " << fileSize << " bytes into virtual ROM." << std::endl;
	}
	else
	{
		std::cerr << "Error: Failed to read the complete file data." << std::endl;
		return 1;
	}

	ProgramFile.close();


	pc = PROGRAM_START;

	std::cout << "CPU booted. Program Counter initialized to 0x"
		<< std::hex << pc << std::dec << std::endl;

	bool running = true;
	while (running)
	{
		uint8_t opcode = ram[pc++];

		switch (opcode)
		{
		case 0x00:
			running = false;
			break;
		case 0x01:
		{
			uint8_t reg = ram[pc++];
			uint8_t hi = ram[pc++];
			uint8_t lo = ram[pc++];
			r[reg] = (hi << 8) | lo;
		}
		break;
		case 0x02:
		{
			uint8_t reg = ram[pc++];
			uint8_t addr_hi = ram[pc++];
			uint8_t addr_lo = ram[pc++];
			uint16_t ram_addr = (addr_hi << 8) | addr_lo;

			uint8_t val_hi = ram[ram_addr];
			uint8_t val_lo = ram[ram_addr + 1];

			r[reg] = (val_hi << 8) | val_lo;
			break;
		}
		case 0x03:
		{
			uint8_t reg = ram[pc++];
			uint8_t addr_hi = ram[pc++];
			uint8_t addr_lo = ram[pc++];
			uint16_t ram_addr = (addr_hi << 8) | addr_lo;

			uint16_t reg_val = r[reg];
			ram[ram_addr] = (reg_val >> 8) & 0xFF;
			ram[ram_addr + 1] = reg_val & 0xFF;

			break;
		}
		case 0x04:
		{
			uint8_t reg_dst = ram[pc++];
			uint8_t reg_src = ram[pc++];
			r[reg_dst] = r[reg_dst] + r[reg_src];
			break;
		}
		case 0x05:
		{
			uint8_t reg_dst = ram[pc++];
			uint8_t reg_src = ram[pc++];
			r[reg_dst] = r[reg_dst] - r[reg_src];
			break;
		}
		case 0x06:
		{
			uint8_t addr_hi = ram[pc++];
			uint8_t addr_lo = ram[pc++];

			uint8_t addr = (addr_hi << 8) | addr_lo;
			pc = addr;
			break;
		}
		case 0x07:
		{
			uint8_t reg = ram[pc++];
			uint8_t addr_hi = ram[pc++];
			uint8_t addr_lo = ram[pc++];
			uint16_t reg_val = r[reg];
			uint8_t addr = (addr_hi << 8) | addr_lo;
			if (reg_val == 0)
			{
				pc = addr;
			}
			break;
		}


		default:
			std::cerr << "Unknown instruction: " << opcode << std::endl;
			return 1;

		}

	}

	std::cout << ram << std::endl;
	std::cout << "--- Register Dump --- \n";
	for (int i = 0; i < 16; ++i) {
		std::cout << "R" << std::dec << i << ": 0x"
			<< std::hex << std::setw(4) << std::setfill('0') << r[i] << "\n";
	}

	dump_memory(ram, 0x0000, 65536);
	return 0;
}