#include "transition_profile.h"

#ifdef JIMIDOO_PROFILE_TRANSITIONS

#include <stdio.h>
#include <time.h>

#ifdef __NDS__
#include <nds.h>
#endif

static TransitionProfileClock profile_clock;
static void *profile_clock_context;
static TransitionProfileWriter profile_writer;
static void *profile_writer_context;
static const char *profile_transition_name = "unknown";
static uint32_t profile_begin_ticks;

static uint32_t defaultClock(void)
{
#ifdef __NDS__
    return cpuGetTiming();
#else
    return (uint32_t)clock();
#endif
}

static uint32_t readClock(void)
{
    if (profile_clock != NULL) {
        return profile_clock(profile_clock_context);
    }
    return defaultClock();
}

static void writeLine(const char *line)
{
    if (profile_writer != NULL) {
        profile_writer(line, profile_writer_context);
    } else {
        fprintf(stderr, "%s\n", line);
    }
}

static void writePhase(const char *phase_name, uint32_t elapsed)
{
    char line[128];
    (void)snprintf(line, sizeof(line), "font-transition %s %s=%lu",
                   profile_transition_name, phase_name,
                   (unsigned long)elapsed);
    writeLine(line);
}

void transitionProfileSetClock(TransitionProfileClock clock,
                               void *context)
{
    profile_clock = clock;
    profile_clock_context = context;
}

void transitionProfileSetWriter(TransitionProfileWriter writer,
                                void *context)
{
    profile_writer = writer;
    profile_writer_context = context;
}

void transitionProfileBegin(const char *transition_name)
{
    profile_transition_name = transition_name != NULL
                                  ? transition_name
                                  : "unknown";
#ifdef __NDS__
    if (profile_clock == NULL) {
        cpuStartTiming(0);
        profile_begin_ticks = 0u;
    } else
#endif
    {
        profile_begin_ticks = readClock();
    }
    writePhase("begin", 0u);
}

void transitionProfileMark(const char *phase_name)
{
    uint32_t elapsed = readClock() - profile_begin_ticks;
    writePhase(phase_name != NULL ? phase_name : "unknown", elapsed);
}

void transitionProfileEnd(void)
{
    uint32_t elapsed = readClock() - profile_begin_ticks;
    writePhase("total", elapsed);
}

#endif
