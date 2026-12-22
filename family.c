#include "family.h"
#include "database.h"
#include "beneficiary.h"

static FamilyProfile *family_for(int beneficiaryID) {
    int index;
    for (index = 0; index < g_db.familiesCount; index++) {
        if (g_db.families[index].beneficiaryID == beneficiaryID) {
            return &g_db.families[index];
        }
    }
    return NULL;
}

void family_view_for_beneficiary(int beneficiaryID) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    FamilyProfile *family;
    int index;
    int visits = 0;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    family = family_for(beneficiaryID);
    clear_screen();
    print_heading("Family & Guardian Information");
    printf("  Beneficiary: %s (#%d)\n", beneficiary->name, beneficiary->id);
    if (family == NULL) {
        print_info("No family background record has been created.");
        return;
    }
    printf("  Family background: %s\n", family->background);
    printf("  Home address: %s\n", family->homeAddress);
    printf("  Contact: %s\n", family->contact);
    printf("  Guardian user ID: %d\n", family->guardianUserID);
    printf("  Last updated: %s\n", family->updatedAt);
    printf("\n  Home visit history:\n");
    for (index = 0; index < g_db.homeVisitsCount; index++) {
        HomeVisit *visit = &g_db.homeVisits[index];
        if (visit->beneficiaryID != beneficiaryID) {
            continue;
        }
        printf("  %s - %s: %s\n", visit->visitDate, visit->visitorName,
               visit->notes);
        if (visit->nextVisitDate[0] != '\0') {
            printf("        Next visit: %s\n", visit->nextVisitDate);
        }
        visits++;
    }
    if (visits == 0) {
        print_info("No home visits recorded.");
    }
}

static void create_or_update_family(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    FamilyProfile *family;
    int guardianID;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    family = family_for(beneficiaryID);
    if (family == NULL) {
        if (g_db.familiesCount >= MAX_FAMILIES) {
            print_error("Family profile storage is full.");
            return;
        }
        family = &g_db.families[g_db.familiesCount];
        memset(family, 0, sizeof(*family));
        family->id = next_id_from_records(g_db.families,
                                          sizeof(g_db.families[0]),
                                          g_db.familiesCount);
        family->beneficiaryID = beneficiaryID;
        g_db.familiesCount++;
    }
    clear_screen();
    read_text("  Family background: ", family->background,
              sizeof(family->background));
    read_text("  Home address: ", family->homeAddress,
              sizeof(family->homeAddress));
    read_text("  Family contact: ", family->contact, sizeof(family->contact));
    guardianID = read_int("  Guardian user ID (0 if none): ", 0, MAX_USERS);
    if (guardianID > 0) {
        User *guardian = db_find_user(guardianID);
        if (guardian == NULL || guardian->role != ROLE_GUARDIAN || !guardian->active) {
            print_warning("Guardian ignored: ID must be an active Guardian user.");
        } else {
            family->guardianUserID = guardianID;
        }
    }
    current_timestamp_text(family->updatedAt, sizeof(family->updatedAt));
    if (!db_save_families()) {
        print_error("Family profile could not be saved.");
        return;
    }
    if (family->guardianUserID > 0) {
        beneficiary_assign_guardian(beneficiaryID, family->guardianUserID,
                                    g_session.userID);
    }
    print_success("Family background saved.");
    log_activity(g_session.userID, "Family", "Save family profile",
                 "Family background created or updated");
}

static void record_home_visit(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    HomeVisit *visit;
    char nextVisit[11];
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    if (g_db.homeVisitsCount >= MAX_HOME_VISITS) {
        print_error("Home visit storage is full.");
        return;
    }
    clear_screen();
    visit = &g_db.homeVisits[g_db.homeVisitsCount];
    memset(visit, 0, sizeof(*visit));
    visit->id = next_id_from_records(g_db.homeVisits,
                                     sizeof(g_db.homeVisits[0]),
                                     g_db.homeVisitsCount);
    visit->beneficiaryID = beneficiaryID;
    read_text("  Visitor name: ", visit->visitorName, sizeof(visit->visitorName));
    read_date("  Visit date (YYYY-MM-DD): ", visit->visitDate,
              sizeof(visit->visitDate));
    read_text("  Visit notes: ", visit->notes, sizeof(visit->notes));
    while (1) {
        read_optional_text("  Next visit date (blank if none): ",
                           nextVisit, sizeof(nextVisit));
        if (nextVisit[0] == '\0' || valid_date(nextVisit)) {
            break;
        }
        print_error("Invalid date.");
    }
    copy_text(visit->nextVisitDate, sizeof(visit->nextVisitDate), nextVisit);
    g_db.homeVisitsCount++;
    if (!db_save_home_visits()) {
        g_db.homeVisitsCount--;
        print_error("Home visit could not be saved.");
        return;
    }
    print_success("Home visit recorded.");
    if (beneficiary->guardianUserID > 0) {
        char message[400];
        snprintf(message, sizeof(message),
                 "A home visit for %.80s was recorded on %s: %.200s",
                 beneficiary->name, visit->visitDate, visit->notes);
        db_send_notification(beneficiary->guardianUserID,
                             "Home visit update", message);
    }
    log_activity(g_session.userID, "Family", "Record home visit",
                 "Home visit recorded");
}

static void send_guardian_notification(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    char title[120];
    char message[300];
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    if (beneficiary->guardianUserID <= 0) {
        print_error("No guardian is assigned to this beneficiary.");
        return;
    }
    clear_screen();
    read_text("  Notification title: ", title, sizeof(title));
    read_text("  Message: ", message, sizeof(message));
    db_send_notification(beneficiary->guardianUserID, title, message);
    print_success("Guardian notified.");
}

void family_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Family & Guardian Management (FR-09)");
        printf("  1. Create/update family background\n");
        printf("  2. View family and home visits\n");
        printf("  3. Record home visit\n");
        printf("  4. Assign guardian\n");
        printf("  5. Send guardian notification\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1: create_or_update_family(); pause_screen(); break;
            case 2: {
                int id = read_int("  Beneficiary ID: ", 1, INT_MAX);
                family_view_for_beneficiary(id);
                pause_screen();
                break;
            }
            case 3: record_home_visit(); pause_screen(); break;
            case 4: {
                int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
                int guardianID = read_int("  Guardian user ID: ", 1, MAX_USERS);
                beneficiary_assign_guardian(beneficiaryID, guardianID,
                                            g_session.userID);
                pause_screen();
                break;
            }
            case 5: send_guardian_notification(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void family_guardian_menu(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Family Records for Assigned Beneficiaries");
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        if (db_is_guardian_of(g_session.userID, beneficiary->id)) {
            family_view_for_beneficiary(beneficiary->id);
            print_line();
            found++;
        }
    }
    if (!found) {
        print_info("No assigned beneficiary is available.");
    }
}
