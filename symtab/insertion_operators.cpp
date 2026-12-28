#include "Symtab.h"
#include "Symbol.h"
#include "Aggregate.h"
#include "Function.h"
#include "Module.h"
#include "StringTable.h"
#include "Variable.h"

#include <iostream>

namespace st = Dyninst::SymtabAPI;

// Never run: each block only checks that an operator<< compiles and links.
// A pointer is a volatile null, so the call is well-defined and stays in.
int main() {
  {
    st::ModRange x;
    std::cout << x;
  }
  {
    st::Module *volatile x = nullptr;
    if (x)
      std::cout << *x;
  }
  {
    st::Statement x;
    std::cout << x;
  }
  {
    st::StringTable x;
    std::cout << x;
  }
  {
    st::StringTableEntry *volatile x = nullptr;
    if (x)
      std::cout << *x;
  }
  {
    st::Symbol x;
    std::cout << x;
  }
  {
    st::Variable x;
    std::cout << x;
  }
  {
    st::relocationEntry x;
    std::cout << x;
  }
  {
    st::Aggregate *volatile x = nullptr;
    if (x)
      std::cout << *x;
  }
  {
    st::Function x;
    std::cout << x;
  }
  {
    st::Variable x;
    std::cout << x;
  }
  {
    st::ExceptionBlock x;
    std::cout << x;
  }
}
