#include "reports.h"
#include "database.h"
#include "auth.h"

static int starts_with_text(const char *text, const char *prefix) {
    size_t length = strlen(prefix);
    return strncmp(text, prefix, length) == 0;
}

void system_statistics(void) {
    int index;
    double money = 0.0;
    double foodStock = 0.0;
    double foodWaste = 0.0;
    int openTickets = 0;
    int openEmergencies = 0;
    int activeSponsorships = 0;
    int completedTasks = 0;
    int lowStock = 0;
    int expiring = 0;

    for (index = 0; index < g_db.donationsCount; index++) {
        if (text_equals_ignore_case(g_db.donations[index].status, "completed")) {
            money += g_db.donations[index].amount;
        }
    }
    for (index = 0; index < g_db.inventoryCount; index++) {
        foodStock += g_db.inventory[index].quantityKg;
        foodWaste += g_db.inventory[index].wastedKg;
        if (g_db.inventory[index].quantityKg < 10.0) {
            lowStock++;
        }
        if (g_db.inventory[index].expiryDate[0] != '\0') {
            int days = days_until_date(g_db.inventory[index].expiryDate);
            if (days >= 0 && days <= 30) {
                expiring++;
            }
        }
    }
    for (index = 0; index < g_db.ticketsCount; index++) {
        if (!text_equals_ignore_case(g_db.tickets[index].status, "resolved") &&
            !text_equals_ignore_case(g_db.tickets[index].status, "closed")) {
            openTickets++;
        }
    }
    for (index = 0; index < g_db.emergenciesCount; index++) {
        if (!text_equals_ignore_case(g_db.emergencies[index].status, "resolved") &&
            !text_equals_ignore_case(g_db.emergencies[index].status, "closed")) {
            openEmergencies++;
        }
    }
    for (index = 0; index < g_db.sponsorshipsCount; index++) {
        if (text_equals_ignore_case(g_db.sponsorships[index].status, "active")) {
            activeSponsorships++;
        }
    }
    for (index = 0; index < g_db.tasksCount; index++) {
        if (text_equals_ignore_case(g_db.tasks[index].status, "completed")) {
            completedTasks++;
        }
    }

    clear_screen();

    print_heading("System Statistics & Analytics (FR-12)");
    printf("  Users: %d total, %d active\n", g_db.usersCount,
           db_count_active_users_by_role(ROLE_ADMIN) +
           db_count_active_users_by_role(ROLE_NGO) +
           db_count_active_users_by_role(ROLE_DONOR) +
           db_count_active_users_by_role(ROLE_VOLUNTEER) +
           db_count_active_users_by_role(ROLE_GUARDIAN) +
           db_count_active_users_by_role(ROLE_BENEFICIARY));
    printf("  NGOs: %d | Volunteers: %d | Campaigns: %d\n",
           g_db.ngosCount, g_db.volunteersCount, g_db.campaignsCount);
    printf("  Beneficiaries: %d | Sponsorships active: %d\n",
           g_db.beneficiariesCount, activeSponsorships);
    printf("  Donations: %d | Completed monetary total: %.2f BDT\n",
           g_db.donationsCount, money);
    printf("  Health profiles: %d | Appointments/visits: %d\n",
           g_db.healthProfilesCount, g_db.medicalVisitsCount);
    printf("  Education records: %d | Family profiles: %d\n",
           g_db.educationRecordsCount, g_db.familiesCount);
    printf("  Emergency alerts open: %d | Support tickets open: %d\n",
           openEmergencies, openTickets);
    printf("  Street children: %d | Elderly: %d\n",
           g_db.streetChildrenCount, g_db.elderlyProfilesCount);
    printf("  Food stock: %.2f kg | Wasted: %.2f kg | Low stock items: %d\n",
           foodStock, foodWaste, lowStock);
    printf("  Inventory expiring within 30 days: %d\n", expiring);
    printf("  Distributions: %d | Food donor matches: %d\n",
           g_db.distributionsCount, g_db.foodMatchesCount);
    printf("  Orphan financial-aid records: %d | Personal needs: %d\n",
           g_db.financialAidCount, g_db.personalNeedsCount);
    printf("  Volunteer tasks completed: %d / %d\n",
           completedTasks, g_db.tasksCount);
    printf("  Notifications: %d | Activity records: %d\n",
           g_db.notificationsCount, g_db.activitiesCount);
}

