// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Block.hpp"
#include <array>
#include <cmath>
#include <algorithm>
// Item identity is independent from a block's placed orientation.
enum class PaletteItem { Grass, Dirt, Stone, Cobblestone, OakPlanks, OakLog, Sand, Gravel, Torch };
inline constexpr std::array<const char*,9> PaletteNames{"Grass","Dirt","Stone","Cobblestone","Oak Planks","Oak Log","Sand","Gravel","Torch"};
struct Hotbar {
 unsigned selected=0;
 unsigned unavailable=0;
 bool combat=false;
 double nameSeconds=0;
 double wheelRemainder=0;
 static constexpr double NameDuration=1.5;
 bool select(unsigned slot) {
  if(slot>=9||slot==selected)return false;
  selected=slot;nameSeconds=NameDuration;return true;
 }
 void scroll(double steps) {
  if(!std::isfinite(steps))return;
  wheelRemainder=std::clamp(wheelRemainder+steps,-100.0,100.0);
  const int whole=static_cast<int>(wheelRemainder);
  wheelRemainder-=whole;
  if(whole)select(static_cast<unsigned>((int(selected)-whole%9+9)%9));
 }
 void advance(double seconds) {
  if(std::isfinite(seconds)&&seconds>=0)nameSeconds=std::max(0.0,nameSeconds-seconds);
 }
 float nameAlpha() const {return static_cast<float>(std::clamp(nameSeconds/.3,0.0,1.0));}
 PaletteItem item() const {return static_cast<PaletteItem>(selected);}
 BlockType block() const {return selected<8?static_cast<BlockType>(selected+1):BlockType::Torch;}
};
