// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <iostream>
#include <string_view>
int main(int argc,char** argv){
 if(argc==2&&std::string_view(argv[1])=="--list"){for(const auto& item:test_harness::cases())std::cout<<item.first<<'\n';return 0;}
 if(argc==3&&std::string_view(argv[1])=="--case"){for(const auto& [name,run]:test_harness::cases())if(name==argv[2])return run();std::cerr<<"Unknown case\n";return 2;}
 if(argc!=1||test_harness::cases().empty())return 2;
 for(const auto& [name,run]:test_harness::cases()){std::cout<<"[ RUN ] "<<name<<std::endl;if(int code=run())return code;std::cout<<"[ PASS ] "<<name<<std::endl;}
 std::cout<<test_harness::cases().size()<<" durable regression cases passed"<<std::endl;
}
