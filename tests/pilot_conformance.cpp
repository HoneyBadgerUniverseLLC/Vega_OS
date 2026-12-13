#include "pilot_session.hpp"
#include <iostream>
#include <string>
static void out(const char* s){std::cout<<s;}
int main(){hb_pilot::Session p;p.submit("PILOT",out);std::string line;while(std::getline(std::cin,line))p.submit(line.c_str(),out);}
