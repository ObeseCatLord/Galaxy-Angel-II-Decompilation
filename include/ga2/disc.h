#pragma once
// Which disc this compilation of the tree is for. The build compiles every source once per disc with
// -DGA2_DISC=<n> into the namespace ga2d_<disc>; the disc picks its variant at run time.
//
//   #if GA2_DISC_IS(EIGOU_1)   ... #endif
//   #if GA2_FAMILY_IS(B)       ... #endif       // families: A = zettai + mugen-2, B = mugen-1 + eigou-2, C = eigou-1
//
// Per-disc addresses of named functions are constants in the generated header (ga2gen.h): kAddr_<Name>.
#define GA2_DISC_ZETTAI 0
#define GA2_DISC_MUGEN_1 1
#define GA2_DISC_MUGEN_2 2
#define GA2_DISC_EIGOU_1 3
#define GA2_DISC_EIGOU_2 4

#ifndef GA2_DISC
#error "GA2_DISC is not defined: compile through the per-disc targets (cmake/attach.cmake)"
#endif

#define GA2_DISC_IS(name) (GA2_DISC == GA2_DISC_##name)

#if GA2_DISC == GA2_DISC_ZETTAI || GA2_DISC == GA2_DISC_MUGEN_2
#define GA2_FAMILY_ID A
#elif GA2_DISC == GA2_DISC_MUGEN_1 || GA2_DISC == GA2_DISC_EIGOU_2
#define GA2_FAMILY_ID B
#elif GA2_DISC == GA2_DISC_EIGOU_1
#define GA2_FAMILY_ID C
#else
#error "unknown GA2_DISC"
#endif
// GA2_FAMILY_IS(A|B|C): token comparison through the family letters
#define GA2_FAMILY_LETTER_A 1
#define GA2_FAMILY_LETTER_B 2
#define GA2_FAMILY_LETTER_C 3
#define GA2_FAMILY_CAT(a, b) a##b
#define GA2_FAMILY_NUM(x) GA2_FAMILY_CAT(GA2_FAMILY_LETTER_, x)
#define GA2_FAMILY_IS(f) (GA2_FAMILY_NUM(GA2_FAMILY_ID) == GA2_FAMILY_NUM(f))

#if GA2_DISC == GA2_DISC_ZETTAI
#define GA2_DISC_NS ga2d_zettai
#define GA2_DISC_NAME "zettai"
#elif GA2_DISC == GA2_DISC_MUGEN_1
#define GA2_DISC_NS ga2d_mugen_1
#define GA2_DISC_NAME "mugen-1"
#elif GA2_DISC == GA2_DISC_MUGEN_2
#define GA2_DISC_NS ga2d_mugen_2
#define GA2_DISC_NAME "mugen-2"
#elif GA2_DISC == GA2_DISC_EIGOU_1
#define GA2_DISC_NS ga2d_eigou_1
#define GA2_DISC_NAME "eigou-1"
#else
#define GA2_DISC_NS ga2d_eigou_2
#define GA2_DISC_NAME "eigou-2"
#endif

#define GA2_BEGIN_DISC_NS namespace GA2_DISC_NS {
#define GA2_END_DISC_NS }
