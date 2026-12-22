#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "ai.h"
#include "common.h"

#define MODEL_REL "ai\\models\\qwen2.5-0.5b-instruct-q4_k_m.gguf"
#define LLAMA_REL "ai\\llama.cpp\\build\\bin\\Release\\llama-cli.exe"

#define MAX_PATH_LEN 1024

static char model_path[MAX_PATH_LEN];
static char llama_path[MAX_PATH_LEN];
static char prompt_path[MAX_PATH_LEN];
static char combined_path[MAX_PATH_LEN];
static char response_path[MAX_PATH_LEN];

/* ---------------------------------------------------------
   1. INITIALIZE FILE PATHS
   Paths are resolved relative to the application's
   current working directory. The installer should launch
   HOH.exe with the installation directory as its working
   directory.
   --------------------------------------------------------- */

static int initialize_paths(void)
{
    if (!GetFullPathNameA(MODEL_REL, MAX_PATH_LEN, model_path, NULL))
        return 0;

    if (!GetFullPathNameA(LLAMA_REL, MAX_PATH_LEN, llama_path, NULL))
        return 0;

    if (!GetFullPathNameA("prompt.txt", MAX_PATH_LEN, prompt_path, NULL))
        return 0;

    if (!GetFullPathNameA("combined_prompt.txt", MAX_PATH_LEN, combined_path, NULL))
        return 0;

    if (!GetFullPathNameA("response.txt", MAX_PATH_LEN, response_path, NULL))
        return 0;

    if (GetFileAttributesA(model_path) == INVALID_FILE_ATTRIBUTES) {
        printf("Model file not found: %s\n", model_path);
        return 0;
    }

    if (GetFileAttributesA(llama_path) == INVALID_FILE_ATTRIBUTES) {
        printf("llama-cli.exe not found: %s\n", llama_path);
        return 0;
    }

    return 1;
}

/* ---------------------------------------------------------
   2. CREATE PROMPT
   Reads the HOH system prompt from prompt.txt and injects
   the user's question in the chat template format.
   --------------------------------------------------------- */

static int create_prompt(const char *question)
{
    FILE *fp;
    FILE *prompt_fp;
    char *system_prompt = NULL;
    size_t system_len = 0;
    size_t read_len = 0;

    /* Read the system prompt from prompt.txt */
    prompt_fp = fopen(prompt_path, "r");
    if (prompt_fp == NULL) {
        printf("Error reading system prompt file.\n");
        return 0;
    }

    /* Determine file size */
    fseek(prompt_fp, 0, SEEK_END);
    system_len = ftell(prompt_fp);
    fseek(prompt_fp, 0, SEEK_SET);

    if (system_len == 0 || system_len > 1024 * 1024) {
        fclose(prompt_fp);
        printf("System prompt file is empty or too large.\n");
        return 0;
    }

    system_prompt = (char *)malloc(system_len + 1);
    if (system_prompt == NULL) {
        fclose(prompt_fp);
        printf("Memory allocation failed for system prompt.\n");
        return 0;
    }

    read_len = fread(system_prompt, 1, system_len, prompt_fp);
    system_prompt[read_len] = '\0';
    fclose(prompt_fp);

    /* Write a separate combined file; prompt.txt itself must stay untouched
       or the system prompt would be destroyed on the first question. */
    fp = fopen(combined_path, "w");
    if (fp == NULL) {
        free(system_prompt);
        printf("Error creating prompt file.\n");
        return 0;
    }

    fprintf(fp, "<|im_start|>system\n%s<|im_end|>\n", system_prompt);
    fprintf(fp, "<|im_start|>user\n%s<|im_end|>\n", question);
    fprintf(fp, "<|im_start|>assistant\n");

    fclose(fp);
    free(system_prompt);
    return 1;
}

/* ---------------------------------------------------------
   3. RUN QWEN MODEL
   --------------------------------------------------------- */

static int ask_model(void)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;
    HANDLE output_file;
    char command[4096];
    char working_dir[MAX_PATH_LEN];
    BOOL success;
    DWORD exit_code = 1;

    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    memset(&sa, 0, sizeof(sa));

    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    output_file = CreateFileA(
        response_path,
        GENERIC_WRITE,
        FILE_SHARE_READ,
        &sa,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (output_file == INVALID_HANDLE_VALUE) {
        printf("\nError creating response file.\n");
        return 0;
    }

    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = output_file;
    si.hStdError = output_file;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    snprintf(command, sizeof(command),
        "\"%s\" "
        "-m \"%s\" "
        "-f \"%s\" "
        "-c 2048 "
        "-n 256 "
        "--single-turn "
        "--no-display-prompt "
        "--no-show-timings "
        "--log-disable "
        "--simple-io "
        "--temp 0.2",
        llama_path,
        model_path,
        combined_path
    );

    if (!GetCurrentDirectoryA(sizeof(working_dir), working_dir)) {
        CloseHandle(output_file);
        printf("\nUnable to determine the application working directory.\n");
        return 0;
    }

    success = CreateProcessA(
        llama_path,
        command,
        NULL,
        NULL,
        TRUE,
        CREATE_NO_WINDOW,
        NULL,
        working_dir,
        &si,
        &pi
    );

    CloseHandle(output_file);

    if (!success) {
        printf("\nUnable to start Qwen. Windows error: %lu\n",
               (unsigned long)GetLastError());
        return 0;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &exit_code);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (exit_code != 0) {
        printf("\nModel execution failed. Exit code: %lu\n",
               (unsigned long)exit_code);
        return 0;
    }

    return 1;
}

