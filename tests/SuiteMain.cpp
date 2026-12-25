// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <iostream>
int main(){
 for(const auto& [name,run]:test_harness::cases()){std::cout<<"[ RUN ] "<<name<<std::endl;if(int code=run())return code;std::cout<<"[ PASS ] "<<name<<std::endl;}
 std::cout<<test_harness::cases().size()<<" durable regression cases passed"<<std::endl;
}
