#ifndef BASE_PROJECT_H
#define BASE_PROJECT_H

#include "base_command_line.h"

root_function void BaseMainThreadEntry(void (*entry)(CmdLine *cmdln),
									   u64 argument_count, char **arguments);

#endif
