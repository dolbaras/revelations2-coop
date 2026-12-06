/* test_crashlog.c (0.3.6): the crash log's reading of a fault (native/crashlog_logic.h): the game's own failed check (a write to address 0 at exe+16A8 with the exact code bytes), the
 * log-safe text of a Shift-JIS message, the short file name, the exception codes that are logged besides access violations. */
#include <stdio.h>
#include <string.h>

#include "../native/crashlog_logic.h"

static int bad, n;
#define CHECK(c, ...) do { n++; if (!(c)) { bad++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    /* the assert site: mov dword ptr [eax],0x4D2 at exe+16A8 (eax = 0 from the xor at 16A6), a write to address 0; the bytes read at the fault address */
    const unsigned char code[8] = {0xC7, 0x00, 0xD2, 0x04, 0x00, 0x00, 0x81, 0xC4};
    CHECK(cl_is_assert_code(code), "the assert code bytes are not recognised");
    CHECK(cl_is_assert_fault(0x16A8, 1, 0, code), "the game's assert fault is not recognised");
    CHECK(!cl_is_assert_fault(0x16A8, 0, 0, code), "a READ of address 0 at the assert site is not the assert");
    CHECK(!cl_is_assert_fault(0x16A8, 1, 4, code), "a write to address 4 is not the assert (the assert writes address 0)");
    CHECK(!cl_is_assert_fault(0x16A9, 1, 0, code), "another address is not the assert site");
    unsigned char other[8] = {0xC7, 0x00, 0xD2, 0x04, 0x00, 0x01, 0x81, 0xC4};
    CHECK(!cl_is_assert_fault(0x16A8, 1, 0, other), "other code bytes at that address (another build) must not be read as the assert");

    /* the stack layout the decoder assumes: file / line / expression at ESP + 0x398 / +0x39C / +0x3A0 (fault ESP = entry ESP - 0x394; live: the N100 run r036y) */
    CHECK(CL_ASSERT_ESP_FILE == 0x398, "the first argument sits at ESP+0x398 (entry ESP - 0x394 = fault ESP; the file is at entry ESP + 4)");

    char t[64];
    int k = cl_safe_text(t, sizeof t, (const unsigned char *)"mWeapon == nullptr", 40);
    CHECK(k == 18 && !strcmp(t, "mWeapon == nullptr"), "plain text kept: '%s' (%d)", t, k);
    const unsigned char sjis[] = {'a', 0x83, 0x81, 'b', '\\', 0};
    k = cl_safe_text(t, sizeof t, sjis, 8);
    CHECK(!strcmp(t, "a\\x83\\x81b\\x5c"), "non-ASCII bytes and the backslash as \\xNN: '%s'", t);
    k = cl_safe_text(t, 8, (const unsigned char *)"abcdefghij", 10);
    CHECK(k == 7 && t[7] == 0, "the output is cut at cap-1: %d", k);
    k = cl_safe_text(t, 6, sjis, 8);
    CHECK(t[k] == 0 && k < 6, "an escape that does not fit is dropped whole: '%s' (%d)", t, k);
    CHECK(cl_safe_text(t, 0, (const unsigned char *)"x", 1) == 0, "cap 0 writes nothing");

    CHECK(!strcmp(cl_base_name("prog\\bhd\\game\\inventory\\cInventory.cpp"), "cInventory.cpp"), "base name of a backslash path");
    CHECK(!strcmp(cl_base_name("a/b/c.cpp"), "c.cpp"), "base name of a slash path");
    CHECK(!strcmp(cl_base_name("plain.cpp"), "plain.cpp"), "base name without a folder");
    CHECK(!strcmp(cl_base_name(""), ""), "empty name");

    CHECK(cl_is_other_fatal(0xC000001Du), "illegal instruction is logged");
    CHECK(cl_is_other_fatal(0xC0000094u), "divide by zero is logged");
    CHECK(cl_is_other_fatal(0xC00000FDu), "stack overflow is logged");
    CHECK(cl_is_other_fatal(0xC0000374u), "heap corruption is logged");
    CHECK(cl_is_other_fatal(0xC0000409u), "fast fail is logged");
    CHECK(!cl_is_other_fatal(0xC0000005u), "an access violation has its own line");
    CHECK(!cl_is_other_fatal(0xE06D7363u), "a C++ exception (thrown and caught all the time) is not logged");
    CHECK(!cl_is_other_fatal(0x40010006u), "OutputDebugString is not logged");
    CHECK(!cl_is_other_fatal(0x80000003u), "a breakpoint is not logged (debugger checks)");

    printf("test_crashlog: %d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
