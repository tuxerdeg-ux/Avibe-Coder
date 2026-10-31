/* Test der Regex-Engine auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Iinc -Itests/stub -o /tmp/regex_test tests/regex_test.c src/avibe_regex.c src/avibe_msg.c tests/stub/locale_stub.c && /tmp/regex_test
 */
#include <stdio.h>
#include <string.h>
#include "avibe_regex.h"

static int failures = 0;

/* Erwartet: erster Treffer in text als "start:ende" (oder "none"), Gruppe 1 optional. */
static void check(const char *pat, BOOL ic, const char *text, const char *expect)
{
    char err[80];
    char got[120];
    LONG caps[AVIBE_REGEX_CAPS];
    struct AvibeRegex *re = AvibeRegexCompile(pat, ic, err, sizeof(err));
    int r;

    if (re == NULL)
        snprintf(got, sizeof(got), "ERR:%s", err);
    else
    {
        r = AvibeRegexSearch(re, (const UBYTE *)text, (ULONG)strlen(text), 0, caps);
        if (r == 1)
        {
            char g1[40] = "";

            if (caps[2] >= 0)
                snprintf(g1, sizeof(g1), " g1=%.*s", (int)(caps[3] - caps[2]), text + caps[2]);
            snprintf(got, sizeof(got), "%ld:%ld%s", (long)caps[0], (long)caps[1], g1);
        }
        else
            snprintf(got, sizeof(got), r == 0 ? "none" : "limit");
        AvibeRegexFree(re);
    }
    if (strcmp(got, expect) != 0)
    {
        printf("FAIL  /%s/ auf \"%s\": erwartet [%s], erhalten [%s]\n", pat, text, expect, got);
        failures++;
    }
}

int main(void)
{
    check("abc", FALSE, "xxabcxx", "2:5");
    check("abc", FALSE, "xxABCxx", "none");
    check("abc", TRUE, "xxABCxx", "2:5");
    check("a.c", FALSE, "abc", "0:3");
    check("a.c", FALSE, "a\nc", "none");
    check("a*", FALSE, "aaab", "0:3");
    check("a+?", FALSE, "aaab", "0:1");
    check("a*?b", FALSE, "aaab", "0:4");
    check("colou?r", FALSE, "color colour", "0:5");
    check("[0-9]+", FALSE, "ab 1234 cd", "3:7");
    check("[^0-9]+", FALSE, "12ab34", "2:4");
    check("[^a]", FALSE, "\nb", "1:2");
    check("[]a]+", FALSE, "x]a]y", "1:4");
    check("[a-c-]+", FALSE, "x-abc-y", "1:6");
    check("\\d+", FALSE, "abc 42", "4:6");
    check("\\D+", FALSE, "12ab34", "2:4");
    check("\\w+", FALSE, "  foo_1 bar", "2:7");
    check("\\s+", FALSE, "a \t b", "1:4");
    check("^foo", FALSE, "bar\nfoo", "4:7");
    check("foo$", FALSE, "foo\nbar", "0:3");
    check("foo$", FALSE, "foo\r\nbar", "0:3");
    check("^$", FALSE, "a\n\nb", "2:2");
    check("\\bfoo\\b", FALSE, "afoo foo", "5:8");
    check("\\Boo", FALSE, "foo", "1:3");
    check("(a)(b)?", FALSE, "ac", "0:1 g1=a");
    check("(foo|bar)+", FALSE, "xfoobarfoo", "1:10 g1=foo");
    check("a|b|c", FALSE, "xxc", "2:3");
    check("a|b|c", FALSE, "b", "0:1");
    check("cat|dog", FALSE, "hotdog", "3:6");
    check("(?:ab)+", FALSE, "ababab", "0:6");
    check("a{3}", FALSE, "aaaa", "0:3");
    check("a{2,}", FALSE, "aaaa", "0:4");
    check("a{2,3}", FALSE, "aaaa", "0:3");
    check("a{2,3}?", FALSE, "aaaa", "0:2");
    check("a{,3}", FALSE, "a{,3}", "0:5");
    check("x{2}y", FALSE, "xy xxy", "3:6");
    check("\\x41", FALSE, "zA", "1:2");
    check("a\\.b", FALSE, "a.b", "0:3");
    check("a\\nb", FALSE, "a\nb", "0:3");
    check("(\\w+)@(\\w+)", FALSE, "me@host", "0:7 g1=me");
    check(".*foo", FALSE, "xxfooyyfoo", "0:10");
    check(".*?foo", FALSE, "xxfooyyfoo", "0:5");
    check("(a|ab)(c|bcd)", FALSE, "abcd", "0:4 g1=a");
    check("\"[^\"]*\"", FALSE, "say \"hi\" now", "4:8");
    check("[A-Z]+", TRUE, "abc", "0:3");
    check("[a-z]+", TRUE, "ABC", "0:3");
    check("(", FALSE, "", "ERR:) missing");
    check(")", FALSE, "", "ERR:( missing");
    check("[a", FALSE, "", "ERR:] missing");
    check("*a", FALSE, "", "ERR:Nothing before the repeat operator");
    check("a\\", FALSE, "", "ERR:Pattern ends with \\");
    check("[z-a]", FALSE, "", "ERR:Invalid range");
    check("a{3,2}", FALSE, "", "ERR:Invalid count {n,m}");
    check("(a*)*b", FALSE, "aaaaaaaaaaaaaaaaaaaaaaaa", "limit");

    /* Lange Zeile ohne Rekursion */
    {
        static char big[200001];
        LONG caps[AVIBE_REGEX_CAPS];
        struct AvibeRegex *re = AvibeRegexCompile("a.*z", FALSE, NULL, 0);

        memset(big, 'a', sizeof(big) - 1);
        big[sizeof(big) - 2] = 'z';
        big[sizeof(big) - 1] = '\0';
        if (AvibeRegexSearch(re, (const UBYTE *)big, (ULONG)strlen(big), 0, caps) != 1 ||
            caps[1] != (LONG)strlen(big))
        {
            printf("FAIL  lange Zeile\n");
            failures++;
        }
        AvibeRegexFree(re);
    }

    printf(failures == 0 ? "Alle Tests bestanden\n" : "%d Fehler\n", failures);
    return failures != 0;
}
