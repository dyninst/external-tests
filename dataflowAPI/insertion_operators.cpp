#include "SymEval.h"

#include <iostream>

namespace df = Dyninst::DataflowAPI;

// Never run: each block only checks that an operator<< compiles and links.
// A pointer is a volatile null, so the call is well-defined and stays in.
int main() {
  {
    df::Constant x;
    std::cout << x;
  }
  {
    df::ROSEOperation *volatile x = nullptr;
    if (x)
      std::cout << *x;
  }
}
