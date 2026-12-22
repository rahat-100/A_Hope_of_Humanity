#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <stdint.h>
#include <errno.h>
#include <limits.h>

#define APP_NAME "A Hope of Humanity"
#define APP_VERSION "1.0"
#define DATA_DIR "data"
#define REPORT_DIR "data/reports"
#define MAX_PATH_TEXT 260
#define MAX_PASSWORD_TEXT 64
#define MIN_PASSWORD_LENGTH 6

/* Roles are stored as integers in the data files. */
typedef enum {
    ROLE_NONE = 0,
    ROLE_ADMIN = 1,
    ROLE_NGO = 2,
    ROLE_DONOR = 3,
    ROLE_VOLUNTEER = 4,
    ROLE_GUARDIAN = 5,
    ROLE_BENEFICIARY = 6
} Role;

/* A logged-in user. Passwords are never kept in this structure. */
typedef struct {
    int userID;
    Role role;
    char username[50];
    char fullName[100];
} Session;

extern Session g_session;
extern int g_inputEOF;

/* ---------- Safe console input ---------- */
void read_text(const char *prompt, char *buffer, size_t size);
void read_optional_text(const char *prompt, char *buffer, size_t size);
int read_int(const char *prompt, int minimum, int maximum);
double read_double(const char *prompt, double minimum, double maximum);
int read_yes_no(const char *prompt);
int read_menu_choice(int minimum, int maximum);
void read_date(const char *prompt, char *buffer, size_t size);
void read_month(const char *prompt, char *buffer, size_t size);
void discard_input_line(void);

/* Check if input was 'exit' for back navigation */
int check_exit_text(const char *text);
int check_exit_int(int value);
int check_exit_double(double value);
int check_exit_yes_no(int value);

/* ---------- Strings, dates, IDs ---------- */
void copy_text(char *destination, size_t size, const char *source);
void trim_text(char *text);
int text_equals_ignore_case(const char *left, const char *right);
int text_contains_ignore_case(const char *haystack, const char *needle);
int valid_date(const char *date);
int valid_month(const char *month);
int days_until_date(const char *date);
void today_text(char *buffer, size_t size);
void current_month_text(char *buffer, size_t size);
void current_timestamp_text(char *buffer, size_t size);
void make_salt(char *buffer, size_t size);
void hash_password(const char *username, const char *salt,
                   const char *password, char *output, size_t outputSize);
int next_id_from_records(const void *records, size_t recordSize, int count);

/* ---------- Presentation ---------- */
void clear_screen(void);
void pause_screen(void);
void print_banner(void);
void print_heading(const char *title);
void print_separator(void);
void print_line(void);
void print_success(const char *message);
void print_error(const char *message);
void print_warning(const char *message);
void print_info(const char *message);
const char *role_name(Role role);
Role choose_role(int allowAdmin);

/* ---------- Files and activity ---------- */
int ensure_directory(const char *path);
int ensure_data_directories(void);
void log_activity(int userID, const char *module, const char *action,
                  const char *details);

#endif
