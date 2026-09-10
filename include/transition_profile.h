#ifndef JIMIDOO_TRANSITION_PROFILE_H
#define JIMIDOO_TRANSITION_PROFILE_H

#include <stdint.h>

typedef uint32_t (*TransitionProfileClock)(void *context);
typedef void (*TransitionProfileWriter)(const char *line, void *context);

#ifdef JIMIDOO_PROFILE_TRANSITIONS

void transitionProfileSetClock(TransitionProfileClock clock,
                               void *context);
void transitionProfileSetWriter(TransitionProfileWriter writer,
                                void *context);
void transitionProfileBegin(const char *transition_name);
void transitionProfileMark(const char *phase_name);
void transitionProfileEnd(void);

#else

static inline void transitionProfileSetClock(TransitionProfileClock clock,
                                             void *context)
{
    (void)clock;
    (void)context;
}

static inline void transitionProfileSetWriter(TransitionProfileWriter writer,
                                              void *context)
{
    (void)writer;
    (void)context;
}

static inline void transitionProfileBegin(const char *transition_name)
{
    (void)transition_name;
}

static inline void transitionProfileMark(const char *phase_name)
{
    (void)phase_name;
}

static inline void transitionProfileEnd(void)
{
}

#endif

#endif
