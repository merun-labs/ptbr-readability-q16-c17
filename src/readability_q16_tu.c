/* Isolated Zero-FP, Division-Free, Zero-Malloc ISO C17 Q16.16 PT-BR Readability TU (ZND-25) */
#include "readability_q16.h"

/* Exact Q16.16 constants (50-digit Decimal rounded):
 * 248.835 * 65536 = 16307650.56 -> 16307651
 *   1.015 * 65536 =    66519.04 ->    66519
 *  84.600 * 65536 =  5544345.60 ->  5544346
 */
#define RD_C0_Q16 16307651LL
#define RD_C1_Q16    66519LL
#define RD_C2_Q16  5544346LL
#define RD_MIN_Q16 (-100 * 65536)
#define RD_MAX_Q16 ( 250 * 65536)

/* Pure ISO C17 branchless MSB index (0..63) for non-zero x (0-DIV, 0 compiler extensions) */
static inline int msb_index64(uint64_t x) {
    int pos = 0;
    uint32_t s32 = (uint32_t)((x >> 32) != 0ULL) << 5; pos += (int)s32; x >>= s32;
    uint32_t s16 = (uint32_t)((x >> 16) != 0ULL) << 4; pos += (int)s16; x >>= s16;
    uint32_t s8  = (uint32_t)((x >>  8) != 0ULL) << 3; pos += (int)s8;  x >>= s8;
    uint32_t s4  = (uint32_t)((x >>  4) != 0ULL) << 2; pos += (int)s4;  x >>= s4;
    uint32_t s2  = (uint32_t)((x >>  2) != 0ULL) << 1; pos += (int)s2;  x >>= s2;
    pos += (int)((x >> 1) != 0ULL);
    return pos;
}

/* Division-free rounded unsigned Q16.16 ratio round((num << 16) / den) via MSB-trimmed shift-subtract */
uint32_t rd_udiv_q16_nodiv(uint32_t num, uint32_t den) {
    if (den == 0u || num == 0u) return 0u;
    uint64_t dividend = ((uint64_t)num) << 16;
    uint64_t divisor  = (uint64_t)den;
    uint64_t rem = 0u;
    uint64_t q   = 0u;
    int top = msb_index64(dividend);
    for (int bit = top; bit >= 0; --bit) {
        rem = (rem << 1) | ((dividend >> (uint32_t)bit) & 1ULL);
        uint64_t ge = (uint64_t)(rem >= divisor);
        rem -= ge ? divisor : 0ULL;
        q = (q << 1) | ge;
    }
    /* Symmetric half-up remainder rounding cuts worst-case Q16.16 error in half */
    q += (uint64_t)((rem << 1) >= divisor);
    return (q > 0xFFFFFFFFULL) ? 0xFFFFFFFFu : (uint32_t)q;
}

int32_t rd_flesch_pt_q16(uint32_t words, uint32_t sentences, uint32_t syllables) {
    if (words == 0u) words = 1u;
    if (sentences == 0u) sentences = 1u;
    if (syllables < words) syllables = words;
    uint32_t w_per_s_q16 = rd_udiv_q16_nodiv(words, sentences);
    uint32_t y_per_w_q16 = rd_udiv_q16_nodiv(syllables, words);
    int64_t term1 = (RD_C1_Q16 * (int64_t)w_per_s_q16 + 32768LL) >> 16;
    int64_t term2 = (RD_C2_Q16 * (int64_t)y_per_w_q16 + 32768LL) >> 16;
    int64_t score = RD_C0_Q16 - term1 - term2;
    if (score < (int64_t)RD_MIN_Q16) score = (int64_t)RD_MIN_Q16;
    if (score > (int64_t)RD_MAX_Q16) score = (int64_t)RD_MAX_Q16;
    return (int32_t)score;
}

uint8_t rd_classify_band_q16(int32_t score_q16) {
    if (score_q16 >= 75 * 65536) return 3u;
    if (score_q16 >= 50 * 65536) return 2u;
    if (score_q16 >= 25 * 65536) return 1u;
    return 0u;
}

/* Classify ASCII or UTF-8 Latin-1 Portuguese letter (0=non-letter, 1=consonant, 2=vowel) */
static inline int classify_pt_char(const uint8_t *s, size_t len, size_t *step) {
    uint8_t c = s[0];
    if (c < 0x80u) {
        *step = 1u;
        uint8_t lo = (uint8_t)(c | 0x20u);
        if (lo >= 'a' && lo <= 'z') {
            if (lo == 'a' || lo == 'e' || lo == 'i' || lo == 'o' || lo == 'u') return 2;
            return 1;
        }
        return 0;
    }
    if ((c == 0xC3u) && (len >= 2u) && ((s[1] & 0xC0u) == 0x80u)) {
        uint8_t b = s[1];
        *step = 2u;
        /* Valid UTF-8 C3 80..BF covers Portuguese accented vowels and c-cedilla */
        if (b == 0x87u || b == 0xA7u) return 1; /* Ç / ç */
        if ((b >= 0x80u && b <= 0x83u) || (b >= 0xA0u && b <= 0xA3u) || /* A accents */
            (b >= 0x88u && b <= 0x8Au) || (b >= 0xA8u && b <= 0xAAu) || /* E accents */
            (b == 0x8Du || b == 0xADu) ||                               /* I acute */
            (b >= 0x93u && b <= 0x95u) || (b >= 0xB3u && b <= 0xB5u) || /* O accents */
            (b == 0x9Au || b == 0x9Cu || b == 0xBAu || b == 0xBCu)) {   /* U accents */
            return 2;
        }
        return 0;
    }
    *step = 1u;
    return 0;
}

void rd_analyze_utf8(const uint8_t *text, size_t len, rd_result_t *out) {
    if (!out) return;
    if (!text) len = 0u;
    uint32_t words = 0u, sents = 0u, sylls = 0u, polys = 0u;
    int in_word = 0;
    int prev_vowel = 0;
    uint32_t cur_sylls = 0u;
    int saw_word_since_sent = 0;

    size_t i = 0;
    while (i < len) {
        size_t step = 1u;
        int cls = classify_pt_char(text + i, len - i, &step);
        if (cls > 0) {
            if (!in_word) {
                in_word = 1;
                prev_vowel = 0;
                cur_sylls = 0u;
                ++words;
                saw_word_since_sent = 1;
            }
            if (cls == 2) {
                if (!prev_vowel) ++cur_sylls;
                prev_vowel = 1;
            } else {
                prev_vowel = 0;
            }
        } else {
            if (in_word) {
                uint32_t ws = cur_sylls == 0u ? 1u : cur_sylls;
                sylls += ws;
                if (ws >= 3u) ++polys;
                in_word = 0;
                prev_vowel = 0;
                cur_sylls = 0u;
            }
            uint8_t c = text[i];
            if ((c == '.' || c == '!' || c == '?' || c == ';') && saw_word_since_sent) {
                ++sents;
                saw_word_since_sent = 0;
            }
        }
        i += step;
    }
    if (in_word) {
        uint32_t ws = cur_sylls == 0u ? 1u : cur_sylls;
        sylls += ws;
        if (ws >= 3u) ++polys;
    }
    if (saw_word_since_sent || sents == 0u) ++sents;

    out->words = words;
    out->sentences = sents;
    out->syllables = sylls;
    out->polysyllables = polys;
    out->flesch_pt_q16 = rd_flesch_pt_q16(words, sents, sylls);
    out->band = rd_classify_band_q16(out->flesch_pt_q16);
}
