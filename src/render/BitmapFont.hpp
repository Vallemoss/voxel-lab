// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <array>
namespace bitmap_font {
using Glyph = std::array<unsigned char, 7>;
inline Glyph glyph(char c) {
    switch (c) {
    case '0': return {14,17,19,21,25,17,14};
    case '1': return {4,12,4,4,4,4,14};
    case '2': return {14,17,1,2,4,8,31};
    case '3': return {30,1,1,14,1,1,30};
    case '4': return {2,6,10,18,31,2,2};
    case '5': return {31,16,16,30,1,1,30};
    case '6': return {6,8,16,30,17,17,14};
    case '7': return {31,1,2,4,8,8,8};
    case '8': return {14,17,17,14,17,17,14};
    case '9': return {14,17,17,15,1,2,12};
    case 'A': return {14,17,17,31,17,17,17};
    case 'B': return {30,17,17,30,17,17,30};
    case 'J': return {7,2,2,2,18,18,12};
    case 'D': return {30,17,17,17,17,17,30};
    case 'F': return {31,16,16,30,16,16,16};
    case 'M': return {17,27,21,21,17,17,17};
    case 'P': return {30,17,17,30,16,16,16};
    case 'Q': return {14,17,17,17,21,18,13};
    case 'R': return {30,17,17,30,20,18,17};
    case 'S': return {15,16,16,14,1,1,30};
    case 'U': return {17,17,17,17,17,17,14};
    case 'W': return {17,17,17,21,21,21,10};
    case 'X': return {17,17,10,4,10,17,17};
    case 'Y': return {17,17,10,4,4,4,4};
    case 'Z': return {31,1,2,4,8,16,31};
    case 'V': return {17,17,17,17,17,10,4};
    case 'I': return {14,4,4,4,4,4,14};
    case 'T': return {31,4,4,4,4,4,4};
    case 'C': return {14,17,16,16,16,17,14};
    case 'H': return {17,17,17,31,17,17,17};
    case 'K': return {17,18,20,24,20,18,17};
    case 'N': return {17,25,21,19,17,17,17};
    case 'O': return {14,17,17,17,17,17,14};
    case 'L': return {16,16,16,16,16,16,31};
    case 'E': return {31,16,16,30,16,16,31};
    case 'G': return {14,17,16,23,17,17,15};
    case '-': return {0,0,0,14,0,0,0};
    case '.': return {0,0,0,0,0,6,6};
    default: return {};
    }
}

}
