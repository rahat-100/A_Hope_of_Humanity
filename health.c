#include "health.h"
#include "database.h"
#include "beneficiary.h"

static HealthProfile *health_profile_for(int beneficiaryID) {
    int index;
    for (index = 0; index < g_db.healthProfilesCount; index++) {
        if (g_db.healthProfiles[index].beneficiaryID == beneficiaryID) {
            return &g_db.healthProfiles[index];
        }
    }
    return NULL;
}

static void print_visits(int beneficiaryID) {
    int index;
    int found = 0;
    printf("\n  Medical / prescription history:\n");
    printf("  %-4s %-11s %-8s %-20s %-12s %s\n",
           "ID", "Date", "Time", "Doctor", "Status", "Diagnosis / prescription");
    print_line();
    for (index = 0; index < g_db.medicalVisitsCount; index++) {
        MedicalVisit *visit = &g_db.medicalVisits[index];
        if (visit->beneficiaryID != beneficiaryID) {
            continue;
        }
        printf("  %-4d %-11s %-8s %-20.20s %-12.12s %s\n",
               visit->id, visit->visitDate, visit->scheduledTime,
               visit->doctor, visit->status, visit->diagnosis);
        if (visit->prescription[0] != '\0') {
            printf("        Prescription: %s\n", visit->prescription);
        }
        if (visit->nextFollowUp[0] != '\0' &&
            !text_equals_ignore_case(visit->nextFollowUp, "N/A")) {
            printf("        Next follow-up: %s\n", visit->nextFollowUp);
        }
        found++;
    }
    if (!found) {
        print_info("No medical visits recorded.");
    }
}

void health_show_profile(int beneficiaryID) {
    HealthProfile *profile = health_profile_for(beneficiaryID);
    if (profile == NULL) {
        print_info("No health profile has been created for this beneficiary.");
        return;
    }
    printf("  Blood group: %s\n", profile->bloodGroup);
    printf("  Conditions: %s\n", profile->conditions);
    printf("  Allergies: %s\n", profile->allergies);
    printf("  Medications: %s\n", profile->medications);
    printf("  Last updated: %s\n", profile->updatedAt);
}

void health_view_beneficiary(int beneficiaryID, int includePrivateNotes) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    clear_screen();
    print_heading("Health Information");
    printf("  Beneficiary: %s (#%d, %s)\n", beneficiary->name,
           beneficiary->id, beneficiary->type);
    health_show_profile(beneficiaryID);
    if (includePrivateNotes) {
        print_visits(beneficiaryID);
    } else {
        int index;
        printf("\n  Upcoming appointments:\n");
        for (index = 0; index < g_db.medicalVisitsCount; index++) {
            MedicalVisit *visit = &g_db.medicalVisits[index];
            if (visit->beneficiaryID == beneficiaryID &&
                text_equals_ignore_case(visit->status, "scheduled")) {
                printf("  %s %s - %s\n", visit->visitDate,
                       visit->scheduledTime, visit->doctor);
            }
        }
    }
}

static void create_or_update_health_profile(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    HealthProfile *profile;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    profile = health_profile_for(beneficiaryID);
    if (profile == NULL) {
        if (g_db.healthProfilesCount >= MAX_HEALTH_PROFILES) {
            print_error("Health profile storage is full.");
            return;
        }
        profile = &g_db.healthProfiles[g_db.healthProfilesCount];
        memset(profile, 0, sizeof(*profile));
        profile->id = next_id_from_records(g_db.healthProfiles,
                                           sizeof(g_db.healthProfiles[0]),
                                           g_db.healthProfilesCount);
        profile->beneficiaryID = beneficiaryID;
        g_db.healthProfilesCount++;
    }
    clear_screen();
    print_heading(profile->bloodGroup[0] == '\0' ?
                  "Create Health Profile" : "Update Health Profile");
    read_text("  Blood group: ", profile->bloodGroup, sizeof(profile->bloodGroup));
    read_text("  Medical conditions: ", profile->conditions,
              sizeof(profile->conditions));
    read_text("  Allergies: ", profile->allergies, sizeof(profile->allergies));
    read_text("  Current medications / schedule: ", profile->medications,
              sizeof(profile->medications));
    current_timestamp_text(profile->updatedAt, sizeof(profile->updatedAt));
    if (db_save_health_profiles()) {
        print_success("Health profile saved.");
        log_activity(g_session.userID, "Health", "Save health profile",
                     "Central health profile saved");
        if (beneficiary->guardianUserID > 0) {
            db_send_notification(beneficiary->guardianUserID, "Health profile updated",
                                 "A health profile for your assigned beneficiary was updated.");
        }
    } else {
        print_error("Health profile could not be saved.");
    }
}

