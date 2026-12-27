// Assertions and profiler scopes that the shipped release images compile out.
//
// The 1.50 release images carry none of this code. The BoosterPack 2 AI DLL (AIDLL_r.dll) still
// has it, and that is the evidence for the shapes below. With BF2_DEBUG_CHECKS at its default of 0,
// every use compiles to nothing that runs, so the shipped images keep their release behaviour.
//
// [CHOSEN, not recovered] The switch name, the macro names, this header and its placement. DICE's
// own names do not survive in any binary.
//
// [INFERRED] The 2006 sites are restored only where the 1.50 body still has the matching
// structure. Their AIDLL_r line numbers belong to the 2006 files and are not reused.

#ifndef CORE_DEBUGCHECKS_H
#define CORE_DEBUGCHECKS_H

#include "Debug.h"
#include "IProfilerClient.h"

// 0 (default): release images, as shipped. 1: restores the compiled-out asserts and profiler
// scopes. Set it for the whole image; mixing values across one image's translation units is
// allowed but gives a partial set of checks.
#ifndef BF2_DEBUG_CHECKS
#define BF2_DEBUG_CHECKS 0
#endif

namespace dice {
namespace hfe {

// Accepts and drops an assert message while BF2_DEBUG_CHECKS is 0.
struct DebugChecksDiscard
{
    template <typename T>
    const DebugChecksDiscard& operator<<(const T&) const { return *this; }
};

} // namespace hfe
} // namespace dice

// Reports a failed assertion through Debug(DebugTypeAssert, __FILE__, __LINE__, "expr"), which
// aborts when the assert type is enabled for the file's module. Use it as a statement; a message
// may follow with operator<<:
//
//     BF2_ASSERT(index < m_members.size()) << "No such member! Index at " << index;
//
// AIDLL_r evaluates expr once and constructs the Debug object only when it is false. When the
// switch is off, neither expr nor the message is evaluated and the generated code is unchanged;
// expr is still compiled, but message operands are not checked for streamability.
//
// BF2_ASSERT_AS(expr, text) tests expr but reports text as the expression. Use it where the 2006
// expression names a member, type or helper that this tree spells differently, so the report
// still carries AIDLL_r's text.
#if BF2_DEBUG_CHECKS
#define BF2_ASSERT_AS(expr, text)                                                                  \
    if (expr) {} else                                                                              \
        ::dice::hfe::Debug(::dice::hfe::DebugTypeAssert, __FILE__, __LINE__, text)
#else
// A Debug temporary in the dead branch would still make MSVC give the function an exception
// frame, so the release images would change. The discard object has a trivial destructor.
#define BF2_ASSERT_AS(expr, text)                                                                  \
    if (true || (expr)) {} else                                                                    \
        ::dice::hfe::DebugChecksDiscard()
#endif
#define BF2_ASSERT(expr) BF2_ASSERT_AS(expr, #expr)

// Emits an unconditional diagnostic of the given DebugType through Debug(type, __FILE__,
// __LINE__, ""), whose operator<< chain follows. AIDLL_r uses DebugTypeDebug for its trace
// messages; whether one is shown, and whether it then aborts, is decided by the debug settings for
// that type and the file's module. Use it as a statement, and brace it inside an if/else.
#if BF2_DEBUG_CHECKS
#define BF2_DEBUG_MESSAGE(type)                                                                    \
    if (false) {} else                                                                             \
        ::dice::hfe::Debug(::dice::hfe::type, __FILE__, __LINE__, "")
#else
#define BF2_DEBUG_MESSAGE(type)                                                                    \
    if (true) {} else                                                                              \
        ::dice::hfe::DebugChecksDiscard()
#endif

namespace dice {
namespace hfe {

// Times the enclosing scope through profilerClient while the profiler is enabled.
//
// AIDLL_r's scope object holds a pointer to a function-local static timer id that starts at 1024,
// the profiler's "no timer" value. The constructor calls startTimer(id, name, 0) if profilerClient
// is set and enabled; startTimer assigns the id on first use. The destructor repeats the enabled
// test and calls stopTimer(id) unless the id is still 1024. AIDLL_r reads the enable byte at
// profilerClient+4 directly; getEnable() returns the same byte (Profiler::m_enable).
class ProfilerScope
{
public:
    ProfilerScope(unsigned int& timerId, const char* name)
        : m_timerId(&timerId)
    {
        if (profilerClient && profilerClient->getEnable())
            profilerClient->startTimer(timerId, name, 0.0f);
    }

    ~ProfilerScope()
    {
        if (profilerClient && profilerClient->getEnable() && *m_timerId != 1024)
            profilerClient->stopTimer(*m_timerId);
    }

private:
    ProfilerScope(const ProfilerScope&);
    ProfilerScope& operator=(const ProfilerScope&);

    unsigned int* m_timerId;
};

// Starts and stops a profiler timer around a span that is not one C++ scope, as AIDLL_r does where
// a loop body stops the timer on every exit path but keeps locals alive past it. The tests match
// ProfilerScope: start while profilerClient is set and enabled, stop unless the id is still 1024.
inline void profilerStartTimer(unsigned int& timerId, const char* name)
{
    if (profilerClient && profilerClient->getEnable())
        profilerClient->startTimer(timerId, name, 0.0f);
}

inline void profilerStopTimer(unsigned int timerId)
{
    if (profilerClient && profilerClient->getEnable() && timerId != 1024)
        profilerClient->stopTimer(timerId);
}

} // namespace hfe
} // namespace dice

#define BF2_DEBUGCHECKS_JOIN2(a, b) a##b
#define BF2_DEBUGCHECKS_JOIN(a, b)  BF2_DEBUGCHECKS_JOIN2(a, b)

// Times the rest of the enclosing block under the profiler timer called name, a string literal
// such as "SquadCoordinator_update". At most one per block.
#if BF2_DEBUG_CHECKS
#define BF2_PROFILE_SCOPE(name)                                                                    \
    static unsigned int BF2_DEBUGCHECKS_JOIN(bf2ProfileTimerId, __LINE__) = 1024;                  \
    ::dice::hfe::ProfilerScope BF2_DEBUGCHECKS_JOIN(bf2ProfileScope, __LINE__)(                    \
        BF2_DEBUGCHECKS_JOIN(bf2ProfileTimerId, __LINE__), name)
#else
#define BF2_PROFILE_SCOPE(name) static_cast<void>(sizeof(name))
#endif

// Declares the function-local timer id for BF2_PROFILE_START and BF2_PROFILE_STOP, which time a
// span by hand. Pair every exit from the span with a stop.
#if BF2_DEBUG_CHECKS
#define BF2_PROFILE_TIMER(id)       static unsigned int id = 1024
#define BF2_PROFILE_START(id, name) ::dice::hfe::profilerStartTimer(id, name)
#define BF2_PROFILE_STOP(id)        ::dice::hfe::profilerStopTimer(id)
#else
#define BF2_PROFILE_TIMER(id)       static_cast<void>(0)
#define BF2_PROFILE_START(id, name) static_cast<void>(sizeof(name))
#define BF2_PROFILE_STOP(id)        static_cast<void>(0)
#endif

#endif // CORE_DEBUGCHECKS_H
