// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

// osl: native arm64 back end of the SRT walker (flatten_extended_userdata_pass.cpp).
//
// The walker is straight-line code (no branches): it follows the pointers of a shader's SRT tree
// and copies the dwords the shader reads into a flat buffer. The x86-64 build emits it with Xbyak;
// this header holds the small arm64 assembler and the executable buffer the arm64 build uses.
//
// Walker ABI (same as the x86 one, AAPCS64 here): x0 = user data (the SRT root pointer table),
// x1 = flat destination. Scratch: x9 (address), w10 (value), w11/w12 (temporaries).

#pragma once

#include <cstring>
#include <vector>
#include "common/types.h"

namespace Shader::SrtA64 {

constexpr int RegSrc = 0;   // x0: the pointer currently walked
constexpr int RegDst = 1;   // x1: flat destination
constexpr int RegAddr = 9;  // x9: scratch address / large offsets
constexpr int RegVal = 10;  // w10: the value being computed
constexpr int RegTmp0 = 11; // w11
constexpr int RegTmp1 = 12; // w12

enum class Cond : u32 { LO = 3, HI = 8 };

class Assembler {
public:
    const std::vector<u32>& Words() const {
        return words;
    }
    size_t SizeBytes() const {
        return words.size() * sizeof(u32);
    }

    // w[rd] = imm
    void MovImm32(int rd, u32 imm) {
        const u32 lo = imm & 0xFFFF;
        const u32 hi = imm >> 16;
        if (hi == 0) {
            Emit(0x52800000u | lo << 5 | rd); // movz wd, #lo
        } else if (lo == 0) {
            Emit(0x52A00000u | hi << 5 | rd); // movz wd, #hi, lsl 16
        } else {
            Emit(0x52800000u | lo << 5 | rd);
            Emit(0x72A00000u | hi << 5 | rd); // movk wd, #hi, lsl 16
        }
    }

    // w[rt] = *(u32*)(x[rn] + byte_off)
    void LdrW(int rt, int rn, u32 byte_off) {
        if (byte_off % 4 == 0 && byte_off / 4 < 4096) {
            Emit(0xB9400000u | byte_off / 4 << 10 | rn << 5 | rt);
        } else {
            MovImm32(RegAddr, byte_off);
            Emit(0xB8606800u | RegAddr << 16 | rn << 5 | rt);
        }
    }
    // x[rt] = *(u64*)(x[rn] + byte_off)
    void LdrX(int rt, int rn, u32 byte_off) {
        if (byte_off % 8 == 0 && byte_off / 8 < 4096) {
            Emit(0xF9400000u | byte_off / 8 << 10 | rn << 5 | rt);
        } else {
            MovImm32(RegAddr, byte_off);
            Emit(0xF8606800u | RegAddr << 16 | rn << 5 | rt);
        }
    }
    // *(u32*)(x[rn] + byte_off) = w[rt]
    void StrW(int rt, int rn, u32 byte_off) {
        if (byte_off % 4 == 0 && byte_off / 4 < 4096) {
            Emit(0xB9000000u | byte_off / 4 << 10 | rn << 5 | rt);
        } else {
            MovImm32(RegAddr, byte_off);
            Emit(0xB8206800u | RegAddr << 16 | rn << 5 | rt);
        }
    }
    // w[rt] = *(u32*)(x[rn] + x[rm]); the index registers hold zero-extended values
    void LdrWReg(int rt, int rn, int rm) {
        Emit(0xB8606800u | rm << 16 | rn << 5 | rt);
    }
    // x[rt] = *(u64*)(x[rn] + x[rm])
    void LdrXReg(int rt, int rn, int rm) {
        Emit(0xF8606800u | rm << 16 | rn << 5 | rt);
    }

    // w[rd] <<= 2 (zero-extends into x[rd])
    void Lsl2(int rd) {
        Emit(0x531E7400u | rd << 5 | rd);
    }
    // x[rd] &= 0xFFFFFFFFFFFF
    void Mask48(int rd) {
        Emit(0x9240BC00u | rd << 5 | rd);
    }
    // w[rd] -= 1
    void Dec(int rd) {
        Emit(0x51000400u | rd << 5 | rd);
    }

    void Add(int rd, int rn, int rm) {
        Emit(0x0B000000u | rm << 16 | rn << 5 | rd);
    }
    void Sub(int rd, int rn, int rm) {
        Emit(0x4B000000u | rm << 16 | rn << 5 | rd);
    }
    void Mul(int rd, int rn, int rm) {
        Emit(0x1B007C00u | rm << 16 | rn << 5 | rd);
    }
    // The shifts take the count modulo 32, like the x86 32-bit shifts the walker models.
    void Lsl(int rd, int rn, int rm) {
        Emit(0x1AC02000u | rm << 16 | rn << 5 | rd);
    }
    void Lsr(int rd, int rn, int rm) {
        Emit(0x1AC02400u | rm << 16 | rn << 5 | rd);
    }
    void And(int rd, int rn, int rm) {
        Emit(0x0A000000u | rm << 16 | rn << 5 | rd);
    }
    void Orr(int rd, int rn, int rm) {
        Emit(0x2A000000u | rm << 16 | rn << 5 | rd);
    }
    void Eor(int rd, int rn, int rm) {
        Emit(0x4A000000u | rm << 16 | rn << 5 | rd);
    }
    void Mvn(int rd, int rm) {
        Emit(0x2A2003E0u | rm << 16 | rd);
    }
    // cmp wn, wm
    void Cmp(int rn, int rm) {
        Emit(0x6B00001Fu | rm << 16 | rn << 5);
    }
    // wd = cond ? wn : wm
    void Csel(int rd, int rn, int rm, Cond cond) {
        Emit(0x1A800000u | rm << 16 | static_cast<u32>(cond) << 12 | rn << 5 | rd);
    }

    // 16-byte stack slots keep sp aligned.
    void Push(int rt) {
        Emit(0xF81F0FE0u | rt); // str xt, [sp, #-16]!
    }
    void Pop(int rt) {
        Emit(0xF84107E0u | rt); // ldr xt, [sp], #16
    }
    void PeekW(int rt) {
        Emit(0xB94003E0u | rt); // ldr wt, [sp]
    }
    void DropSlots(u32 count) {
        for (u32 i = 0; i < count; ++i) {
            Emit(0x910043FFu); // add sp, sp, #16
        }
    }

    void Ret() {
        Emit(0xD65F03C0u);
    }

private:
    void Emit(u32 word) {
        words.push_back(word);
    }

    std::vector<u32> words;
};

} // namespace Shader::SrtA64
