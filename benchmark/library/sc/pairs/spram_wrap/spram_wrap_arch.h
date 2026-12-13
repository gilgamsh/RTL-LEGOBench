// SPDX-License-Identifier: MIT
#pragma once
#include "spram_wrap_params.h"
#include <map>
#include <stdexcept>
namespace cbb_sc::spram_wrap {
// M_A: word-addressed memory transactions with an abstract correctable-error tag.
// Neither RAM pipeline registers nor ECC reduction equations appear here.
struct Word {std::uint32_t data=0;bool error=false;};
template<int Mode> class Architecture {
 std::map<unsigned,Word> words;
public:
 void write(unsigned address,std::uint32_t data,bool inject) {
  if(address>=DEPTH)throw std::out_of_range("RAM address");
  words[address]={data,Mode!=0 && inject};
 }
 Word read(unsigned address) const {return words.at(address);}
};
}
