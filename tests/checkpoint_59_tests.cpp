// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
int main(){
WorldSave s;auto a=encodeWorldSave(s);assert(a.size()==28 && a[4]==1);
s.edits={{{-1,2,3},BlockType::Stone}};a=encodeWorldSave(s);
assert(a.size()==41 && a[28]==255 && a[31]==255 && a[40]==3);
assert(a==encodeWorldSave(s));
}
