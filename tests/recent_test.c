/* Aufruf: gcc -Wall -Wextra -DAVIBE_RECENT_HOST_TEST -Iinc -Itests/stub/editcmd -o /tmp/recent_test tests/recent_test.c src/avibe_recent.c && /tmp/recent_test */
#include <stdio.h>
#include <string.h>
#include "avibe_recent.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    static char list[4][AVIBE_RECENT_PATHLEN];
    char t[40];

    AvibeRecentInsert(list, 4, "a");
    AvibeRecentInsert(list, 4, "b");
    AvibeRecentInsert(list, 4, "c");
    CHECK(!strcmp(list[0], "c") && !strcmp(list[1], "b") && !strcmp(list[2], "a"));
    AvibeRecentInsert(list, 4, "a");           /* Duplikat nach vorn */
    CHECK(!strcmp(list[0], "a") && !strcmp(list[1], "c") && !strcmp(list[2], "b") && list[3][0] == '\0');
    AvibeRecentInsert(list, 4, "d");
    AvibeRecentInsert(list, 4, "e");           /* voll: aeltester faellt heraus */
    CHECK(!strcmp(list[0], "e") && !strcmp(list[3], "c"));
    AvibeRecentInsert(list, 4, "");
    CHECK(!strcmp(list[0], "e"));

    AvibeRecentTitle(t, sizeof(t), "Work:short", 20);
    CHECK(!strcmp(t, "Work:short"));
    AvibeRecentTitle(t, sizeof(t), "Work:Projects/avibe/src/main.c", 16);
    CHECK(!strcmp(t, "...e/src/main.c") || strlen(t) == 16);
    printf("%d Fehler\n", fails);
    return fails != 0;
}
