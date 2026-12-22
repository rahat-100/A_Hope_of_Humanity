#include "education.h"
#include "database.h"
#include "beneficiary.h"

static EducationRecord *education_for(int beneficiaryID) {
    int index;
    for (index = 0; index < g_db.educationRecordsCount; index++) {
        if (g_db.educationRecords[index].beneficiaryID == beneficiaryID) {
            return &g_db.educationRecords[index];
        }
    }
    return NULL;
}

void education_view_for_beneficiary(int beneficiaryID) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    EducationRecord *record;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    record = education_for(beneficiaryID);
    clear_screen();
    print_heading("Education & Skill Training Record (FR-10)");
    printf("  Beneficiary: %s (#%d)\n", beneficiary->name, beneficiary->id);
    if (record == NULL) {
        print_info("No education record has been created.");
        return;
    }
    printf("  Institution: %s\n", record->institution);
    printf("  Enrollment status: %s\n", record->enrollmentStatus);
    printf("  Grade / class: %s\n", record->grade);
    printf("  Academic year: %s\n", record->year);
    printf("  Scholarship information: %s\n", record->scholarshipInfo);
    printf("  Vocational program: %s\n", record->vocationalProgram);
    printf("  Training progress: %s\n", record->progress);
    printf("  Updated: %s\n", record->updatedAt);
}

static void create_or_update_education(void) {
    int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    EducationRecord *record;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    record = education_for(beneficiaryID);
    if (record == NULL) {
        if (g_db.educationRecordsCount >= MAX_EDUCATION) {
            print_error("Education storage is full.");
            return;
        }
        record = &g_db.educationRecords[g_db.educationRecordsCount];
        memset(record, 0, sizeof(*record));
        record->id = next_id_from_records(g_db.educationRecords,
                                          sizeof(g_db.educationRecords[0]),
                                          g_db.educationRecordsCount);
        record->beneficiaryID = beneficiaryID;
        g_db.educationRecordsCount++;
    }
    clear_screen();
    print_heading(record->institution[0] == '\0' ?
                  "Create Education Record" : "Update Education Record");
    read_text("  School / institution: ", record->institution,
              sizeof(record->institution));
    read_text("  Enrollment status (Enrolled/Dropped/Completed): ",
              record->enrollmentStatus, sizeof(record->enrollmentStatus));
    read_text("  Grade / class / result: ", record->grade, sizeof(record->grade));
    read_text("  Academic year: ", record->year, sizeof(record->year));
    read_text("  Scholarship information: ", record->scholarshipInfo,
              sizeof(record->scholarshipInfo));
    read_text("  Vocational training program (blank if none): ",
              record->vocationalProgram, sizeof(record->vocationalProgram));
    read_optional_text("  Training/academic progress: ", record->progress,
                       sizeof(record->progress));
    current_timestamp_text(record->updatedAt, sizeof(record->updatedAt));
    if (!db_save_education()) {
        print_error("Education record could not be saved.");
        return;
    }
    print_success("Education record saved.");
    if (beneficiary->guardianUserID > 0) {
        db_send_notification(beneficiary->guardianUserID,
                             "Education update",
                             "An education or skill-training record was updated.");
    }
    log_activity(g_session.userID, "Education", "Save education record",
                 "Education record created or updated");
}

static void list_education(void) {
    int index;
    clear_screen();
    print_heading("Education Records");
    printf("  %-4s %-22s %-24s %-15s %-14s %s\n",
           "ID", "Beneficiary", "Institution", "Grade", "Status", "Program");
    print_line();
    for (index = 0; index < g_db.educationRecordsCount; index++) {
        EducationRecord *record = &g_db.educationRecords[index];
        char name[100];
        db_beneficiary_name(record->beneficiaryID, name, sizeof(name));
        printf("  %-4d %-22.22s %-24.24s %-15.15s %-14.14s %.25s\n",
               record->id, name, record->institution, record->grade,
               record->enrollmentStatus, record->vocationalProgram);
    }
    if (g_db.educationRecordsCount == 0) {
        print_info("No education records found.");
    }
}

void education_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Education & Skill Training (FR-10)");
        printf("  1. Create/update education record\n");
        printf("  2. View record for a beneficiary\n");
        printf("  3. List all education records\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: create_or_update_education(); pause_screen(); break;
            case 2: {
                int id = read_int("  Beneficiary ID: ", 1, INT_MAX);
                education_view_for_beneficiary(id);
                pause_screen();
                break;
            }
            case 3: list_education(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void education_guardian_menu(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Education Progress for Assigned Beneficiaries");
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        if (db_is_guardian_of(g_session.userID, beneficiary->id)) {
            education_view_for_beneficiary(beneficiary->id);
            print_line();
            found++;
        }
    }
    if (!found) {
        print_info("No assigned beneficiary is available.");
    }
}

void education_beneficiary_menu(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    if (id == 0) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    clear_screen();
    education_view_for_beneficiary(id);
}
