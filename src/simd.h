#pragma once

#include <immintrin.h>
#include <cstdint>

#ifdef __AVX512VNNI__

using vec_t     = __m512i;
using vecf_t    = __m512;
using halfvec_t = __m256i;

#define vec_loadu  _mm512_loadu_si512
#define vec_loadu_ps _mm512_loadu_ps

#define vec_storeu _mm512_storeu_si512
#define vec_storeu_ps _mm512_storeu_ps
#define vec_store_ps _mm512_store_ps

#define vec_add_epi32 _mm512_add_epi32
#define vec_add_epi16 _mm512_add_epi16
#define vec_sub_epi16 _mm512_sub_epi16

#define vec_madd_epi16 _mm512_madd_epi16
#define vec_mullo_epi16 _mm512_mullo_epi16
#define vec_mulhi_epi16 _mm512_mulhi_epi16
#define vec_mul_ps _mm512_mul_ps
#define vec_fmadd_ps _mm512_fmadd_ps

#define vec_slli_epi16 _mm512_slli_epi16

#define vec_packus_epi16 _mm512_packus_epi16

#define vec_cvtepi32_ps _mm512_cvtepi32_ps

#define vec_max_epi16 _mm512_max_epi16
#define vec_min_epi16 _mm512_min_epi16
#define vec_max_ps _mm512_max_ps
#define vec_min_ps _mm512_min_ps

#define vec_setzero _mm512_setzero_ps
#define vet_set1_epi16 _mm512_set1_epi16
#define vec_set1_epi32 _mm512_set1_epi32
#define vec_set1_ps _mm512_set1_ps

inline vec_t vec_loadu2(const halfvec_t* hi, const halfvec_t* lo) {
    return _mm512_inserti64x4(_mm512_castsi256_si512(_mm256_loadu_si256(lo)),
                              _mm256_loadu_si256(hi), 1);
}

// https://stackoverflow.com/a/35270026
inline int hsum(vec_t v) {
    return _mm512_reduce_add_epi32(v);
}

inline float hsum_ps(vecf_t v) {
    return _mm512_reduce_add_ps(v);
}

inline void dpbusd(vec_t& sum, vec_t inputs, vec_t weights) {
    vec_t prod = _mm512_maddubs_epi16(inputs, weights);
    vec_t wide = _mm512_madd_epi16(prod, _mm512_set1_epi16(1));

    sum = _mm512_add_epi32(sum, wide);
}


#else
#ifdef __AVX2__

using vec_t     = __m256i;
using vecf_t    = __m256;
using halfvec_t = __m128i;

#define vec_loadu  _mm256_loadu_si256
#define vec_loadu_ps _mm256_loadu_ps

#define vec_storeu _mm256_storeu_si256
#define vec_storeu_ps _mm256_storeu_ps
#define vec_store_ps _mm256_store_ps

#define vec_add_epi32 _mm256_add_epi32
#define vec_add_epi16 _mm256_add_epi16
#define vec_sub_epi16 _mm256_sub_epi16

#define vec_madd_epi16 _mm256_madd_epi16
#define vec_mullo_epi16 _mm256_mullo_epi16
#define vec_mulhi_epi16 _mm256_mulhi_epi16
#define vec_mul_ps _mm256_mul_ps
#define vec_fmadd_ps _mm256_fmadd_ps

#define vec_slli_epi16 _mm256_slli_epi16

#define vec_packus_epi16 _mm256_packus_epi16

#define vec_cvtepi32_ps _mm256_cvtepi32_ps

#define vec_max_epi16 _mm256_max_epi16
#define vec_min_epi16 _mm256_min_epi16
#define vec_max_ps _mm256_max_ps
#define vec_min_ps _mm256_min_ps

#define vec_setzero _mm256_setzero_ps
#define vet_set1_epi16 _mm256_set1_epi16
#define vec_set1_epi32 _mm256_set1_epi32
#define vec_set1_ps _mm256_set1_ps

inline vec_t vec_loadu2(const halfvec_t* hi, const halfvec_t* lo) {
    return _mm256_loadu2_m128i(hi, lo);
}

