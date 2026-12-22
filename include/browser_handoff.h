#ifndef BEAM_BROWSER_HANDOFF_H
#define BEAM_BROWSER_HANDOFF_H
#include "command_job.h"
LONG beam_browser_execute(struct BeamCommandJob *job);
void beam_browser_cleanup(void);
#endif
