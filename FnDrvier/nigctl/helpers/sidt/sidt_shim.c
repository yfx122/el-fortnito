// MSVC supplies __sidt as a compiler intrinsic; clang-cl does not lower the
// call, so link would fail with an undefined symbol. This shim emits the
// actual `sidt` instruction and copies the packed 10-byte IDTR descriptor
// (limit at +0, base at +2) exactly as the intrinsic does.
#if defined(__clang__)

#include <stdint.h>

void __sidt(void* out) {
    struct __attribute__((packed)) {
        uint16_t limit;
        uint64_t base;
    } idtr;
    __asm__ __volatile__("sidt %0" : "=m"(idtr));
    unsigned char* dst = (unsigned char*)out;
    __builtin_memcpy(dst, &idtr, 10);
}

#endif
