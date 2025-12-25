#pragma once

#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <string.h>

#define MS_PER_FRAME 17
#define VIRT_SCREEN_WIDTH 64
#define VIRT_SCREEN_HEIGHT 32
#define MAX_SPRITE_SIZE 15 * 8
#define RAM_SIZE 2048
#define PROG_START 0x200
#define FONT_START 0x050
#define FONT_HEIGHT 5
#define HIGH_NIBBLE(x) ((x) & 0xF0) >> 4
#define LOW_NIBBLE(x) (x) & 0x0F
#define IMM_ADDR(BYTE1, BYTE2) (((uint16_t) LOW_NIBBLE(BYTE1)) << 8) + BYTE2
#define NO_KEY_READY 255
#define CALL_STACK_SIZE 16
