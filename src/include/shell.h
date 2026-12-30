#ifndef SHELL_H
#define SHELL_H

#define CMD_MAX_LEN 128

int shell_str_eq(const char* a, const char* b);
int shell_starts_with(const char* str, const char* prefix);
void shell_execute_command(char* cmd);
void shell_run_loop(void);

#endif
