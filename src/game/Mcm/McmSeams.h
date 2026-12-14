#ifndef MANGOS_MCM_SEAMS_H
#define MANGOS_MCM_SEAMS_H

// Seams: places in script code where an optional observer (for example a test server's trace) wants to hear about a step.
// Mcm/ code names only these macros. This core has no observer, so both are empty; a core with one defines them here, and
// this is the only file that knows what stands behind them.

// the script step failed, whether or not it aborts the script
#define MCM_SEAM_STEP_FAILED() do { } while (0)
// the creature (a script's source) is sent to evade; `what` names the command for a log
#define MCM_SEAM_EVADE(unit, what) do { (void)(unit); (void)(what); } while (0)

#endif
