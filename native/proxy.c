/*
 * dinput8.dll proxy for Resident Evil Revelations 2 (Steam build 3658995, 32-bit, SteamDRM-wrapped; other builds by native/exe_variants.h).
 *
 * Placed next to rerev2.exe it forwards DirectInput8Create and installs the mod. The exe on disk is never
 * modified and nothing here touches the Steam stub: this DLL is loaded by the exe's own import table (the Windows
 * loader maps it before the stub's entry point runs), we only patch import slots / COM vtables, and game code is
 * touched only after the stub finished (r2_text_decrypted() says when; first DirectInput8Create / first Present).
 *
 *   REV2_LOG=<file>   the mod's log (default rev2_coop.log next to the exe, rotated at start: rev2_coop.1..4.log;
 *                     a set REV2_LOG is appended to and never rotated)
 *   REV2_ANYEXE=1     install the hooks on an exe that is not in native/exe_variants.h (lab only)
 * Which exe runs the mod: native/gate_logic.h (the table of exe_variants.h, else the consent file coop\anyexe.txt the installer writes for exactly that SHA-256).
 *   REV2_MULTI=1      a second copy of the game on one PC (TEST copies only): the single-instance mutex gets a per-process name
 * Chain rule: a file dinput8_real.dll next to this DLL (a dinput8 wrapper the player renamed) is loaded instead of the system dinput8.dll
 * and gets the forwarded calls; never an Ultimate ASI Loader (it closes the game under that name; the installer runs it as winmm.dll) and
 * never a copy of this mod (chain_logic.h).
 */
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "r2.h"
#include "testbox_logic.h"
#include "chain_logic.h"
#include "gate_logic.h"
#include "crashlog_logic.h"

typedef HRESULT (WINAPI *DirectInput8Create_t)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static DirectInput8Create_t real_DirectInput8Create;
static char log_path[MAX_PATH];
static CRITICAL_SECTION log_lock;
static int exe_ok;
static char exe_sha[65];
static const char *exe_name = "";
static int exe_caveat;

void r2_log(const char *fmt, ...)
{
    if (!log_path[0])
        return;
    EnterCriticalSection(&log_lock);
    FILE *f = fopen(log_path, "a");
    if (f) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        fprintf(f, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        va_list ap;
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
        fputc('\n', f);
        fclose(f);
    }
    LeaveCriticalSection(&log_lock);
}

int r2_env(const char *name, char *out, int size)
{
    DWORD n = GetEnvironmentVariableA(name, out, (DWORD)size);
    if (n == 0 || n >= (DWORD)size) {
        out[0] = 0;
        return 0;
    }
    return 1;
}

static int pass_through;
int r2_pass(void) { return pass_through; }
int r2_exe_ok(void) { return exe_ok; }
const char *r2_exe_sha(void) { return exe_sha; }
const char *r2_exe_name(void) { return exe_name; }
int r2_exe_caveat(void) { return exe_caveat; }

int r2_safe_read(const void *addr, void *out, unsigned size)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), addr, out, size, &got) && got == size;
}

/* ---- SHA-256 (the gate must not depend on bcrypt/advapi32 being loaded while the loader lock is held) ---- */
typedef struct { unsigned h[8]; unsigned long long len; unsigned char buf[64]; unsigned n; } sha_t;
static const unsigned K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha_block(sha_t *s, const unsigned char *p)
{
    unsigned w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++)
        w[i] = (unsigned)p[4 * i] << 24 | (unsigned)p[4 * i + 1] << 16 | (unsigned)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        unsigned s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        unsigned s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4], f = s->h[5], g = s->h[6], h = s->h[7];
    for (int i = 0; i < 64; i++) {
        unsigned t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        unsigned t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + t2;
    }
    s->h[0] += a, s->h[1] += b, s->h[2] += c, s->h[3] += d, s->h[4] += e, s->h[5] += f, s->h[6] += g, s->h[7] += h;
}

static void sha_init(sha_t *s)
{
    static const unsigned iv[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->h, iv, sizeof iv);
    s->len = 0, s->n = 0;
}