static void count_new_records(const char *month, int *users, int *beneficiaries,
                              int *emergencies) {
    int index;
    *users = 0;
    *beneficiaries = 0;
    *emergencies = 0;
    for (index = 0; index < g_db.usersCount; index++) {
        if (starts_with_text(g_db.users[index].createdAt, month)) (*users)++;
    }
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        if (starts_with_text(g_db.beneficiaries[index].createdAt, month)) {
            (*beneficiaries)++;
        }
    }
    for (index = 0; index < g_db.emergenciesCount; index++) {
        if (starts_with_text(g_db.emergencies[index].createdAt, month)) {
            (*emergencies)++;
        }
    }
}

int generate_monthly_report(const char *month) {
    char path[MAX_PATH_TEXT];
    char stamp[32];
    char displayPath[MAX_PATH_TEXT];
    FILE *report;
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    int index;
    int newUsers;
    int newBeneficiaries;
    int newEmergencies;
    int donationCount = 0;
    double money = 0.0;
    double foodQty = 0.0;
    int distributed = 0;
    double distributedKg = 0.0;
    int aidPaid = 0;
    double aidAmount = 0.0;
    int needsFulfilled = 0;
    int careSummaryCount = 0;
    int activityCount = 0;
    int activeSponsorships = 0;

    if (!auth_require_admin()) {
        return 0;
    }
    if (!valid_month(month)) {
        print_error("Invalid report month.");
        return 0;
    }
    strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", local);
    snprintf(path, sizeof(path), "%s/monthly_%s_%s.txt", REPORT_DIR, month, stamp);
    report = fopen(path, "w");
    if (report == NULL) {
        print_error("Could not create the report file.");
        return 0;
    }
    count_new_records(month, &newUsers, &newBeneficiaries, &newEmergencies);
    for (index = 0; index < g_db.donationsCount; index++) {
        Donation *donation = &g_db.donations[index];
        if (starts_with_text(donation->date, month) &&
            text_equals_ignore_case(donation->status, "completed")) {
            donationCount++;
            money += donation->amount;
            foodQty += donation->quantity;
        }
    }
    for (index = 0; index < g_db.distributionsCount; index++) {
        RationDistribution *distribution = &g_db.distributions[index];
        if (starts_with_text(distribution->distributedDate, month) &&
            text_equals_ignore_case(distribution->status, "distributed")) {
            distributed++;
            distributedKg += distribution->quantityKg;
        }
    }
    for (index = 0; index < g_db.financialAidCount; index++) {
        FinancialAid *aid = &g_db.financialAid[index];
        if (starts_with_text(aid->aidDate, month) &&
            text_equals_ignore_case(aid->status, "paid")) {
            aidPaid++;
            aidAmount += aid->amount;
        }
    }
    for (index = 0; index < g_db.personalNeedsCount; index++) {
        if (starts_with_text(g_db.personalNeeds[index].requestDate, month) &&
            text_equals_ignore_case(g_db.personalNeeds[index].status, "fulfilled")) {
            needsFulfilled++;
        }
    }
    for (index = 0; index < g_db.careSummariesCount; index++) {
        if (strcmp(g_db.careSummaries[index].month, month) == 0) {
            careSummaryCount++;
        }
    }
    for (index = 0; index < g_db.activitiesCount; index++) {
        if (starts_with_text(g_db.activities[index].createdAt, month)) {
            activityCount++;
        }
    }
    for (index = 0; index < g_db.sponsorshipsCount; index++) {
        if (text_equals_ignore_case(g_db.sponsorships[index].status, "active")) {
            activeSponsorships++;
        }
    }

    fprintf(report, "A HOPE OF HUMANITY\n");
    fprintf(report, "Monthly Progress Report: %s\n", month);
    fprintf(report, "Generated: %s\n", stamp);
    fprintf(report, "==================================================\n\n");
    fprintf(report, "COMMUNITY & USERS\n");
    fprintf(report, "  New user accounts: %d\n", newUsers);
    fprintf(report, "  New beneficiary profiles: %d\n", newBeneficiaries);
    fprintf(report, "  Total registered users: %d\n", g_db.usersCount);
    fprintf(report, "  Total beneficiary profiles: %d\n", g_db.beneficiariesCount);
    fprintf(report, "  NGOs: %d | Volunteers: %d | Campaigns: %d\n\n",
            g_db.ngosCount, g_db.volunteersCount, g_db.campaignsCount);
    fprintf(report, "DONATIONS\n");
    fprintf(report, "  Completed donations this month: %d\n", donationCount);
    fprintf(report, "  Monetary value this month: %.2f BDT\n", money);
    fprintf(report, "  Food/other quantity this month: %.2f\n", foodQty);
    fprintf(report, "  Active sponsorship relationships: %d\n\n",
            activeSponsorships);
    fprintf(report, "RELIEF & CARE\n");
    fprintf(report, "  Ration distributions: %d (%.2f kg)\n",
            distributed, distributedKg);
    fprintf(report, "  Food stock remaining: ");
    {
        double stock = 0.0;
        for (index = 0; index < g_db.inventoryCount; index++) {
            stock += g_db.inventory[index].quantityKg;
        }
        fprintf(report, "%.2f kg\n", stock);
    }
    fprintf(report, "  Elderly monthly care summaries: %d\n", careSummaryCount);
    fprintf(report, "  Orphan financial-aid payments: %d (%.2f BDT)\n",
            aidPaid, aidAmount);
    fprintf(report, "  Personal needs fulfilled: %d\n\n", needsFulfilled);
    fprintf(report, "SAFETY & SUPPORT\n");
    fprintf(report, "  New emergency alerts: %d\n", newEmergencies);
    fprintf(report, "  Total emergency records: %d\n", g_db.emergenciesCount);
    fprintf(report, "  Support tickets: %d\n", g_db.ticketsCount);
    fprintf(report, "  Street children records: %d\n",
            g_db.streetChildrenCount);
    fprintf(report, "  Child protection incidents: %d\n\n",
            g_db.protectionIncidentsCount);
    fprintf(report, "SYSTEM ACTIVITY\n");
    fprintf(report, "  Audit/activity entries this month: %d\n", activityCount);
    fprintf(report, "  Total stored notifications: %d\n",
            g_db.notificationsCount);
    fprintf(report, "\nEND OF REPORT\n");
    fclose(report);

    print_success("Monthly report generated.");
    printf("  Saved to: %s\n\n", path);
    copy_text(displayPath, sizeof(displayPath), path);
    {
        FILE *display = fopen(displayPath, "r");
        char line[500];
        if (display != NULL) {
            while (fgets(line, sizeof(line), display) != NULL) {
                printf("%s", line);
            }
            fclose(display);
        }
    }
    log_activity(g_session.userID, "Reports", "Monthly report",
                 "Monthly progress report generated");
    return 1;
}

