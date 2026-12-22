#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "model.h"
#include "error.h"
#include "util.h"

static int passCount = 0;
static int failCount = 0;

static void check(int ok, const char* name) {
    if (ok) {
        passCount++;
        printf("PASS %s\n", name);
    } else {
        failCount++;
        printf("FAIL %s\n", name);
    }
}

static void checkDate(const char* text, int expected, const char* name) {
    int actual = isValidDate(text);
    if (actual != expected) {
        printf("  data=[%s] expected=%d actual=%d\n",
            text ? text : "(null)", expected, actual);
    }
    check(actual == expected, name);
}

static void checkDateTime(const char* text, int expected, const char* name) {
    int actual = isValidDateTime(text);
    if (actual != expected) {
        printf("  data=[%s] expected=%d actual=%d\n",
            text ? text : "(null)", expected, actual);
    }
    check(actual == expected, name);
}

int main(void) {
    checkDate("2026-12-22", 1, "D01 normal date");
    checkDate("2024-02-29", 1, "D02 leap year 2024-02-29");
    checkDate("2025-02-29", 0, "D03 non-leap 2025-02-29");
    checkDate("2000-02-29", 1, "D04 2000 divisible by 400");
    checkDate("1900-02-29", 0, "D05 1900 divisible by 100 not 400");
    checkDate("2026-04-31", 0, "D06 April 31 invalid");
    checkDate("2026-04-30", 1, "D07 April 30 valid");
    checkDate("2026-13-01", 0, "D08 month 13 invalid");
    checkDate("2026-00-10", 0, "D09 month 00 invalid");
    checkDate("2026-01-32", 0, "D10 day 32 invalid");
    checkDate("2026-12-31", 1, "D11 Dec 31 valid");
    checkDate("2026-1-01", 0, "D12 short month invalid");
    checkDate("2026-12-2", 0, "D13 short day invalid");
    checkDate("2026/12/22", 0, "D14 wrong separator");
    checkDate("2026-12-22 ", 0, "D15 trailing space");
    checkDate("", 0, "D16 empty");
    checkDate(NULL, 0, "D17 NULL");
    checkDate("2026-02-30", 0, "D18 Feb 30 invalid");
    checkDate("2026-02-28", 1, "D19 Feb 28 valid");

    checkDateTime("2026-12-22 13:45:00", 1, "T01 normal datetime");
    checkDateTime("2026-12-22 00:00:00", 1, "T02 midnight");
    checkDateTime("2024-02-29 23:59:59", 1, "T03 leap day end of day");
    checkDateTime("2025-02-29 12:00:00", 0, "T04 non-leap Feb 29");
    checkDateTime("2026-12-22 24:00:00", 0, "T05 hour 24 invalid");
    checkDateTime("2026-12-22 23:60:00", 0, "T06 minute 60 invalid");
    checkDateTime("2026-12-22 23:59:60", 0, "T07 second 60 invalid");
    checkDateTime("2026-12-22 13:45:0", 0, "T08 short second");
    checkDateTime("2026-12-22", 0, "T09 date only");
    checkDateTime("2026-12-22  13:45:00", 0, "T10 double space");
    checkDateTime("2026-12-22 13-45-00", 0, "T11 wrong time separator");
    checkDateTime("2026-13-01 00:00:00", 0, "T12 invalid month");
    checkDateTime("2026-12-32 00:00:00", 0, "T13 invalid day");
    checkDateTime("2026-12-22 09:05:07", 1, "T14 leading zero time");
    checkDateTime("", 0, "T15 empty");
    checkDateTime(NULL, 0, "T16 NULL");

    char buf[20];
    int r;

    r = getCurrentTime(NULL, 20);
    check(r == ERR_INVALID_INPUT, "G01 NULL buffer");

    r = getCurrentTime(buf, 19);
    check(r == ERR_INVALID_INPUT, "G02 size 19 too small");

    r = getCurrentTime(buf, 20);
    check(r == ERR_OK, "G03 size 20 returns ERR_OK");
    check(strlen(buf) == 19, "G04 current time length 19");
    check(isValidDateTime(buf) == 1, "G05 current time is valid datetime");
    printf("now=[%s]\n", buf);

    char big[100];
    r = getCurrentTime(big, 100);
    check(r == ERR_OK, "G06 large buffer returns ERR_OK");
    check(strlen(big) == 19, "G07 large buffer length 19");
    check(isValidDateTime(big) == 1, "G08 large buffer valid datetime");

    printf("SUMMARY pass=%d fail=%d\n", passCount, failCount);
    return failCount == 0 ? 0 : 1;
}