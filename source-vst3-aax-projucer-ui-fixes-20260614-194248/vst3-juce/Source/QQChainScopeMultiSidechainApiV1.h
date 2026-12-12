/* Public audio-only consumer contract; no JUCE objects, compiler-owned strings,
   file paths, parameter control, or private shared-memory structures in the ABI.
   This header declares an optional export of the SENDER, never of QQ Host. */
#ifndef QQCHAINSCOPE_MULTI_SIDECHAIN_API_V1_H
#define QQCHAINSCOPE_MULTI_SIDECHAIN_API_V1_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct QQCSMultiSourceV1 {
    uint32_t role; /* 1=A, 2=B, 3=C. id is stable on project reload, unique across A/B/C; never a display name. */
    char id[128];
    char label[256]; /* UTF-8, nul-terminated */
} QQCSMultiSourceV1;
typedef struct QQCSMultiSidechainApiV1 {
    uint32_t size, version; /* sizeof(table), 1 */
    /* Control thread. Enumerate only Multi-enabled sources; never turn on a sender by enumerating. */
    uint32_t (*list)(QQCSMultiSourceV1* out, uint32_t capacity);
    /* Control thread. Nonexclusive audio subscription. 0 on absence/ambiguity. */
    void* (*subscribe)(const char* stableId);
    void (*unsubscribe)(void*);
    /* Render thread. Whole exact [projectSample, projectSample+frames), both channels;
       Samples follow the sender plug-in output, including its hidden B/D controls and EQ,
       aligned with the full reported latency. Return 1 only for verified audio in the
       current playback pass. Mono is dual mono.
       If absent, stale, rate mismatch, incomplete, invalid epoch, return 0.
       No blocking, allocation, IO, exceptions or editing sender controls. */
    int32_t (*read)(void*, int64_t projectSample, uint32_t frames, uint32_t sampleRate,
                    float* left, float* right);
    /* Optional tail: only call after testing size through this field. Audio-thread safe.
       Notify a break in this reader's transport (restart, seek, resume after a gap).
       The next read primes a new baseline. Other readers keep their streams. */
    void (*resetReadSession)(void*);
} QQCSMultiSidechainApiV1;
typedef const QQCSMultiSidechainApiV1* (*QQCSGetMultiSidechainApiV1)(void);
/* Optional control-thread export QQChainScope_SetMultiSidechainReceiverV1
   on the module that issued this token. Unidentified legacy tokens remain
   audio-only. Supply stable nonempty ASCII IDs (1..127 bytes), fixed for
   the token's lifetime. Mode: 0 ordinary, 1 LIVE, 2 realtime OFFLOAD,
   3 offline. "qqhost.bridge" in LIVE or realtime OFFLOAD and, since 1.8.39,
   "qqsupercompression" and "qqsupermultibandcompression" in LIVE can request
   1..32768 extra samples. Use zero otherwise. Invalid requests leave state intact.
   Return 1 means accepted; host PDC notification can follow asynchronously.
   Per source the largest active request delays the DAW main output only.
   Every reader still receives the post-control tap at its exact project time. */
typedef int32_t (*QQCSSetMultiSidechainReceiverV1)(void* subscription, const char* productId,
                                                   const char* instanceId, uint32_t mode, uint32_t samples);
/* C export name: QQChainScope_GetMultiSidechainApiV1. Module owns the immutable
   function table; consumers retain an OS module reference for every live tap. */
#ifdef __cplusplus
}
#endif
#endif
