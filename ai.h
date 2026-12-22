#ifndef HOH_AI_H
#define HOH_AI_H

#define MAX_INPUT 2048
#define MAX_OUTPUT 65536

/* Check whether the required AI model and llama.cpp executable are available. */
int ai_is_available(void);

/* Run the AI conversation loop from the HOH application menu. */
int ai_run_public(void);

#endif
