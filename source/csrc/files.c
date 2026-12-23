/* Reads this mod's own files, and takes memory for the Wardrobe, from Windows. */
#include "wardrobe.h"

/* The plugin's place in memory (link.ld), and what patches of its import table name. */
extern const char image_base[];
extern uint32_t (*imp_GetModuleFileNameW)(void* module, uint16_t* name, uint32_t size);
extern void* (*imp_CreateFileW)(const uint16_t* name, uint32_t access, uint32_t share, void* safety, uint32_t how, uint32_t flags, void* like);
extern uint32_t (*imp_GetFileSize)(void* file, uint32_t* high);
extern int32_t (*imp_ReadFile)(void* file, void* to, uint32_t size, uint32_t* done, void* later);
extern int32_t (*imp_CloseHandle)(void* file);
extern void* (*imp_VirtualAlloc)(void* at, uint64_t size, uint32_t kind, uint32_t protect);

void* room(uint32_t size) { return imp_VirtualAlloc(0, size, 0x3000, 4); } /* reserved and there, to read and write */

void* file_read(const char* path, uint32_t* size) {
    static uint16_t name[1024];
    uint32_t n = imp_GetModuleFileNameW((void*)image_base, name, 800), done = 0;
    void *file, *data = 0;
    *size = 0;
    if (!n || n >= 800) return 0;
    /* The plugin is in lib/windows-x86_64 of the mod's folder. */
    for (int up = 0; up < 3; up++) {
        while (n && name[n - 1] != '\\' && name[n - 1] != '/') n--;
        if (n) n--;
    }
    if (!n) return 0;
    name[n++] = '\\';
    for (; *path && n < 1023; path++) name[n++] = *path == '/' ? '\\' : (uint8_t)*path;
    name[n] = 0;
    file = imp_CreateFileW(name, 0x80000000u, 1, 0, 3, 0x80, 0); /* to read; it must be there */
    if (file == (void*)-1) return 0;
    n = imp_GetFileSize(file, 0);
    if (n && n < 0x10000000u) data = room(n);
    if (data && (!imp_ReadFile(file, data, n, &done, 0) || done != n)) data = 0;
    imp_CloseHandle(file);
    if (data) *size = n;
    return data;
}
