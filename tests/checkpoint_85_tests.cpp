// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "diagnostics/Benchmark.hpp"
#include <cassert>
int main(){const char* a[]={"voxel","--view-distance","32"};auto c=parseBenchmarkArguments(3,a);assert(c.valid&&c.viewDistance==32);
 const char* b[]={"voxel","--view-distance","33"};assert(!parseBenchmarkArguments(3,b).valid);
 const char* d[]={"voxel","--benchmark","overview","--view-distance","12"};assert(!parseBenchmarkArguments(5,d).valid);
 const char* e[]={"voxel","--view-distance","12","--view-distance","16"};assert(!parseBenchmarkArguments(5,e).valid);
}
