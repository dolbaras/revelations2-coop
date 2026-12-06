/* crashlog_logic.h (0.3.6): what the crash log says about a fault. Pure logic, tested offline by tests/test_crashlog.c; the exception handler is proxy.c.
 *
 * The game checks its own invariants with an assert function, FUN_00401680(file, line, expression, ...) in the Steam build (the memory image 2026-12-04):
 *     sub esp, 0x380; ... vsnprintf(the message) ...; xor eax, eax (16A6); mov dword ptr [eax], 0x4D2 (16A8): the game ends ITSELF by writing to address 0
 * so every failed check of the game (the demo controller's "pItem != nullptr", cInventory's "mWeapon == nullptr", ...) shows in the mod's log as an AccessViolation (write, address 0) at
 * exe+16A8 with nothing that says WHICH check failed. At the fault ESP = the function's entry ESP - 0x394 (sub esp,0x380 and the 5 words pushed for the formatter, cleaned by the final add esp,0x394), so the three stack
 * arguments sit at ESP+0x398 (file), +0x39C (line), +0x3A0 (expression). The log line prints them (strings only from readable memory, non-ASCII bytes as \xNN: the game's messages are Shift-JIS).
 * Other fatal exception codes (illegal instruction, divide by zero, stack overflow, heap corruption, a fast fail) are not access violations: the handler logs them too. */
#ifndef CRASHLOG_LOGIC_H
#define CRASHLOG_LOGIC_H
#include <stdint.h>
#include <string.h>

#define CL_ASSERT_RVA 0x16A8u         /* the faulting instruction of the game's assert function (image base 0x400000 + 0x16A8) */
#define CL_ASSERT_ESP_FILE 0x398u     /* fault ESP + this = the file name pointer, +4 the line, +8 the expression */

/* the bytes AT the faulting address exe+16A8 (the xor eax,eax before it is at exe+16A6): mov dword ptr [eax], 0x4D2 ; add esp, 0x394 */
static inline int cl_is_assert_code(const unsigned char *c8) { static const unsigned char w[8] = {0xC7, 0x00, 0xD2, 0x04, 0x00, 0x00, 0x81, 0xC4}; return !memcmp(c8, w, 8); }

/* a write to address 0 at the assert site (the code bytes were read there) */
static inline int cl_is_assert_fault(uint32_t rva, int is_write, uint32_t fault_addr, const unsigned char *code8)
{
    return rva == CL_ASSERT_RVA && is_write && fault_addr == 0 && cl_is_assert_code(code8);
}

/* copy a game string into a log-safe one: printable ASCII kept, other bytes \xNN, at most cap-1 output bytes, NUL terminated; returns the output length */
static inline int cl_safe_text(char *out, int cap, const unsigned char *in, int in_n)
{
    static const char hx[] = "0123456789abcdef";
    int o = 0;
    for (int i = 0; i < in_n && in[i]; i++) {
        unsigned char ch = in[i];
        if (ch >= 0x20 && ch < 0x7F && ch != '\\') {
            if (o + 1 >= cap) break;
            out[o++] = (char)ch;
        } else {
            if (o + 4 >= cap) break;
            out[o++] = '\\', out[o++] = 'x', out[o++] = hx[ch >> 4], out[o++] = hx[ch & 15];
        }
    }
    if (cap > 0) out[o] = 0;
    return o;
}

/* a short file name of a game source path ("prog\bhd\game\inventory\cInventory.cpp" -> "cInventory.cpp") */
static inline const char *cl_base_name(const char *path)
{
    const char *b = path;
    for (const char *p = path; *p; p++)
        if (*p == '\\' || *p == '/') b = p + 1;
    return b;
}

/* exception codes that end a process and are NOT access violations (those have their own line): worth a line of the log */
static inline int cl_is_other_fatal(uint32_t code)
{
    switch (code) {
    case 0xC000001Du:   /* EXCEPTION_ILLEGAL_INSTRUCTION */
    case 0xC0000096u:   /* EXCEPTION_PRIV_INSTRUCTION */
    case 0xC0000094u:   /* EXCEPTION_INT_DIVIDE_BY_ZERO */
    case 0xC0000095u:   /* EXCEPTION_INT_OVERFLOW */
    case 0xC00000FDu:   /* EXCEPTION_STACK_OVERFLOW */
    case 0xC0000006u:   /* EXCEPTION_IN_PAGE_ERROR */
    case 0xC0000374u:   /* STATUS_HEAP_CORRUPTION */
    case 0xC0000409u:   /* STATUS_STACK_BUFFER_OVERRUN / fast fail */
        return 1;
    default:
        return 0;
    }
}
#endif
