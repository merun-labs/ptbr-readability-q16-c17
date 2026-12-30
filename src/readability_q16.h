/* ptbr-readability-q16-c17 — Zero-FP, Division-Free Q16.16 PT-BR Readability (Law 15,263/2025)
 * License: MIT | Author: R. Morbeck (Merun Labs, 2026) | ZND-25
 */
#ifndef READABILITY_Q16_H
#define READABILITY_Q16_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t words;
    uint32_t sentences;
    uint32_t syllables;
    uint32_t polysyllables;
    int32_t  flesch_pt_q16;   /* Q16.16 signed Flesch-PT (Martins et al. 1996), clamped [-100..250] */
    uint8_t  band;            /* 0: Muito Dificil (<25), 1: Dificil (25..50), 2: Facil (50..75), 3: Muito Facil (>=75) */
} rd_result_t;

/* Pure Zero-FP, Zero-DIV, Zero-Malloc TU (src/readability_q16_tu.c) */
uint32_t rd_udiv_q16_nodiv(uint32_t num, uint32_t den);
int32_t  rd_flesch_pt_q16(uint32_t words, uint32_t sentences, uint32_t syllables);
uint8_t  rd_classify_band_q16(int32_t score_q16);
void     rd_analyze_utf8(const uint8_t *text, size_t len, rd_result_t *out);

#ifdef __cplusplus
}
#endif
#endif