void reports_activity_summary(void) {
    int index;
    int start = g_db.activitiesCount > 100 ?
                g_db.activitiesCount - 100 : 0;
    clear_screen();
    print_heading("Activity Summary (latest 100 entries)");
    for (index = start; index < g_db.activitiesCount; index++) {
        ActivityLog *log = &g_db.activities[index];
        printf("  %s | user #%d | %s | %s | %s\n",
               log->createdAt, log->userID, log->module, log->action,
               log->details);
    }
    if (g_db.activitiesCount == 0) {
        print_info("No activity records.");
    }
}

void reports_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Reports & Analytics (FR-12)");
        printf("  1. System statistics\n");
        printf("  2. Generate monthly progress report\n");
        printf("  3. Activity summary\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: system_statistics(); pause_screen(); break;
            case 2: {
                char month[8];
                read_month("  Report month (YYYY-MM): ", month, sizeof(month));
                generate_monthly_report(month);
                pause_screen();
                break;
            }
            case 3: reports_activity_summary(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void backup_data(void) {
    char stamp[32];
    char backupDir[MAX_PATH_TEXT];
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    const char *files[] = {
        "users.dat", "ngos.dat", "volunteers.dat", "beneficiaries.dat",
        "donations.dat", "campaigns.dat", "notifications.dat", "activities.dat"
    };
    int i;
    int count = 0;
    if (!auth_require_admin()) {
        return;
    }
    clear_screen();
    print_heading("Backup Data");
    if (local == NULL) {
        print_error("Could not determine current time.");
        return;
    }
    strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", local);
    snprintf(backupDir, sizeof(backupDir), "data/backup_%s", stamp);
    ensure_directory(backupDir);
    for (i = 0; i < 8; i++) {
        char src[MAX_PATH_TEXT];
        char dst[MAX_PATH_TEXT + 16];
        FILE *in;
        FILE *out;
        char buf[4096];
        size_t n;
        snprintf(src, sizeof(src), "data/%s", files[i]);
        snprintf(dst, sizeof(dst), "%s/%s", backupDir, files[i]);
        in = fopen(src, "rb");
        if (in == NULL) continue;
        out = fopen(dst, "wb");
        if (out == NULL) { fclose(in); continue; }
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
            fwrite(buf, 1, n, out);
        }
        fclose(in);
        fclose(out);
        count++;
    }
    print_success("Backup created.");
    printf("  Location: %s\n", backupDir);
    printf("  Files backed up: %d\n", count);
    log_activity(g_session.userID, "Admin", "Backup", "Data backup created");
}

void global_search(void) {
    char needle[128];
    int index;
    int found = 0;
    if (!auth_require_admin()) {
        return;
    }
    clear_screen();
    print_heading("Global Search");
    read_text("  Search term (name, username, email): ", needle, sizeof(needle));
    if (needle[0] == '\0') {
        print_info("Empty search term.");
        return;
    }
    printf("\n  USERS:\n");
    for (index = 0; index < g_db.usersCount; index++) {
        if (text_contains_ignore_case(g_db.users[index].fullName, needle) ||
            text_contains_ignore_case(g_db.users[index].username, needle) ||
            text_contains_ignore_case(g_db.users[index].email, needle)) {
            printf("    #%d %s (%s) - %s\n", g_db.users[index].id,
                   g_db.users[index].fullName, g_db.users[index].username,
                   role_name(g_db.users[index].role));
            found++;
        }
    }
    printf("\n  NGOS:\n");
    for (index = 0; index < g_db.ngosCount; index++) {
        if (text_contains_ignore_case(g_db.ngos[index].name, needle) ||
            text_contains_ignore_case(g_db.ngos[index].focusArea, needle)) {
            printf("    #%d %s - %s\n", g_db.ngos[index].id,
                   g_db.ngos[index].name, g_db.ngos[index].focusArea);
            found++;
        }
    }
    printf("\n  BENEFICIARIES:\n");
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        if (text_contains_ignore_case(g_db.beneficiaries[index].type, needle) ||
            text_contains_ignore_case(g_db.beneficiaries[index].location, needle) ||
            text_contains_ignore_case(g_db.beneficiaries[index].needs, needle)) {
            printf("    #%d type=%s loc=%s\n", g_db.beneficiaries[index].id,
                   g_db.beneficiaries[index].type,
                   g_db.beneficiaries[index].location);
            found++;
        }
    }
    if (found == 0) {
        print_info("No matches found.");
    } else {
        printf("\n  Total matches: %d\n", found);
    }
    log_activity(g_session.userID, "Admin", "Global search", needle);
}
