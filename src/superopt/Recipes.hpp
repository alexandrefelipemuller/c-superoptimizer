#pragma once

#include <string>
#include <vector>

#include "superopt/CFrontend.hpp"

namespace algosearch {

// Log 215: a known fast program for a well-known function. It is proposed for
// any function of the same arity and kept only if it agrees with the
// reference on the tests (matching by behaviour, whatever the loop looks
// like); every later equivalence gate applies to it as to any candidate.
struct Recipe {
    std::string name;
    int numVars = 0;  // variables it uses, v0 included
    Program program;
};

// The catalog for this signature (scalar functions only; a recipe the front
// end cannot type for it is left out).
std::vector<Recipe> recipesFor(const CFunctionAbi& abi);

}  // namespace algosearch