static void sha_update(sha_t *s, const unsigned char *p, unsigned long n)
{
    s->len += n;
    while (n) {
        unsigned take = 64 - s->n < n ? 64 - s->n : (unsigned)n;
        if (s->n == 0 && n >= 64) {
            sha_block(s, p);
            p += 64, n -= 64;
            continue;
        }
        memcpy(s->buf + s->n, p, take);
        s->n += take, p += take, n -= take;
        if (s->n == 64)
            sha_block(s, s->buf), s->n = 0;
    }
}

static void sha_final(sha_t *s, char *hex)
{
    unsigned long long bits = s->len * 8;
    unsigned char pad[72] = {0x80};
    unsigned padlen = (s->n < 56 ? 56 : 120) - s->n;
    for (int i = 0; i < 8; i++)
        pad[padlen + i] = (unsigned char)(bits >> (56 - 8 * i));
    sha_update(s, pad, padlen + 8);
    for (int i = 0; i < 8; i++)
        sprintf(hex + 8 * i, "%08x", s->h[i]);
}

static int hash_exe(char *hex)
{
    char path[MAX_PATH];
    static unsigned char buf[1 << 16];
    if (!GetModuleFileNameA(NULL, path, MAX_PATH))
        return 0;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return 0;
    sha_t s;
    sha_init(&s);
    DWORD got;
    while (ReadFile(f, buf, sizeof buf, &got, NULL) && got)
        sha_update(&s, buf, got);
    CloseHandle(f);
    sha_final(&s, hex);
    return 1;
}

/* ---- import table patching (with a table of what we patched: the stub/game may rewrite slots) ---- */
static struct { void **slot; void *hook; const char *dll, *func; } patched[64];
static int n_patched;

void *r2_patch_iat(const char *dll, const char *func, void *hook)
{
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return NULL;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir.VirtualAddress); d->Name; d++) {
        if (_stricmp((const char *)(base + d->Name), dll) != 0)
            continue;
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        void **slots = (void **)(base + d->FirstThunk);
        for (int i = 0; names[i].u1.AddressOfData; i++) {
            if (IMAGE_SNAP_BY_ORDINAL(names[i].u1.Ordinal)) {   /* "#2" asks for ordinal 2 (xinput1_3 is imported by ordinal) */
                if (func[0] != '#' || (unsigned)atoi(func + 1) != IMAGE_ORDINAL(names[i].u1.Ordinal))
                    continue;
            } else {
                IMAGE_IMPORT_BY_NAME *ibn = (IMAGE_IMPORT_BY_NAME *)(base + names[i].u1.AddressOfData);
                if (func[0] == '#' || strcmp((const char *)ibn->Name, func) != 0)
                    continue;
            }
            DWORD old;
            if (!VirtualProtect(&slots[i], sizeof(void *), PAGE_READWRITE, &old))
                return NULL;
            void *orig = slots[i];
            slots[i] = hook;
            VirtualProtect(&slots[i], sizeof(void *), old, &old);
            if (n_patched < 64)
                patched[n_patched].slot = &slots[i], patched[n_patched].hook = hook, patched[n_patched].dll = dll,
                patched[n_patched++].func = func;
            return orig;
        }
    }
    r2_log("import %s!%s not found in the exe", dll, func);
    return NULL;
}

void r2_iat_check(const char *when)
{
    int ok = 0, changed = 0;
    for (int i = 0; i < n_patched; i++) {
        if (*patched[i].slot == patched[i].hook) {
            ok++;
            continue;
        }
        changed++;
        r2_log("iat(%s): %s!%s slot changed to %p (hook %p)", when, patched[i].dll, patched[i].func, *patched[i].slot,
               patched[i].hook);
    }
    r2_log("iat(%s): %d of %d patched import slots intact, %d changed", when, ok, n_patched, changed);
}

void *r2_patch_vtable(void *obj, int index, void *hook)
{
    void **vt = *(void ***)obj;
    DWORD old;
    if (vt[index] == hook || !VirtualProtect(&vt[index], sizeof(void *), PAGE_READWRITE, &old))
        return NULL;
    void *orig = vt[index];
    vt[index] = hook;
    VirtualProtect(&vt[index], sizeof(void *), old, &old);
    return orig;
}

