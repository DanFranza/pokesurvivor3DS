// Host-only platform shim. Network and thread primitives are replaced; the
// actual account.cpp request/session code is compiled unchanged otherwise.
#pragma once
#include <cstdint>
#include <cstddef>
using u8 = uint8_t; using u32 = uint32_t; using u64 = uint64_t; using Result = int32_t;
using Thread = void*;
#define U64_MAX UINT64_MAX
#define R_FAILED(x) ((x) < 0)
#define R_SUCCEEDED(x) ((x) >= 0)
#define HTTPC_RESULTCODE_DOWNLOADPENDING 0xd840a02b
enum { HTTPC_METHOD_GET = 1, HTTPC_METHOD_POST = 2 };
Result sslcInit(u32); void sslcExit(); bool onlineNetInit();
Thread threadCreate(void(*)(void*), void*, size_t, int, int, bool);
Result threadJoin(Thread, u64); void threadFree(Thread);
u64 osGetTime();
#include "save_layout.h"
extern Save gSave;
bool saveImport(const Save&);

inline const char* T(const char* s){return s;}
