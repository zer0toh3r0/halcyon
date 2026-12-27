#pragma once
#include "engine/Platform.hpp"
namespace HAL {
// The tails of echoes and filters end in numbers too small to be quick; a thread that makes sound calls this first and has them count as nothing.
inline void quickFloats() {
#if defined(__SSE__)
  __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
}

} // namespace HAL