/* ---- is the stub done? .text is encrypted until the Steam stub ran: measure bytes of a sample in its middle ---- */
static int text_sample(double *zero, double *x8b)
{
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (memcmp(sec->Name, ".text", 5) != 0 || sec->Misc.VirtualSize < 0x20000)
            continue;
        const unsigned char *p = base + sec->VirtualAddress + sec->Misc.VirtualSize / 2;
        static unsigned char copy[65536];
        if (!r2_safe_read(p, copy, sizeof copy))
            return 0;
        unsigned nz = 0, n8 = 0;
        for (unsigned k = 0; k < sizeof copy; k++)
            nz += copy[k] == 0, n8 += copy[k] == 0x8b;
        *zero = nz * 100.0 / sizeof copy, *x8b = n8 * 100.0 / sizeof copy;
        return 1;
    }
    return 0;
}

int r2_text_decrypted(void)
{
    double z, e;
    return text_sample(&z, &e) && z > 3.0 && e > 2.0;   /* code: ~12% zeros, ~6% 0x8B; random bytes: 0.4% each */
}

void r2_text_state(char *out, int size)
{
    double z, e;
    if (text_sample(&z, &e))
        snprintf(out, size, ".text sample: %.1f%% zero bytes, %.1f%% 0x8B -> %s", z, e, z > 3.0 && e > 2.0 ? "code" : "encrypted");
    else
        snprintf(out, size, ".text sample unreadable");
}

