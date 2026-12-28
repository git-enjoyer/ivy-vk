// CPU test double for the ADD operands of ELK generate_mov_indirect.
// The four function bodies come from the supplied Mesa tree via check.py.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <tuple>
#include <initializer_list>

#define REG_SIZE 32
#define ELK_SWIZZLE4(a,b,c,d) ((a) | ((b)<<2) | ((c)<<4) | ((d)<<6))
#define ELK_GET_SWZ(s,i) (((s) >> (2*(i))) & 3u)
#define ELK_SWIZZLE_XXXX 0
enum { INTEL_PLATFORM_IVB = 1, ELK_REGISTER_TYPE_UD, ELK_REGISTER_TYPE_UW,
       ELK_IMMEDIATE_VALUE, ELK_ALIGN_1, ELK_MASK_DISABLE, WRITEMASK_XYZW = 15 };
struct elk_reg {
   unsigned nr = 0, swizzle = 0, type = ELK_REGISTER_TYPE_UD;
   unsigned file = 0, writemask = WRITEMASK_XYZW, ud = 0;
   unsigned subnr : 5;
   elk_reg() : subnr(0) {}
};
struct device { unsigned ver, platform; };
struct vec4_instruction {};
struct elk_codegen {
   const device *devinfo;
   unsigned index = 0, bias = 0, packed = 0, count = 0;
   char kind = '-';
   auto trace() const { return std::tie(index, bias, packed, count, kind); }
};
struct immediate { char kind; unsigned value; };
immediate elk_imm_uw(unsigned x) { return {'W', x & 65535}; }
immediate elk_imm_uv(unsigned x) { return {'U', x}; }
immediate elk_imm_v(unsigned x) { return {'V', x}; }
unsigned type_sz(unsigned t) { return t == ELK_REGISTER_TYPE_UD ? 4 : 8; }
bool elk_is_single_value_swizzle(unsigned s) { return s == 85 * (s & 3); }
elk_reg elk_address_reg(int) { return {}; }
elk_reg vec8(elk_reg r) { return r; }
elk_reg elk_VxH_indirect(int, int) { return {}; }
elk_reg retype(elk_reg r, unsigned t) { r.type = t; return r; }
elk_reg stride(elk_reg r, int v, int w, int h) {
   assert(v == 8 && w == 4 && h == 0);
   return r;
}
void elk_push_insn_state(elk_codegen *) {}
void elk_pop_insn_state(elk_codegen *) {}
void elk_set_default_access_mode(elk_codegen *, int) {}
void elk_set_default_mask_control(elk_codegen *, int) {}
void elk_MOV(elk_codegen *, elk_reg, elk_reg) {}
void elk_ADD(elk_codegen *p, elk_reg, elk_reg src, immediate imm) {
   if (p->count++ == 0) {
      assert(imm.kind == 'W' && src.type == ELK_REGISTER_TYPE_UW);
      p->index = src.subnr;
      p->bias = imm.value;
   } else {
      assert(p->count == 2);
      p->kind = imm.kind;
      p->packed = imm.value;
   }
}
namespace baseline {
#include "base.inc"
}
namespace units {
#include "A.inc"
}
namespace lanes {
#include "B.inc"
}
namespace both {
#include "AB.inc"
}

int main() {
   const device ivb{7, INTEL_PLATFORM_IVB}, other{7, 0};
   const auto generators = {baseline::generate_mov_indirect, units::generate_mov_indirect,
                            lanes::generate_mov_indirect, both::generate_mov_indirect};
   unsigned variant = 0;
   for (auto generate : generators) {
      unsigned cases = 0, good = 0, index_errors = 0, address_errors = 0;
      for (unsigned base : {0u, 16u})
      for (unsigned start : {0u, 16u})
      for (unsigned component = 0; component < 4; ++component)
      for (unsigned swz = 0; swz < 256; ++swz) {
         elk_reg reg, idx;
         reg.nr = 6;
         reg.subnr = base;
         reg.swizzle = swz;
         idx.subnr = start;
         idx.swizzle = component * 85;
         elk_codegen out{&ivb};
         generate(&out, nullptr, {}, reg, idx);
         assert(out.kind == (!swz ? '-' : variant >= 2 ? 'V' : 'U'));
         assert(out.count == (swz ? 2u : 1u));
         if (variant >= 2 && swz == 0xe4) assert(out.packed == 0x40c840c8u); // XYZW
         if (variant >= 2 && swz == 0x1b) assert(out.packed == 0x8c048c04u); // WZYX
         if (variant >= 2 && swz == 0x4e) assert(out.packed == 0xc840c840u); // ZWXY
         const bool index_ok = out.index == start + 4 * component;
         bool address_ok = true;
         for (unsigned lane = 0; lane < 8; ++lane) {
            int delta = (out.packed >> (lane * 4)) & 15;
            if (out.kind == 'V' && delta >= 8) delta -= 16;
            const int expected = 6 * 32 + base + 4 * ((swz >> (2 * (lane % 4))) & 3);
            address_ok &= int(out.bias) + delta == expected;
         }
         ++cases;
         good += index_ok && address_ok;
         index_errors += !index_ok;
         address_errors += !address_ok;

         // Verify unchanged operands outside the experimental guard.
         for (const device *dev : {&other, &ivb}) {
            if (dev == &ivb) reg.type = 99; // synthetic 8-byte control
            elk_codegen before{dev}, after{dev};
            baseline::generate_mov_indirect(&before, nullptr, {}, reg, idx);
            generate(&after, nullptr, {}, reg, idx);
            assert(before.trace() == after.trace());
         }
      }
      const char *names[] = {"base", "A", "B", "AB"};
      std::printf("%s: %u/%u exact, index errors %u, address errors %u\n",
                  names[variant], good, cases, index_errors, address_errors);
      const bool fixed = variant == 1 || variant == 3;
      assert(cases == 4096 && good == (fixed ? 4096u : 256u));
      assert(index_errors == (fixed ? 0u : 3584u));
      assert(address_errors == (fixed ? 0u : 2048u));
      ++variant;
   }
}
