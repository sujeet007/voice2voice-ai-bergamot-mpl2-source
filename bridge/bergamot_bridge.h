#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct V2VBergamotHandle V2VBergamotHandle;

/** Validates model.*.intgemm.alphas.bin, vocab.*.spm, and lex.*.s2t.bin in a pack directory. */
int v2v_bergamot_validate_dir(
    const char* pack_dir,
    const char* pair_tag,
    uint64_t* out_total_bytes,
    char* err_buf,
    size_t err_cap);

/** Loads reusable zh->en and en->hi TranslationModel instances once per session. */
V2VBergamotHandle* v2v_bergamot_create(
    const char* zhen_dir,
    const char* enhi_dir,
    char* err_buf,
    size_t err_cap);

/** Dual-hop zh -> en -> hi translation via Bergamot BlockingService::pivotMultiple. */
int v2v_bergamot_translate_zh_hi(
    V2VBergamotHandle* handle,
    const char* zh_text,
    char* out_buf,
    size_t out_cap,
    char* err_buf,
    size_t err_cap);

/** Single-hop translation (hop_index 0 = zh->en, 1 = en->hi). */
int v2v_bergamot_translate_hop(
    V2VBergamotHandle* handle,
    int hop_index,
    const char* input_text,
    char* out_buf,
    size_t out_cap,
    char* err_buf,
    size_t err_cap);

void v2v_bergamot_destroy(V2VBergamotHandle* handle);

const char* v2v_bergamot_version(void);

#ifdef __cplusplus
}
#endif
