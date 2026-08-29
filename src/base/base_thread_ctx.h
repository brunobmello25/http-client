#ifndef BASE_THREAD_CTX_H
#define BASE_THREAD_CTX_H

#include "base_arena.h"

typedef struct TCTX TCTX;
struct TCTX {
	Arena *scratch_arenas[2];
	b32 is_main_thread;
};

root_function TCTX TCTXAlloc(void);
root_function void TCTXRelease(TCTX *tctx);
root_function void SetTCTX(TCTX *tctx);
root_function TCTX *GetTCTX(void);
root_function b32 IsMainThread(void);
root_function Temp ScratchBegin(Arena **conflicts, u64 conflict_count);
#define ScratchEnd(temp) TempEnd(temp)

#endif // BASE_THREAD_CTX_H
