#ifndef BASE_THREAD_CTX_H
#define BASE_THREAD_CTX_H

#include "base_arena.h"

typedef struct TCTX TCTX;
struct TCTX {
	Arena *scratch_arenas[2];
	b32 is_main_thread;
};

TCTX TCTXAlloc(void);
void TCTXRelease(TCTX *tctx);
void SetTCTX(TCTX *tctx);
TCTX *GetTCTX(void);
b32 IsMainThread(void);
Temp ScratchBegin(Arena **conflicts, u64 conflict_count);
#define ScratchEnd(temp) TempEnd(temp)

#endif // BASE_THREAD_CTX_H
