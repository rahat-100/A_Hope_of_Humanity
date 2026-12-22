#include "common.h"

#ifdef _WIN32
#include <direct.h>
#define make_directory(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define make_directory(path) mkdir((path), 0755)
#endif

Session g_session = {0, ROLE_NONE, "", ""};
int g_inputEOF = 0;

/* Read a complete line and remove the newline. Extra input is discarded. */
static int read_line_internal(char *buffer, size_t size) {
    if (size == 0) {
        return 0;
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        g_inputEOF = 1;
        return 0;
    }
    if (strchr(buffer, '\n') == NULL) {
        discard_input_line();
    } else {
        buffer[strcspn(buffer, "\r\n")] = '\0';
    }
    return 1;
}

/* Check if input is "exit" for back navigation */
static int is_exit_input(const char *text) {
    return text != NULL && text_equals_ignore_case(text, "exit");
}

void discard_input_line(void) {
    int character;
    while ((character = getchar()) != '\n' && character != EOF) {
        /* discard */
    }
}

void trim_text(char *text) {
    char *start;
    char *end;
    if (text == NULL) {
        return;
    }
    start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) {
        end--;
    }
    *end = '\0';
}

void copy_text(char *destination, size_t size, const char *source) {
    if (destination == NULL || size == 0) {
        return;
    }
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    snprintf(destination, size, "%s", source);
}

void read_text(const char *prompt, char *buffer, size_t size) {
    if (size == 0) {
        return;
    }
    while (1) {
        printf("%s", prompt);
        if (!read_line_internal(buffer, size)) {
            buffer[0] = '\0';
            return;
        }
        trim_text(buffer);
        if (is_exit_input(buffer)) {
            buffer[0] = '\0';
            return;
        }
        if (buffer[0] != '\0') {
            return;
        }
        printf("  Input cannot be empty. Please try again.\n");
    }
}

void read_optional_text(const char *prompt, char *buffer, size_t size) {
    if (size == 0) {
        return;
    }
    printf("%s", prompt);
    if (!read_line_internal(buffer, size)) {
        buffer[0] = '\0';
        return;
    }
    trim_text(buffer);
    if (is_exit_input(buffer)) {
        buffer[0] = '\0';
    }
}

int read_int(const char *prompt, int minimum, int maximum) {
    char line[128];
    char *end;
    long value;
    while (1) {
        printf("%s", prompt);
        if (!read_line_internal(line, sizeof(line))) {
            return minimum;
        }
        trim_text(line);
        if (is_exit_input(line)) {
            return minimum; /* Return minimum as sentinel for exit */
        }
        if (line[0] == '\0') {
            printf("  Please enter a number.\n");
            continue;
        }
        errno = 0;
        value = strtol(line, &end, 10);
        if (errno != 0 || *end != '\0') {
            printf("  Invalid number. Try again.\n");
            continue;
        }
        if (value < minimum || value > maximum) {
            printf("  Number must be between %d and %d.\n", minimum, maximum);
            continue;
        }
        return (int)value;
    }
}

double read_double(const char *prompt, double minimum, double maximum) {
    char line[128];
    char *end;
    double value;
    while (1) {
        printf("%s", prompt);
        if (!read_line_internal(line, sizeof(line))) {
            return minimum;
        }
        trim_text(line);
        if (is_exit_input(line)) {
            return minimum; /* Return minimum as sentinel for exit */
        }
        errno = 0;
        value = strtod(line, &end);
        if (errno != 0 || *end != '\0' || line[0] == '\0') {
            printf("  Invalid amount. Try again.\n");
            continue;
        }
        if (value < minimum || value > maximum) {
            printf("  Amount must be between %.2f and %.2f.\n", minimum, maximum);
            continue;
        }
        return value;
    }
}

int read_yes_no(const char *prompt) {
    char line[32];
    while (1) {
        printf("%s (y/n): ", prompt);
        if (!read_line_internal(line, sizeof(line))) {
            return 0;
        }
        trim_text(line);
        if (is_exit_input(line)) {
            return -1; /* Return -1 for exit */
        }
        if (text_equals_ignore_case(line, "y") || text_equals_ignore_case(line, "yes")) {
            return 1;
        }
        if (text_equals_ignore_case(line, "n") || text_equals_ignore_case(line, "no")) {
            return 0;
        }
        printf("  Please answer y or n.\n");
    }
}

int read_menu_choice(int minimum, int maximum) {
    int choice = read_int("  Select an option: ", minimum, maximum);
    if (choice == minimum && g_inputEOF) {
        /* Handle exit case */
        return minimum;
    }
    return choice;
}

