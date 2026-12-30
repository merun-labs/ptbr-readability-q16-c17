/* ABBA Paired Benchmark + L2 Malformed-UTF8 Fuzz + Legal Corpus Audit for ZND-25 (ISO C17) */
#define _POSIX_C_SOURCE 200809L
#define _CRT_SECURE_NO_WARNINGS
#include "readability_q16.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static uint64_t now_ns(void) {
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (uint64_t)((c.QuadPart * 1000000000ULL) / (uint64_t)freq.QuadPart);
}
static void pin_core2(void) { SetThreadAffinityMask(GetCurrentThread(), (DWORD_PTR)(1ULL << 2)); }
#else
#include <time.h>
static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}
static void pin_core2(void) {}
#endif

static double ref_flesch_fp64(uint32_t w, uint32_t s, uint32_t y) {
    if (w == 0) w = 1;
    if (s == 0) s = 1;
    if (y < w) y = w;
    double v = 248.835 - 1.015 * ((double)w / (double)s) - 84.6 * ((double)y / (double)w);
    if (v < -100.0) v = -100.0;
    if (v > 250.0) v = 250.0;
    return v;
}

static const char *CORPUS[] = {
    "Considerando a imprescindibilidade da observ\xC3\xA2ncia irrestrita aos princ\xC3\xADpios constitucionais da administra\xC3\xA7\xC3\xA3o p\xC3\xBA" "blica, "
    "determina-se, mediante ato normativo superveniente, a obrigatoriedade da apresenta\xC3\xA7\xC3\xA3o circunstanciada de comprovantes "
    "documentais devidamente autenticados perante a autoridade competente no prazo improrrog\xC3\xA1vel estabelecido no regulamento.",
    "Voc\xC3\xAA precisa entregar os documentos no prazo. O pedido pode ser feito pela internet. "
    "Se faltar algum dado, vamos avisar por mensagem. A resposta sai em cinco dias \xC3\xBAteis.",
    "O requerimento administrativo protocolado intempestivamente ser\xC3\xA1 indeferido liminarmente pela unidade instrutora, "
    "ressalvada a hip\xC3\xB3tese de comprova\xC3\xA7\xC3\xA3o inequ\xC3\xADvoca de for\xC3\xA7" "a maior devidamente fundamentada nos autos do procedimento.",
    "Se o pedido chegar fora do prazo, ele n\xC3\xA3o ser\xC3\xA1 aceito. Voc\xC3\xAA pode recorrer se provar um motivo grave. "
    "Envie a prova pelo portal oficial e acompanhe o andamento com seu n\xC3\xBAmero de protocolo.",
    "As disposi\xC3\xA7\xC3\xB5" "es regulamentares concernentes \xC3\xA0 interoperabilidade tecnol\xC3\xB3gica dos sistemas informatizados governamentais "
    "submetem-se \xC3\xA0 auditoria peri\xC3\xB3" "dica de conformidade, rastreabilidade e transpar\xC3\xAAncia administrativa.",
    "Os sistemas do governo devem conversar entre si de forma clara e segura. "
    "Cada etapa precisa de registro simples para que qualquer cidad\xC3\xA3o consiga conferir o resultado."
};

static int run_l2_utf8_and_null_guards(void) {
    rd_result_t r;
    memset(&r, 0, sizeof(r));
    rd_analyze_utf8(NULL, 10u, NULL);
    rd_analyze_utf8(NULL, 10u, &r);
    if (r.words != 0u || r.sentences != 1u) return 0;

    /* Malformed 0xC3 followed immediately by '.' must NOT swallow the period */
    const uint8_t bad_c3[] = "Lei\xC3. Outra frase.";
    rd_analyze_utf8(bad_c3, sizeof(bad_c3) - 1u, &r);
    if (r.sentences != 2u || r.words != 3u) return 0;

    /* L2 10,000-case random malformed UTF-8 stream fuzzer */
    uint64_t rng = 0x25F015263ULL;
    uint8_t fbuf[64];
    int fuzz_ok = 0;
    for (int f = 0; f < 10000; ++f) {
        rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
        size_t flen = (size_t)((rng * 0x2545F4914F6CDD1DULL) % 64ULL);
        for (size_t j = 0; j < flen; ++j) {
            rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
            fbuf[j] = (uint8_t)(rng & 0xFFu);
        }
        rd_analyze_utf8(fbuf, flen, &r);
        if (r.band <= 3u && r.flesch_pt_q16 >= -6553600 && r.flesch_pt_q16 <= 16384000) ++fuzz_ok;
    }
    printf("UTF8_NULL_GUARDS=2/2 FUZZ_L2=%d/10000\n", fuzz_ok);
    return fuzz_ok == 10000;
}