// https://stackoverflow.com/a/35270026
inline int hsum(__m256i v) {
    __m128i hi128 = _mm256_extracti128_si256(v, 1);
    __m128i lo128 = _mm256_castsi256_si128(v);
    __m128i sum128 = _mm_add_epi32(hi128, lo128);
    __m128i sum64 = _mm_add_epi32(sum128, _mm_unpackhi_epi64(sum128, sum128));
    __m128i sum32 = _mm_add_epi32(sum64, _mm_shufflelo_epi16(sum64, _MM_SHUFFLE(1, 0, 3, 2)));

    return _mm_cvtsi128_si32(sum32);
}

inline float hsum_ps(vecf_t v) {
    __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 lo = _mm256_castps256_ps128(v);
    __m128 sum = _mm_add_ps(hi, lo);

    sum = _mm_hadd_ps(sum, sum);
    sum = _mm_hadd_ps(sum, sum);

    return _mm_cvtss_f32(sum);
}

inline void dpbusd(vec_t& sum, vec_t inputs, vec_t weights) {
    vec_t prod = _mm256_maddubs_epi16(inputs, weights);
    vec_t wide = _mm256_madd_epi16(prod, _mm256_set1_epi16(1));

    sum = _mm256_add_epi32(sum, wide);
}

#else 

using vec_t     = __m128i;
using vecf_t    = __m128;
using halfvec_t = int64_t;

#define vec_loadu _mm_loadu_si128
#define vec_loadu_ps _mm_loadu_ps

#define vec_storeu _mm_storeu_si128
#define vec_storeu_ps _mm_storeu_ps
#define vec_store_ps _mm_store_ps

#define vec_add_epi32 _mm_add_epi32
#define vec_add_epi16 _mm_add_epi16
#define vec_sub_epi16 _mm_sub_epi16

#define vec_madd_epi16 _mm_madd_epi16
#define vec_mullo_epi16 _mm_mullo_epi16
#define vec_mulhi_epi16 _mm_mulhi_epi16
#define vec_mul_ps _mm_mul_ps
#define vec_fmadd_ps _mm_fmadd_ps

#define vec_slli_epi16 _mm_slli_epi16

#define vec_packus_epi16 _mm_packus_epi16

#define vec_cvtepi32_ps _mm_cvtepi32_ps

#define vec_max_epi16 _mm_max_epi16
#define vec_min_epi16 _mm_min_epi16
#define vec_max_ps _mm_max_ps
#define vec_min_ps _mm_min_ps

#define vec_setzero _mm_setzero_ps
#define vet_set1_epi16 _mm_set1_epi16
#define vec_set1_epi32 _mm_set1_epi32
#define vec_set1_ps _mm_set1_ps


inline vec_t vec_loadu2(const halfvec_t* hi, const halfvec_t* lo) {
    vec_t vec_lo = _mm_loadl_epi64((vec_t*) lo);
    vec_t vec_hi = _mm_loadl_epi64((vec_t*) hi);

    return _mm_unpacklo_epi64(vec_lo, vec_hi);
}

// https://stackoverflow.com/a/35270026
inline int hsum(vec_t v) {
    __m128i sum64 = _mm_add_epi32(v, _mm_unpackhi_epi64(v, v));
    __m128i sum32 = _mm_add_epi32(sum64, _mm_shufflelo_epi16(sum64, _MM_SHUFFLE(1, 0, 3, 2)));

    return _mm_cvtsi128_si32(sum32);
}

inline float hsum_ps(vecf_t v) {
    __m128 sum = _mm_hadd_ps(v, v);

    sum = _mm_hadd_ps(sum, sum);

    return _mm_cvtss_f32(sum);
}

inline void dpbusd(vec_t& sum, vec_t inputs, vec_t weights) {
    vec_t prod = _mm_maddubs_epi16(inputs, weights);
    vec_t wide = _mm_madd_epi16(prod, _mm_set1_epi16(1));

    sum = _mm_add_epi32(sum, wide);
}

#endif
#endif