int valid_date(const char *date) {
    int year, month, day;
    char extra;
    int maximumDay;
    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (date == NULL || strlen(date) != 10) {
        return 0;
    }
    if (sscanf(date, "%4d-%2d-%2d%c", &year, &month, &day, &extra) != 3) {
        return 0;
    }
    if (year < 1900 || year > 2200 || month < 1 || month > 12 || day < 1) {
        return 0;
    }
    maximumDay = daysInMonth[month - 1];
    if (month == 2 && ((year % 400 == 0) || (year % 4 == 0 && year % 100 != 0))) {
        maximumDay = 29;
    }
    return day <= maximumDay;
}

int valid_month(const char *month) {
    int year, monthNumber;
    char extra;
    if (month == NULL || strlen(month) != 7) {
        return 0;
    }
    if (sscanf(month, "%4d-%2d%c", &year, &monthNumber, &extra) != 2) {
        return 0;
    }
    return year >= 1900 && year <= 2200 && monthNumber >= 1 && monthNumber <= 12;
}

void read_date(const char *prompt, char *buffer, size_t size) {
    while (1) {
        read_text(prompt, buffer, size);
        if (valid_date(buffer)) {
            return;
        }
        printf("  Invalid date. Use YYYY-MM-DD (example: 2026-11-10).\n");
    }
}

void read_month(const char *prompt, char *buffer, size_t size) {
    while (1) {
        read_text(prompt, buffer, size);
        if (valid_month(buffer)) {
            return;
        }
        printf("  Invalid month. Use YYYY-MM (example: 2026-11).\n");
    }
}

void today_text(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local == NULL) {
        copy_text(buffer, size, "1970-01-01");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d", local);
}

void current_month_text(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local == NULL) {
        copy_text(buffer, size, "1970-01");
        return;
    }
    strftime(buffer, size, "%Y-%m", local);
}

void current_timestamp_text(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local == NULL) {
        copy_text(buffer, size, "1970-01-01 00:00:00");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local);
}

int days_until_date(const char *date) {
    struct tm target;
    struct tm today;
    time_t targetTime;
    time_t todayTime;
    time_t now;

    if (!valid_date(date)) {
        return -999999;
    }
    memset(&target, 0, sizeof(target));
    memset(&today, 0, sizeof(today));
    if (sscanf(date, "%d-%d-%d", &target.tm_year, &target.tm_mon, &target.tm_mday) != 3) {
        return -999999;
    }
    target.tm_year -= 1900;
    target.tm_mon -= 1;
    target.tm_hour = 12;
    target.tm_isdst = -1;

    now = time(NULL);
    {
        struct tm *local = localtime(&now);
        if (local == NULL) {
            return -999999;
        }
        today = *local;
    }
    today.tm_hour = 12;
    today.tm_min = 0;
    today.tm_sec = 0;
    today.tm_isdst = -1;

    targetTime = mktime(&target);
    todayTime = mktime(&today);
    if (targetTime == (time_t)-1 || todayTime == (time_t)-1) {
        return -999999;
    }
    return (int)((difftime(targetTime, todayTime) + 43200.0) / 86400.0);
}

void make_salt(char *buffer, size_t size) {
    unsigned long long value = (unsigned long long)time(NULL);
    int i;
    value ^= ((unsigned long long)rand() << 32);
    value ^= (unsigned long long)rand();
    for (i = 0; i < 16 && (size_t)(i + 1) < size; i++) {
        int digit = (int)(value & 0xF);
        buffer[i] = (char)(digit < 10 ? ('0' + digit) : ('a' + digit - 10));
        value >>= 4;
    }
    buffer[i] = '\0';
}

/*
Function Name: hash_password

Purpose:
Hash a password using FNV-1a (32-bit) with username and salt.
This is a temporary replacement for MD5 until a proper KDF is selected.

Working Process:
1. Initialize FNV-1a hash with the standard 32-bit offset basis.
2. Feed each byte of username, salt, and password into the FNV-1a mix
   (XOR with byte, multiply by FNV prime).
3. Format the resulting 32-bit hash as an 8-character lowercase hex string
   into the output buffer.
*/
void hash_password(const char *username, const char *salt,
                   const char *password, char *output, size_t outputSize) {
    const uint32_t FNV_OFFSET = 2166136261u;
    const uint32_t FNV_PRIME = 16777619u;
    uint32_t hash = FNV_OFFSET;
    const char *parts[3] = {username, salt, password};
    int partIndex;

    for (partIndex = 0; partIndex < 3; partIndex++) {
        const char *p = parts[partIndex];
        if (p == NULL) {
            continue;
        }
        while (*p != '\0') {
            hash ^= (uint32_t)(unsigned char)(*p++);
            hash *= FNV_PRIME;
        }
    }

    if (outputSize > 0) {
        snprintf(output, outputSize, "%08u", hash);
    }
}


