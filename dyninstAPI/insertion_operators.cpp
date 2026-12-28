#include "BPatch.h"
#include "BPatch_basicBlock.h"

#include <iostream>

// Never run: each block only checks that an operator<< compiles and links.
// A pointer is a volatile null, so the call is well-defined and stays in.
int main() {
  {
    BPatch_basicBlock *volatile x = nullptr;
    if (x)
      std::cout << *x;
  }
}