int main(void) {
    pin_core2();
    if (!run_l2_utf8_and_null_guards()) return 1;
    const size_t NC = sizeof(CORPUS) / sizeof(CORPUS[0]);
    uint64_t fnv = 14695981039346656037ULL;
    double max_abs_err = 0.0;
    int doc_band_mismatches = 0;

    for (size_t i = 0; i < NC; ++i) {
        rd_result_t r;
        rd_analyze_utf8((const uint8_t *)CORPUS[i], strlen(CORPUS[i]), &r);
        double fp = ref_flesch_fp64(r.words, r.sentences, r.syllables);
        double qf = (double)r.flesch_pt_q16 / 65536.0;
        double err = fabs(fp - qf);
        if (err > max_abs_err) max_abs_err = err;
        uint8_t fp_band = (fp >= 75.0) ? 3u : (fp >= 50.0 ? 2u : (fp >= 25.0 ? 1u : 0u));
        if (fp_band != r.band) ++doc_band_mismatches;
        fnv ^= (uint64_t)(uint32_t)r.flesch_pt_q16; fnv *= 1099511628211ULL;
        printf("DOC %zu | W=%2u S=%u Y=%3u | Q16=%.4f FP64=%.4f err=%.6f band=%u\n",
               i + 1, r.words, r.sentences, r.syllables, qf, fp, err, r.band);
    }

    /* Exhaustive grid check: 18,000 (W, S, Y) tuples vs FP64 (including band_mismatches inside loop) */
    double grid_max_err = 0.0;
    int32_t grid_max_lsb = 0;
    int grid_band_mismatches = doc_band_mismatches;
    uint32_t grid_n = 0;
    for (uint32_t s = 1; s <= 20; ++s) {
        for (uint32_t w = s; w <= s + 99; ++w) {
            for (uint32_t mult = 10; mult <= 35; mult += 3) {
                uint32_t y = (w * mult) / 10u;
                if (y < w) y = w;
                int32_t q16 = rd_flesch_pt_q16(w, s, y);
                double fp = ref_flesch_fp64(w, s, y);
                int32_t fp_q16 = (int32_t)llround(fp * 65536.0);
                int32_t dlsb = q16 >= fp_q16 ? (q16 - fp_q16) : (fp_q16 - q16);
                if (dlsb > grid_max_lsb) grid_max_lsb = dlsb;
                double e = fabs(fp - (double)q16 / 65536.0);
                if (e > grid_max_err) grid_max_err = e;
                uint8_t q_band = rd_classify_band_q16(q16);
                uint8_t fp_band = (fp >= 75.0) ? 3u : (fp >= 50.0 ? 2u : (fp >= 25.0 ? 1u : 0u));
                if (q_band != fp_band) ++grid_band_mismatches;
                fnv ^= (uint64_t)(uint32_t)q16; fnv *= 1099511628211ULL;
                ++grid_n;
            }
        }
    }
    printf("GRID_AUDIT n=%u max_err=%.6f max_lsb=%d band_mismatches=%d fnv64=0x%016llx\n",
           grid_n, grid_max_err, grid_max_lsb, grid_band_mismatches, (unsigned long long)fnv);

    enum { RING = 2048, PASSES = 200, R = 15 };
    uint32_t W[RING], S[RING], Y[RING];
    uint32_t rng = 0x15263u;
    for (int i = 0; i < RING; ++i) {
        rng = rng * 1664525u + 1013904223u;
        S[i] = 1u + (rng % 40u);
        rng = rng * 1664525u + 1013904223u;
        W[i] = S[i] + (rng % 800u);
        rng = rng * 1664525u + 1013904223u;
        Y[i] = W[i] + (rng % (W[i] * 2u + 1u));
    }

    volatile uint64_t sink = 0;
    for (int r = 0; r < R; ++r) {
        uint64_t t0, t1, a1, b1, b2, a2;
        uint64_t acc = 0;
        t0 = now_ns();
        for (int p = 0; p < PASSES; ++p) for (int i = 0; i < RING; ++i) acc += (uint64_t)(int64_t)llround(ref_flesch_fp64(W[i], S[i], Y[i]) * 65536.0);
        t1 = now_ns(); a1 = t1 - t0; sink ^= acc;

        acc = 0;
        t0 = now_ns();
        for (int p = 0; p < PASSES; ++p) for (int i = 0; i < RING; ++i) acc += (uint64_t)(uint32_t)rd_flesch_pt_q16(W[i], S[i], Y[i]);
        t1 = now_ns(); b1 = t1 - t0; sink ^= acc;

        acc = 0;
        t0 = now_ns();
        for (int p = 0; p < PASSES; ++p) for (int i = 0; i < RING; ++i) acc += (uint64_t)(uint32_t)rd_flesch_pt_q16(W[i], S[i], Y[i]);
        t1 = now_ns(); b2 = t1 - t0; sink ^= acc;

        acc = 0;
        t0 = now_ns();
        for (int p = 0; p < PASSES; ++p) for (int i = 0; i < RING; ++i) acc += (uint64_t)(int64_t)llround(ref_flesch_fp64(W[i], S[i], Y[i]) * 65536.0);
        t1 = now_ns(); a2 = t1 - t0; sink ^= acc;

        double base_ns = (double)(a1 + a2) / (2.0 * (double)PASSES * (double)RING);
        double cand_ns = (double)(b1 + b2) / (2.0 * (double)PASSES * (double)RING);
        printf("ABBA r=%02d base_ns=%.2f cand_ns=%.2f ratio=%.4f\n", r + 1, base_ns, cand_ns, base_ns / cand_ns);
    }
    printf("SINK=0x%016llx\n", (unsigned long long)sink);
    return 0;
}