int next_id_from_records(const void *records, size_t recordSize, int count) {
    int index;
    int maximum = 0;
    for (index = 0; index < count; index++) {
        int identifier;
        memcpy(&identifier, (const char *)records + (size_t)index * recordSize,
               sizeof(identifier));
        if (identifier > maximum) {
            maximum = identifier;
        }
    }
    return maximum + 1;
}

int text_equals_ignore_case(const char *left, const char *right) {
    unsigned char a;
    unsigned char b;
    if (left == NULL || right == NULL) {
        return 0;
    }
    while (*left != '\0' && *right != '\0') {
        a = (unsigned char)tolower((unsigned char)*left);
        b = (unsigned char)tolower((unsigned char)*right);
        if (a != b) {
            return 0;
        }
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

int text_contains_ignore_case(const char *haystack, const char *needle) {
    size_t haystackLength;
    size_t needleLength;
    size_t i;
    if (haystack == NULL || needle == NULL) {
        return 0;
    }
    haystackLength = strlen(haystack);
    needleLength = strlen(needle);
    if (needleLength == 0) {
        return 1;
    }
    if (needleLength > haystackLength) {
        return 0;
    }
    for (i = 0; i + needleLength <= haystackLength; i++) {
        size_t j;
        int matches = 1;
        for (j = 0; j < needleLength; j++) {
            if (tolower((unsigned char)haystack[i + j]) !=
                tolower((unsigned char)needle[j])) {
                matches = 0;
                break;
            }
        }
        if (matches) {
            return 1;
        }
    }
    return 0;
}

void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause_screen(void) {
    printf("\n  Press Enter to continue...");
    fflush(stdout);
    {
        char line[8];
        if (fgets(line, sizeof(line), stdin) == NULL) {
            g_inputEOF = 1;
        }
    }
}

void print_line(void) {
    printf("  ------------------------------------------------------------\n");
}

void print_separator(void) {
    printf("================================================================\n");
}

void print_banner(void) {
    printf("\n");
    print_separator();
    printf("                 A HOPE OF HUMANITY\n");
    printf("       Unified NGO Management System (C11 Console)\n");
    printf("     Pothoshishu | Biddhashrom | Hunger | Etim | Community\n");
    print_separator();
}

void print_heading(const char *title) {
    printf("\n");
    print_separator();
    printf("  %s\n", title);
    print_separator();
}

void print_success(const char *message) {
    printf("  [OK] %s\n", message);
}

void print_error(const char *message) {
    printf("  [ERROR] %s\n", message);
}

void print_warning(const char *message) {
    printf("  [WARNING] %s\n", message);
}

void print_info(const char *message) {
    printf("  [INFO] %s\n", message);
}

const char *role_name(Role role) {
    switch (role) {
        case ROLE_ADMIN: return "Administrator";
        case ROLE_NGO: return "NGO Partner / Community Leader";
        case ROLE_DONOR: return "Donor";
        case ROLE_VOLUNTEER: return "Volunteer";
        case ROLE_GUARDIAN: return "Guardian";
        case ROLE_BENEFICIARY: return "Beneficiary";
        default: return "Unknown";
    }
}

Role choose_role(int allowAdmin) {
    int choice;
    printf("\n  Available roles:\n");
    if (allowAdmin) {
        printf("   1. Administrator\n");
    }
    printf("   2. NGO Partner / Community Leader\n");
    printf("   3. Donor\n");
    printf("   4. Volunteer\n");
    printf("   5. Guardian\n");
    printf("   6. Beneficiary\n");
    while (1) {
        choice = read_int("  Choose role: ", 1, 6);
        if (choice == ROLE_ADMIN) {
            if (allowAdmin) {
                return ROLE_ADMIN;
            }
            printf("  Administrator registration is restricted. Choose another role.\n");
            continue;
        }
        if (choice >= ROLE_NGO && choice <= ROLE_BENEFICIARY) {
            return (Role)choice;
        }
        printf("  Invalid role choice.\n");
    }
}

int ensure_directory(const char *path) {
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    if (make_directory(path) == 0) {
        return 1;
    }
    return errno == EEXIST;
}

int ensure_data_directories(void) {
    int first = ensure_directory(DATA_DIR);
    int second = ensure_directory(REPORT_DIR);
    return first && second;
}

/* Exit check helpers */
int check_exit_text(const char *text) {
    return is_exit_input(text);
}

int check_exit_int(int value) {
    return g_inputEOF || value == 0; /* 0 often means minimum for exit */
}

int check_exit_double(double value) {
    return g_inputEOF || value == 0.0;
}

int check_exit_yes_no(int value) {
    return value == -1;
}