static void schedule_appointment(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    MedicalVisit *visit;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    if (g_db.medicalVisitsCount >= MAX_MEDICAL_VISITS) {
        print_error("Medical visit storage is full.");
        return;
    }
    clear_screen();
    visit = &g_db.medicalVisits[g_db.medicalVisitsCount];
    memset(visit, 0, sizeof(*visit));
    visit->id = next_id_from_records(g_db.medicalVisits,
                                     sizeof(g_db.medicalVisits[0]),
                                     g_db.medicalVisitsCount);
    visit->beneficiaryID = beneficiaryID;
    read_text("  Doctor name: ", visit->doctor, sizeof(visit->doctor));
    read_date("  Appointment date (YYYY-MM-DD): ", visit->visitDate,
              sizeof(visit->visitDate));
    read_text("  Time (example 10:30): ", visit->scheduledTime,
              sizeof(visit->scheduledTime));
    copy_text(visit->diagnosis, sizeof(visit->diagnosis), "Appointment scheduled");
    copy_text(visit->nextFollowUp, sizeof(visit->nextFollowUp), "N/A");
    copy_text(visit->status, sizeof(visit->status), "Scheduled");
    g_db.medicalVisitsCount++;
    if (!db_save_medical_visits()) {
        g_db.medicalVisitsCount--;
        print_error("Appointment could not be saved.");
        return;
    }
    print_success("Appointment scheduled.");
    if (beneficiary->guardianUserID > 0) {
        char message[300];
        snprintf(message, sizeof(message),
                 "Appointment for %s on %s at %s with %s.",
                 beneficiary->name, visit->visitDate, visit->scheduledTime,
                 visit->doctor);
        db_send_notification(beneficiary->guardianUserID,
                             "Medical appointment", message);
    }
    log_activity(g_session.userID, "Health", "Schedule appointment",
                 "Medical appointment scheduled");
}

static void complete_appointment(void) {
    int id = read_int("  Medical visit ID: ", 1, INT_MAX);
    int index;
    MedicalVisit *visit = NULL;
    char followUp[11];
    for (index = 0; index < g_db.medicalVisitsCount; index++) {
        if (g_db.medicalVisits[index].id == id) {
            visit = &g_db.medicalVisits[index];
            break;
        }
    }
    if (visit == NULL) {
        print_error("Medical visit not found.");
        return;
    }
    clear_screen();
    read_text("  Diagnosis / treatment notes: ", visit->diagnosis,
              sizeof(visit->diagnosis));
    read_text("  Prescription / medicine schedule: ", visit->prescription,
              sizeof(visit->prescription));
    while (1) {
        read_optional_text("  Next follow-up date (YYYY-MM-DD, blank for none): ",
                           followUp, sizeof(followUp));
        if (followUp[0] == '\0' || valid_date(followUp)) {
            break;
        }
        print_error("Invalid date. Use YYYY-MM-DD or leave blank.");
    }
    copy_text(visit->nextFollowUp, sizeof(visit->nextFollowUp),
              followUp[0] == '\0' ? "N/A" : followUp);
    copy_text(visit->status, sizeof(visit->status), "Completed");
    if (db_save_medical_visits()) {
        Beneficiary *beneficiary = db_find_beneficiary(visit->beneficiaryID);
        print_success("Appointment completed and history updated.");
        if (beneficiary != NULL && beneficiary->guardianUserID > 0) {
            db_send_notification(beneficiary->guardianUserID,
                                 "Medical update",
                                 "A medical visit was completed and a prescription was recorded.");
        }
        log_activity(g_session.userID, "Health", "Complete appointment",
                     "Medical history and prescription updated");
    } else {
        print_error("Medical record could not be saved.");
    }
}

static void view_history(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    if (db_find_beneficiary(beneficiaryID) == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    clear_screen();
    health_view_beneficiary(beneficiaryID, 1);
}

void health_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Centralized Health Management (FR-08)");
        printf("  1. View health profile and history\n");
        printf("  2. Create/update health profile\n");
        printf("  3. Schedule doctor appointment\n");
        printf("  4. Complete appointment / record prescription\n");
        printf("  5. View medical history only\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1: {
                int id = read_int("  Beneficiary ID: ", 1, INT_MAX);
                health_view_beneficiary(id, 1);
                pause_screen();
                break;
            }
            case 2: create_or_update_health_profile(); pause_screen(); break;
            case 3: schedule_appointment(); pause_screen(); break;
            case 4: complete_appointment(); pause_screen(); break;
            case 5: view_history(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void health_guardian_menu(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Guardian Health Access");
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        if (db_is_guardian_of(g_session.userID, beneficiary->id)) {
            health_view_beneficiary(beneficiary->id, 1);
            print_line();
            found++;
        }
    }
    if (!found) {
        print_info("No assigned beneficiary is available for your account.");
    }
}

void health_beneficiary_menu(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    if (id == 0) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    clear_screen();
    health_view_beneficiary(id, 1);
}