/* ---------------------------------------------------------
   5. PUBLIC HOH AI MODULE FUNCTIONS
   These functions match the declarations in ai.h.
   --------------------------------------------------------- */

int ai_is_available(void)
{
    return initialize_paths();
}

/* Call this function from the HOH menu to start the AI chat. */
int ai_run_public(void)
{
    char question[MAX_INPUT];
    char last_exchange[2048] = {0};

    if (!ai_is_available()) {
        printf("\nAI initialization failed.\n");
        return 0;
    }

    while (1) {
        clear_screen();
        print_banner();
        print_heading("HOH AI ASSISTANT");
        printf("Type 'exit' or 'back' to return to the main menu.\n");
        print_line();

        if (last_exchange[0] != '\0') {
            printf("%s\n", last_exchange);
            print_line();
        }

        printf("\nYou: ");
        fflush(stdout);

        if (fgets(question, sizeof(question), stdin) == NULL)
            break;

        question[strcspn(question, "\r\n")] = '\0';

        if (question[0] == '\0')
            continue;

        if (strcmp(question, "exit") == 0 || strcmp(question, "back") == 0)
            break;

        if (!create_prompt(question))
            continue;

        /* Capture model output and keep only the last exchange */
        FILE *fp;
        char *buffer;
        size_t length;
        const char *marker = "<|im_start|>assistant";
        char *start = NULL;
        char *p;
        char *end;
        char *clean;
        size_t n;
        int written;

        if (ask_model()) {
            fp = fopen(response_path, "rb");
            if (fp != NULL) {
                buffer = (char *)malloc(MAX_OUTPUT);
                if (buffer != NULL) {
                    length = fread(buffer, 1, MAX_OUTPUT - 1, fp);
                    buffer[length] = '\0';
                    fclose(fp);

                    /* The model echoes the prompt then the response; the echoed prompt
                       contains "(truncated)". Take everything after the last occurrence. */
                    {
                        char *trunc = NULL;
                        p = buffer;
                        while ((p = strstr(p, "truncated")) != NULL) {
                            trunc = p;
                            p += strlen("truncated");
                        }
                        if (trunc != NULL) {
                            start = trunc + strlen("truncated");
                            /* skip trailing ')' and whitespace */
                            while (*start == ')' || *start == ' ' ||
                                   *start == '\r' || *start == '\n' ||
                                   *start == '\t')
                                start++;
                        } else {
                            p = buffer;
                            while ((p = strstr(p, marker)) != NULL) {
                                start = p + strlen(marker);
                                p = start;
                            }
                        }
                    }

                    if (start != NULL)
                        memmove(buffer, start, strlen(start) + 1);

                    if ((end = strstr(buffer, "[ Prompt:")) != NULL)
                        *end = '\0';
                    if ((end = strstr(buffer, "Exiting...")) != NULL)
                        *end = '\0';
                    if ((end = strstr(buffer, "▁▁▁▁")) != NULL)
                        *end = '\0';
                    if ((end = strstr(buffer, "<|endoftext|>")) != NULL)
                        *end = '\0';

                    clean = buffer;
                    while (*clean == '\n' || *clean == '\r' ||
                           *clean == ' ' || *clean == '\t') {
                        clean++;
                    }

                    n = strlen(clean);
                    while (n > 0 &&
                           (clean[n - 1] == '\n' ||
                            clean[n - 1] == '\r' ||
                            clean[n - 1] == ' ' ||
                            clean[n - 1] == '\t')) {
                        clean[--n] = '\0';
                    }

                    if (*clean != '\0') {
                        written = snprintf(last_exchange, sizeof(last_exchange),
                                           "You: %s\nQwen: %s", question, clean);
                    } else {
                        written = snprintf(last_exchange, sizeof(last_exchange),
                                           "You: %s\nQwen: No response generated.", question);
                    }
                    if (written < 0 || written >= (int)sizeof(last_exchange))
                        last_exchange[0] = '\0';
                    free(buffer);
                }
            }
        }
    }

    clear_screen();
    print_banner();
    print_heading("HOH AI ASSISTANT");
    printf("AI session ended.\n");
    pause_screen();
    return 1;
}