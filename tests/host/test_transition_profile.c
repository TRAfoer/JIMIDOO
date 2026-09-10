#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "transition_profile.h"

static uint32_t fake_ticks;
static char trace_lines[3][80];
static size_t trace_count;

static uint32_t fakeClock(void *context)
{
    (void)context;
    return fake_ticks;
}

static void captureLine(const char *line, void *context)
{
    (void)context;
    assert(trace_count < 3u);
    assert(strlen(line) < sizeof(trace_lines[0]));
    strcpy_s(trace_lines[trace_count], sizeof(trace_lines[0]), line);
    ++trace_count;
}

int main(void)
{
    transitionProfileSetClock(fakeClock, NULL);
    transitionProfileSetWriter(captureLine, NULL);

    transitionProfileBegin("title");
    fake_ticks = 120u;
    transitionProfileMark("catalog-open");
    fake_ticks = 300u;
    transitionProfileEnd();

    assert(trace_count == 3u);
    assert(strcmp(trace_lines[0], "font-transition title begin=0") == 0);
    assert(strcmp(trace_lines[1],
                  "font-transition title catalog-open=120") == 0);
    assert(strcmp(trace_lines[2], "font-transition title total=300") == 0);
    puts("transition profile tests passed");
    return 0;
}