/* ---- crash log ---- */
static LONG CALLBACK log_access_violation(EXCEPTION_POINTERS *x)
{
    static LONG seen;
    EXCEPTION_RECORD *r = x->ExceptionRecord;
    CONTEXT *c = x->ContextRecord;
    BYTE *exe = (BYTE *)GetModuleHandleA(NULL);
    if (cl_is_other_fatal(r->ExceptionCode)) {   /* 0.3.6: a crash that is not an access violation (illegal instruction, divide by zero, stack overflow, heap corruption, fast fail) left no line at all */
        static LONG seen_other;
        if (InterlockedIncrement(&seen_other) <= 4)
            r2_log("fatal exception %08lx at %p (exe+%lx, thread %lu, process %lu)", (unsigned long)r->ExceptionCode, r->ExceptionAddress, (unsigned long)((BYTE *)r->ExceptionAddress - exe), GetCurrentThreadId(), GetCurrentProcessId());
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || InterlockedIncrement(&seen) > 6)
        return EXCEPTION_CONTINUE_SEARCH;
    r2_log("AccessViolation at %p (exe+%lx) %s %p eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx",
           r->ExceptionAddress, (unsigned long)((BYTE *)r->ExceptionAddress - exe), r->ExceptionInformation[0] ? "write" : "read",
           (void *)r->ExceptionInformation[1], c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    {   /* 0.3.6: the game ends itself on a failed check of its own by writing to address 0 (crashlog_logic.h): say WHICH check */
        unsigned char code8[8];
        if (r2_safe_read(r->ExceptionAddress, code8, 8) &&
            cl_is_assert_fault((uint32_t)((BYTE *)r->ExceptionAddress - exe), (int)r->ExceptionInformation[0], (uint32_t)r->ExceptionInformation[1], code8)) {
            unsigned a3[3] = {0, 0, 0};
            unsigned char fb[160], eb[160];
            char ft[700], et[700];
            memset(fb, 0, sizeof fb), memset(eb, 0, sizeof eb);
            if (r2_safe_read((const void *)(c->Esp + CL_ASSERT_ESP_FILE), a3, 12)) {
                for (int k = 0; k < 160; k++)
                    if (!r2_safe_read((const void *)(a3[0] + (unsigned)k), fb + k, 1) || !fb[k]) break;
                for (int k = 0; k < 160; k++)
                    if (!r2_safe_read((const void *)(a3[2] + (unsigned)k), eb + k, 1) || !eb[k]) break;
            }
            cl_safe_text(ft, sizeof ft, (const unsigned char *)cl_base_name((const char *)fb), 159), cl_safe_text(et, sizeof et, eb, 159);   /* the short file name first: the backslashes of the path would be escaped */
            r2_log("  THE GAME'S OWN CHECK FAILED (it ends the game by writing to address 0): \"%s\" at %s line %u", et, ft, a3[1]);
        }
    }
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    DWORD lo = (DWORD)exe, hi = lo + nt->OptionalHeader.SizeOfImage;
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    int n = 0;
    {   /* 0.3.5: which thread, and the return chain through ANY module (a fault inside steamclient.dll printed no frame: the callers were in this DLL, not the exe) */
        r2_log("  crashing thread %lu (stack %p .. %p), process %lu", GetCurrentThreadId(), (void *)c->Esp, tib->StackBase, GetCurrentProcessId());
        int m = 0, first = 0;
        HMODULE faultmod = NULL;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)r->ExceptionAddress, &faultmod);
        for (DWORD *q = (DWORD *)c->Esp; q < (DWORD *)tib->StackBase && m < 40; q++) {
            DWORD a = 0;
            if (!r2_safe_read(q, &a, 4) || a < 0x10000)
                continue;
            MEMORY_BASIC_INFORMATION mbi;
            if (!VirtualQuery((const void *)a, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
                !(mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
                continue;
            unsigned char pre[8];
            if (!r2_safe_read((const void *)(a - 8), pre, 8))
                continue;
            if (!(pre[3] == 0xE8 || (pre[6] == 0xFF && (pre[7] & 0x38) == 0x10) || (pre[5] == 0xFF && (pre[6] & 0x38) == 0x10) || (pre[2] == 0xFF && (pre[3] & 0x38) == 0x10)))
                continue;
            HMODULE hm = NULL;
            char mn[MAX_PATH] = "?";
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a, &hm) && hm)
                GetModuleFileNameA(hm, mn, sizeof mn);
            const char *b = strrchr(mn, 92);
            r2_log("  frame [esp+%04x] %08lx %s+%lx%s", (unsigned)((BYTE *)q - (BYTE *)c->Esp), (unsigned long)a, b ? b + 1 : mn, (unsigned long)(a - (DWORD)hm),
                   hm && hm != faultmod && !first ? "  <== first caller outside the faulting module" : "");
            if (hm && hm != faultmod)
                first = 1;
            m++;
        }
    }
    for (DWORD *q = (DWORD *)c->Esp; q < (DWORD *)tib->StackBase && n < 24; q++) {
        DWORD a = *q;
        const unsigned char *p = (const unsigned char *)a;
        if (a < lo + 0x1006 || a >= hi)
            continue;
        if (p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) || (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10) ||
            (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10)) {
            r2_log("  [esp+%04x] %08lx (exe+%lx)", (unsigned)((BYTE *)q - (BYTE *)c->Esp), (unsigned long)a, (unsigned long)(a - lo));
            n++;
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/* The game's own exits: code and caller in the log, so a start that ends without a word shows where it decided to. */
typedef void (WINAPI *ExitProcess_t)(UINT);
static ExitProcess_t real_ExitProcess;

void (*r2_on_exit)(void);   /* set by steam_install: closes the co-op session while Steam is still there (0.3.5) */

static void WINAPI hook_ExitProcess(UINT code)
{
    if (r2_on_exit)
        r2_on_exit();
    r2_log("ExitProcess(%u) on thread %lu, caller %p (exe+%lx)", code, GetCurrentThreadId(), __builtin_return_address(0),
           (unsigned long)((BYTE *)__builtin_return_address(0) - (BYTE *)GetModuleHandleA(NULL)));
    real_ExitProcess(code);
}

/* REV2_MULTI=1 (TEST copies only, never set for players): the game's single-instance check (FUN_00C756F0 from WinMain, CreateMutexA "sBioMain" + ERROR_ALREADY_EXISTS ->
 * exit 1, see testbox_logic.h) is passed by a per-process name for that one mutex. The hook rides on the exe's import slot of CreateMutexA (0x0123F250), patched in DllMain
 * like ExitProcess (the stub leaves the patched slots alone: "32 of 32 patched import slots intact" in every log). */
typedef HANDLE (WINAPI *CreateMutexA_t)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
static CreateMutexA_t real_CreateMutexA;

static HANDLE WINAPI hook_CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL own, LPCSTR name)
{
    char u[64];
    if (testbox_multi_mutex_name(name, GetCurrentProcessId(), u, sizeof u)) {
        r2_log("multi: CreateMutexA(\"%s\") renamed to \"%s\" (REV2_MULTI=1, caller exe+%lx)", name, u,
               (unsigned long)((BYTE *)__builtin_return_address(0) - (BYTE *)GetModuleHandleA(NULL)));
        name = u;
    }
    return real_CreateMutexA(sa, own, name);
}

/* ---- log rotation (default log only): rev2_coop.log + .1 .. .4; a previous log under 4 KB is dropped ---- */
#define LOG_KEEP 5
static void log_rotate(const char *path)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &a))
        return;
    if (a.nFileSizeHigh == 0 && a.nFileSizeLow < 4096) {
        DeleteFileA(path);
        return;
    }
    size_t len = strlen(path);
    if (len < 5 || len + 4 >= MAX_PATH)
        return;
    char stem[MAX_PATH], from[MAX_PATH], to[MAX_PATH];
    memcpy(stem, path, len - 4);
    stem[len - 4] = 0;
    snprintf(to, sizeof to, "%s.%d.log", stem, LOG_KEEP - 1);
    DeleteFileA(to);
    for (int i = LOG_KEEP - 2; i >= 0; i--) {
        if (i == 0)
            snprintf(from, sizeof from, "%s", path);
        else
            snprintf(from, sizeof from, "%s.%d.log", stem, i);
        snprintf(to, sizeof to, "%s.%d.log", stem, i + 1);
        MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING);
    }
}

