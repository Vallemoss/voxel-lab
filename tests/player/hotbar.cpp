// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "player/Hotbar.hpp"
#include <cassert>
#include <limits>
namespace {int hotbarTest(){
 Hotbar h;assert(h.selected==0&&h.nameAlpha()==0);
 assert(h.select(8)&&!h.select(8)&&!h.select(9));assert(h.nameAlpha()==1);
 h.advance(1.3);assert(h.nameAlpha()>0&&h.nameAlpha()<1);h.advance(1);assert(h.nameAlpha()==0);
 h.scroll(-.5);assert(h.selected==8);h.scroll(-.5);assert(h.selected==0);
 h.scroll(1);assert(h.selected==8);h.scroll(std::numeric_limits<double>::infinity());assert(h.selected==8);
 h.advance(-1);assert(h.block()==BlockType::Torch);
 h.select(2);assert(h.block()==BlockType::Stone);
 return 0;}const bool reg=test_harness::add("hotbar_selection_and_timer",hotbarTest);}
