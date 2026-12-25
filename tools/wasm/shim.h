// Included in every wasm32 unit (-include). Clang's wasm32 target has no return address: the two places that read it
// (Net.cpp's randomBranchAddress, VersusLakituDuel) only record it, so NULL is the value they can hold.
#pragma once
#define __builtin_return_address(n) ((void*)0)