/* What a dinput8_real.dll beside us is (chain_logic.h), from its bytes: read with plain file calls (we are inside DllMain under the loader lock), nothing of it runs. */
static int judge_chain_file(const char *path)
{
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return CHAIN_LOAD;   /* (LoadLibrary says why) */
    LARGE_INTEGER size;
    int verdict = CHAIN_LOAD;
    if (GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart < (64 << 20)) {
        DWORD n = (DWORD)size.QuadPart, got = 0;
        unsigned char *buf = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, n);
        if (buf) {
            if (ReadFile(f, buf, n, &got, NULL) && got == n)
                verdict = chain_judge(buf, n, "RE Revelations 2 co-op proxy");
            HeapFree(GetProcessHeap(), 0, buf);
        }
    }
    CloseHandle(f);
    return verdict;
}

/* The DLL that gets the forwarded call: dinput8_real.dll beside us (chain rule), else the system one. */
static void load_real_dinput8(HINSTANCE self)
{
    char path[MAX_PATH];
    HMODULE h = NULL;
    DWORD n = GetModuleFileNameA(self, path, MAX_PATH);
    char *slash = strrchr(path, '\\');
    if (n && slash && slash - path + 18 < MAX_PATH) {
        strcpy(slash + 1, "dinput8_real.dll");
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
            int verdict = judge_chain_file(path);
            if (verdict == CHAIN_SKIP_UAL)
                r2_log("chain: dinput8_real.dll is an Ultimate ASI Loader: not loaded (under that name it shows \"This library isn't supported.\" "
                       "and closes the game); the co-op installer runs such a loader as winmm.dll. Forwarding to the system dinput8.dll");
            else if (verdict == CHAIN_SKIP_COOP)
                r2_log("chain: dinput8_real.dll is a copy of this mod: not loaded (it would forward to itself). Forwarding to the system dinput8.dll");
            else {
                h = LoadLibraryA(path);
                r2_log("chain: dinput8_real.dll %s", h ? "loaded" : "FAILED to load");
            }
        }
    }
    if (!h) {
        UINT m = GetSystemDirectoryA(path, MAX_PATH);
        if (m == 0 || m + 13 >= MAX_PATH)
            return;
        strcpy(path + m, "\\dinput8.dll");
        h = LoadLibraryA(path);
    }
    if (h)
        real_DirectInput8Create = (DirectInput8Create_t)GetProcAddress(h, "DirectInput8Create");
}

