#pragma once
#include <cstddef>
// Supported runtime: Windows x64 IL2CPP, zero-based one-dimensional arrays.
// Two object-header pointers, bounds pointer, then max_length: data starts at 0x20.
// The caller must validate a live array and its length through the IL2CPP API.
// This helper centralizes an ABI assumption; it does not validate foreign objects
// or make other Unity versions/platforms compatible. See COMPATIBILITY.md.
static_assert(sizeof(void*)==8,"Only the verified x64 IL2CPP layout is supported");
template<class T> inline T* il2cpp_array_data(void* array){
    return reinterpret_cast<T*>(static_cast<unsigned char*>(array)+0x20);
}
