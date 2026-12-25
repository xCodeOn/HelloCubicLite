#include "app/FactoryNetwork.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(){
 assert(std::strcmp(FactoryNetwork::Ssid,"MagicCube")==0);
 std::cout<<"PASS exact factory SSID MagicCube\n";
 assert(std::strcmp(FactoryNetwork::Password,"88888888")==0);
 std::cout<<"PASS exact factory WPA2 password 88888888\n";
 assert(std::strlen(FactoryNetwork::Password)==8);
 std::cout<<"PASS WPA2 minimum password length\n";
}