/* coop\anyexe.txt next to the exe: the installer wrote it after the player said "install anyway" for a build that is not in the table (plain file calls: DllMain, loader lock). */
static size_t read_consent(char *out, size_t size)
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    char *slash = strrchr(path, '\\');
    out[0] = 0;
    if (!n || !slash || slash - path + 16 >= MAX_PATH)
        return 0;
    strcpy(slash + 1, "coop\\anyexe.txt");
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return 0;
    DWORD got = 0;
    BOOL ok = ReadFile(f, out, (DWORD)(size - 1), &got, NULL);
    CloseHandle(f);
    if (!ok)
        return 0;
    out[got] = 0;
    return got;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        InitializeCriticalSection(&log_lock);
        if (!r2_env("REV2_LOG", log_path, MAX_PATH)) {
            DWORD n = GetModuleFileNameA(NULL, log_path, MAX_PATH);
            char *slash = strrchr(log_path, '\\');
            if (n && slash && slash - log_path + 16 < MAX_PATH) {
                strcpy(slash + 1, "rev2_coop.log");
                log_rotate(log_path);
            } else
                log_path[0] = 0;
        }
        r2_log("RE Revelations 2 co-op proxy %s loaded (pid %lu), before the Steam stub runs", R2_VERSION, GetCurrentProcessId());
        char st[160];
        r2_text_state(st, sizeof st);
        r2_log("at load: %s", st);
        load_real_dinput8(inst);
        AddVectoredExceptionHandler(1, log_access_violation);
        real_ExitProcess = (ExitProcess_t)r2_patch_iat("KERNEL32.dll", "ExitProcess", (void *)hook_ExitProcess);
        char v[8];
        if (r2_env("REV2_MULTI", v, sizeof v) && v[0] == '1') {
            real_CreateMutexA = (CreateMutexA_t)r2_patch_iat("KERNEL32.dll", "CreateMutexA", (void *)hook_CreateMutexA);
            r2_log("multi: REV2_MULTI=1, CreateMutexA hook %s", real_CreateMutexA ? "installed" : "NOT installed (import not found)");
        }
        if (!hash_exe(exe_sha))
            exe_sha[0] = 0;
        {
            /* The gate (0.3.3): the table of known builds (exe_variants.h), else the player's consent for exactly this hash (coop\anyexe.txt, written by the installer), else the lab switch. */
            char consent[512];
            size_t cn = read_consent(consent, sizeof consent);
            char lab[8];
            int lab_any = r2_env("REV2_ANYEXE", lab, sizeof lab) && lab[0] == '1';
            gate_t gt = gate_decide(exe_sha, consent, cn, lab_any);
            exe_ok = gt.mode != GATE_OFF;
            if (gt.mode == GATE_TABLE)
                r2_log("gate: exe sha256 %s -> %s (%s)%s", exe_sha, gt.variant->name, gt.variant->kind,
                       gt.variant->caveat ? ": not the build the mod was made on, a licensed copy is recommended and stable work is not guaranteed" : "");
            else if (gt.mode == GATE_CONSENT)
                r2_log("gate: unknown exe sha256 %s run by consent (coop\\anyexe.txt names this hash): the hooks check their own bytes and stay off where they differ", exe_sha);
            else if (gt.mode == GATE_LAB)
                r2_log("gate: exe sha256 %s, REV2_ANYEXE=1: hooks installed on an unsupported exe", exe_sha[0] ? exe_sha : "(unreadable)");
            else
                r2_log("gate: exe sha256 %s -> %s, forwarding only", exe_sha[0] ? exe_sha : "(unreadable)",
                       gt.variant ? "known build, switched off in the table" : "UNSUPPORTED (not in the table, no consent recorded)");
            exe_name = gt.variant ? gt.variant->name : gt.mode == GATE_CONSENT ? "unknown build, by consent" : gt.mode == GATE_LAB ? "unknown build, lab" : "";
            exe_caveat = gt.mode == GATE_CONSENT || gt.mode == GATE_LAB || (gt.variant && gt.variant->caveat);
        }
        if (exe_ok) {
            pass_through = r2_env("REV2_PASS", v, sizeof v) && v[0] == '1';
            if (pass_through)
                r2_log("REV2_PASS=1: pass-through (window placement, Present counter and console only)");
            testmode_install();
            d3d_install();
            if (!pass_through) {
                steam_install();
                diag_install();
            }
            net_install();
            console_install();
            mute_install();
        }
    }
    return TRUE;
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE inst, DWORD ver, REFIID riid, LPVOID *out, LPUNKNOWN outer)
{
    static LONG first;
    if (InterlockedIncrement(&first) == 1) {
        /* The game itself calls this, so its stub is done: nothing in .text is encrypted any more. */
        char st[160];
        r2_text_state(st, sizeof st);
        r2_log("first DirectInput8Create (the game's own start-up code is running): %s", st);
        r2_iat_check("first DirectInput8Create");
    }
    if (!real_DirectInput8Create)
        return E_FAIL;
    HRESULT hr = real_DirectInput8Create(inst, ver, riid, out, outer);
    if (SUCCEEDED(hr) && out && exe_ok)
        testmode_wrap_dinput(*out);
    return hr;
}
