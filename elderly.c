#include "elderly.h"
#include "database.h"
#include "beneficiary.h"
#include "donation.h"

static ElderlyProfile *elderly_by_id(int id) {
    int index;
    for (index = 0; index < g_db.elderlyProfilesCount; index++) {
        if (g_db.elderlyProfiles[index].id == id) {
            return &g_db.elderlyProfiles[index];
        }
    }
    return NULL;
}

static ElderlyProfile *elderly_by_beneficiary(int beneficiaryID) {
    int index;
    for (index = 0; index < g_db.elderlyProfilesCount; index++) {
        if (g_db.elderlyProfiles[index].beneficiaryID == beneficiaryID) {
            return &g_db.elderlyProfiles[index];
        }
    }
    return NULL;
}

static int add_elderly_profile_for_beneficiary(int beneficiaryID) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    ElderlyProfile *profile;
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return 0;
    }
    if (elderly_by_beneficiary(beneficiaryID) != NULL) {
        print_error("This beneficiary already has an elderly care profile.");
        return 0;
    }
    if (g_db.elderlyProfilesCount >= MAX_ELDERLY) {
        print_error("Elderly care storage is full.");
        return 0;
    }
    profile = &g_db.elderlyProfiles[g_db.elderlyProfilesCount];
    memset(profile, 0, sizeof(*profile));
    profile->id = next_id_from_records(g_db.elderlyProfiles,
                                       sizeof(g_db.elderlyProfiles[0]),
                                       g_db.elderlyProfilesCount);
    profile->beneficiaryID = beneficiaryID;
    read_text("  Room number: ", profile->roomNo, sizeof(profile->roomNo));
    profile->monthlyFee = read_double("  Monthly residential care fee (BDT): ",
                                      0.0, 1000000.0);
    read_text("  Care notes: ", profile->careNotes, sizeof(profile->careNotes));
    current_timestamp_text(profile->updatedAt, sizeof(profile->updatedAt));
    g_db.elderlyProfilesCount++;
    if (!db_save_elderly()) {
        g_db.elderlyProfilesCount--;
        print_error("Elderly care profile could not be saved.");
        return 0;
    }
    print_success("Elderly care profile created.");
    log_activity(g_session.userID, "Elderly Care", "Create care profile",
                 "Elderly resident profile created");
    return profile->id;
}

void elderly_view_resident(int elderlyID) {
    ElderlyProfile *profile = elderly_by_id(elderlyID);
    Beneficiary *beneficiary;
    int index;
    int foundFee = 0;
    if (profile == NULL) {
        print_error("Elderly profile not found.");
        return;
    }
    beneficiary = db_find_beneficiary(profile->beneficiaryID);
    clear_screen();
    print_heading("Elderly Resident Care Profile");
    printf("  Elderly profile ID: %d | Beneficiary ID: %d\n", profile->id,
           profile->beneficiaryID);
    if (beneficiary != NULL) {
        printf("  Name: %s | Age: %d | Gender: %s\n", beneficiary->name,
               beneficiary->age, beneficiary->gender);
        printf("  Family contact: %s | Guardian user ID: %d\n",
               beneficiary->location, beneficiary->guardianUserID);
    }
    printf("  Room: %s | Monthly fee: %.2f BDT\n", profile->roomNo,
           profile->monthlyFee);
    printf("  Care notes: %s\n", profile->careNotes);
    printf("  Updated: %s\n", profile->updatedAt);
    printf("\n  Billing history:\n");
    for (index = 0; index < g_db.careFeesCount; index++) {
        CareFee *fee = &g_db.careFees[index];
        if (fee->elderlyID != elderlyID) continue;
        printf("  %s  Due %.2f  Paid %.2f  Status %s  Payment date %s\n",
               fee->month, fee->amountDue, fee->amountPaid, fee->status,
               fee->paymentDate[0] == '\0' ? "-" : fee->paymentDate);
        foundFee++;
    }
    if (!foundFee) print_info("No bills recorded.");
}

void elderly_list_residents(void) {
    int index;
    clear_screen();
    print_heading("Elderly Residents");
    printf("  %-4s %-6s %-25s %-10s %12s %s\n",
           "ID", "Benef", "Name", "Room", "Monthly fee", "Status");
    print_line();
    for (index = 0; index < g_db.elderlyProfilesCount; index++) {
        ElderlyProfile *profile = &g_db.elderlyProfiles[index];
        Beneficiary *beneficiary = db_find_beneficiary(profile->beneficiaryID);
        printf("  %-4d %-6d %-25.25s %-10.10s %12.2f %s\n",
               profile->id, profile->beneficiaryID,
               beneficiary != NULL ? beneficiary->name : "Unknown",
               profile->roomNo, profile->monthlyFee,
               beneficiary != NULL ? beneficiary->status : "Unknown");
    }
    if (g_db.elderlyProfilesCount == 0) {
        print_info("No elderly residents registered.");
    }
}

static void register_elderly_resident(void) {
    int beneficiaryID = beneficiary_create_record(0, "Elderly",
                                                  g_session.userID);
    if (beneficiaryID > 0) {
        add_elderly_profile_for_beneficiary(beneficiaryID);
    }
}

static void create_care_fee(void) {
    int elderlyID;
    char month[8];
    double amount;
    CareFee *fee;
    int index;
    if (elderly_by_id(elderlyID = read_int("  Elderly profile ID: ", 1, INT_MAX)) == NULL) {
        print_error("Elderly profile not found.");
        return;
    }
    read_month("  Billing month (YYYY-MM): ", month, sizeof(month));
    for (index = 0; index < g_db.careFeesCount; index++) {
        if (g_db.careFees[index].elderlyID == elderlyID &&
            strcmp(g_db.careFees[index].month, month) == 0) {
            print_error("A fee record already exists for this resident and month.");
            return;
        }
    }
    if (g_db.careFeesCount >= MAX_CARE_FEES) {
        print_error("Care fee storage is full.");
        return;
    }
    amount = read_double("  Amount due (BDT): ", 0.0, 1000000.0);
    fee = &g_db.careFees[g_db.careFeesCount];
    memset(fee, 0, sizeof(*fee));
    fee->id = next_id_from_records(g_db.careFees, sizeof(g_db.careFees[0]),
                                   g_db.careFeesCount);
    fee->elderlyID = elderlyID;
    copy_text(fee->month, sizeof(fee->month), month);
    fee->amountDue = amount;
    fee->amountPaid = 0.0;
    copy_text(fee->status, sizeof(fee->status), "Unpaid");
    g_db.careFeesCount++;
    if (!db_save_care_fees()) {
        g_db.careFeesCount--;
        print_error("Care fee bill could not be saved.");
        return;
    }
    print_success("Monthly care fee bill created.");
    log_activity(g_session.userID, "Elderly Care", "Create care bill",
                 "Monthly residential care fee created");
}

static void record_fee_payment(void) {
    int elderlyID = read_int("  Elderly profile ID: ", 1, INT_MAX);
    int index;
    int feeID;
    CareFee *fee = NULL;
    double outstanding;
    double payment;
    int payerID;
    char note[200];
    if (elderly_by_id(elderlyID) == NULL) {
        print_error("Elderly profile not found.");
        return;
    }
    for (index = 0; index < g_db.careFeesCount; index++) {
        if (g_db.careFees[index].elderlyID == elderlyID &&
            !text_equals_ignore_case(g_db.careFees[index].status, "paid")) {
            printf("  Bill #%d  %s  Due %.2f  Paid %.2f  %s\n",
                   g_db.careFees[index].id, g_db.careFees[index].month,
                   g_db.careFees[index].amountDue,
                   g_db.careFees[index].amountPaid,
                   g_db.careFees[index].status);
        }
    }
    feeID = read_int("  Care fee bill ID: ", 1, INT_MAX);
    for (index = 0; index < g_db.careFeesCount; index++) {
        if (g_db.careFees[index].id == feeID &&
            g_db.careFees[index].elderlyID == elderlyID) {
            fee = &g_db.careFees[index];
            break;
        }
    }
    if (fee == NULL) {
        print_error("Care fee bill not found for this resident.");
        return;
    }
    outstanding = fee->amountDue - fee->amountPaid;
    if (outstanding <= 0.0) {
        print_info("This bill is already fully paid.");
        return;
    }
    payment = read_double("  Payment amount (BDT): ", 0.01, outstanding);
    payerID = read_int("  Payer user ID (0 for anonymous/offline): ", 0, MAX_USERS);
    if (payerID > 0 && db_find_user(payerID) == NULL) {
        print_error("Payer account not found.");
        return;
    }
    read_optional_text("  Payment note: ", note, sizeof(note));
    fee->amountPaid += payment;
    if (fee->amountPaid >= fee->amountDue) {
        copy_text(fee->status, sizeof(fee->status), "Paid");
    } else {
        copy_text(fee->status, sizeof(fee->status), "Partial");
    }
    today_text(fee->paymentDate, sizeof(fee->paymentDate));
    if (!db_save_care_fees()) {
        print_error("Payment could not be saved.");
        return;
    }
    if (donation_add_record(payerID, "Care Fee", payment, 0, "",
                            elderly_by_id(elderlyID)->beneficiaryID,
                            0, 0, "Completed", note) == 0) {
        print_warning("Bill updated, but the donation history entry failed.");
    }
    print_success("Care fee payment recorded.");
    log_activity(g_session.userID, "Elderly Care", "Record fee payment",
                 "Residential care fee payment recorded");
}

static void view_dues(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Outstanding Elderly Care Fees");
    printf("  %-4s %-8s %-8s %-25s %10s %10s %s\n",
           "Bill", "Elderly", "Month", "Resident", "Due", "Paid", "Status");
    print_line();
    for (index = 0; index < g_db.careFeesCount; index++) {
        CareFee *fee = &g_db.careFees[index];
        ElderlyProfile *profile;
        Beneficiary *beneficiary;
        if (fee->amountPaid >= fee->amountDue) continue;
        profile = elderly_by_id(fee->elderlyID);
        beneficiary = profile != NULL ? db_find_beneficiary(profile->beneficiaryID) : NULL;
        printf("  %-4d %-8d %-8s %-25.25s %10.2f %10.2f %s\n",
               fee->id, fee->elderlyID, fee->month,
               beneficiary != NULL ? beneficiary->name : "Unknown",
               fee->amountDue, fee->amountPaid, fee->status);
        found++;
    }
    if (!found) print_info("No outstanding care fees.");
}

static void schedule_family_visit(int guardianScope) {
    int elderlyID;
    ElderlyProfile *profile;
    FamilyVisit *visit;
    if (guardianScope) {
        int index;
        int found = 0;
        printf("\n  Your assigned elderly residents:\n");
        for (index = 0; index < g_db.elderlyProfilesCount; index++) {
            profile = &g_db.elderlyProfiles[index];
            if (db_is_guardian_of(g_session.userID, profile->beneficiaryID)) {
                Beneficiary *beneficiary = db_find_beneficiary(profile->beneficiaryID);
                printf("  Elderly ID %d | %s | Room %s\n", profile->id,
                       beneficiary != NULL ? beneficiary->name : "Unknown",
                       profile->roomNo);
                found++;
            }
        }
        if (!found) {
            print_info("No assigned elderly resident.");
            return;
        }
    }
    elderlyID = read_int("  Elderly profile ID: ", 1, INT_MAX);
    profile = elderly_by_id(elderlyID);
    if (profile == NULL) {
        print_error("Elderly profile not found.");
        return;
    }
    if (guardianScope && !db_is_guardian_of(g_session.userID, profile->beneficiaryID)) {
        print_error("You can only schedule visits for an assigned resident.");
        return;
    }
    if (g_db.familyVisitsCount >= MAX_FAMILY_VISITS) {
        print_error("Family visit storage is full.");
        return;
    }
    visit = &g_db.familyVisits[g_db.familyVisitsCount];
    memset(visit, 0, sizeof(*visit));
    visit->id = next_id_from_records(g_db.familyVisits,
                                     sizeof(g_db.familyVisits[0]),
                                     g_db.familyVisitsCount);
    visit->elderlyID = elderlyID;
    read_text("  Visitor name: ", visit->visitorName, sizeof(visit->visitorName));
    read_text("  Visitor phone: ", visit->visitorPhone, sizeof(visit->visitorPhone));
    read_date("  Visit date (YYYY-MM-DD): ", visit->visitDate, sizeof(visit->visitDate));
    read_optional_text("  Visit notes: ", visit->notes, sizeof(visit->notes));
    if (g_session.role == ROLE_ADMIN) {
        copy_text(visit->status, sizeof(visit->status), "Approved");
        visit->approvedBy = g_session.userID;
    } else {
        copy_text(visit->status, sizeof(visit->status), "Pending");
        visit->approvedBy = 0;
    }
    g_db.familyVisitsCount++;
    if (!db_save_family_visits()) {
        g_db.familyVisitsCount--;
        print_error("Family visit could not be saved.");
        return;
    }
    print_success(g_session.role == ROLE_ADMIN ?
                  "Visit scheduled and approved." :
                  "Visit requested. Security approval is pending.");
    db_notify_admins("Family visit request", "A family visit requires approval.");
    log_activity(g_session.userID, "Elderly Care", "Schedule visit",
                 "Family visit scheduled or requested");
}

static void approve_family_visit(void) {
    int id = read_int("  Family visit ID: ", 1, INT_MAX);
    int index;
    FamilyVisit *visit = NULL;
    for (index = 0; index < g_db.familyVisitsCount; index++) {
        if (g_db.familyVisits[index].id == id) {
            visit = &g_db.familyVisits[index];
            break;
        }
    }
    if (visit == NULL) {
        print_error("Family visit not found.");
        return;
    }
    printf("  Visitor: %s | Date: %s | Current: %s\n", visit->visitorName,
           visit->visitDate, visit->status);
    if (read_yes_no("  Approve this visit?")) {
        copy_text(visit->status, sizeof(visit->status), "Approved");
    } else {
        copy_text(visit->status, sizeof(visit->status), "Rejected");
    }
    visit->approvedBy = g_session.userID;
    if (db_save_family_visits()) {
        print_success("Visit approval status updated.");
        log_activity(g_session.userID, "Elderly Care", "Approve visit",
                     "Family visit security approval updated");
    } else {
        print_error("Approval could not be saved.");
    }
}

static void view_family_visits(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Family Visit Schedule & History");
    printf("  %-4s %-8s %-11s %-20s %-14s %s\n",
           "ID", "Elderly", "Date", "Visitor", "Status", "Phone");
    print_line();
    for (index = 0; index < g_db.familyVisitsCount; index++) {
        FamilyVisit *visit = &g_db.familyVisits[index];
        ElderlyProfile *profile = elderly_by_id(visit->elderlyID);
        if (g_session.role == ROLE_GUARDIAN &&
            (profile == NULL ||
             !db_is_guardian_of(g_session.userID, profile->beneficiaryID))) {
            continue;
        }
        printf("  %-4d %-8d %-11s %-20.20s %-14.14s %s\n",
               visit->id, visit->elderlyID, visit->visitDate,
               visit->visitorName, visit->status, visit->visitorPhone);
        found++;
    }
    if (!found) print_info("No family visits found.");
}

static void record_care_summary(void) {
    int elderlyID = read_int("  Elderly profile ID: ", 1, INT_MAX);
    char month[8];
    int index;
    CareSummary *summary;
    ElderlyProfile *profile = elderly_by_id(elderlyID);
    if (profile == NULL) {
        print_error("Elderly profile not found.");
        return;
    }
    read_month("  Summary month (YYYY-MM): ", month, sizeof(month));
    for (index = 0; index < g_db.careSummariesCount; index++) {
        if (g_db.careSummaries[index].elderlyID == elderlyID &&
            strcmp(g_db.careSummaries[index].month, month) == 0) {
            print_error("A care summary already exists for this month.");
            return;
        }
    }
    if (g_db.careSummariesCount >= MAX_CARE_SUMMARIES) {
        print_error("Care summary storage is full.");
        return;
    }
    summary = &g_db.careSummaries[g_db.careSummariesCount];
    memset(summary, 0, sizeof(*summary));
    summary->id = next_id_from_records(g_db.careSummaries,
                                       sizeof(g_db.careSummaries[0]),
                                       g_db.careSummariesCount);
    summary->elderlyID = elderlyID;
    copy_text(summary->month, sizeof(summary->month), month);
    read_text("  Health update: ", summary->healthUpdate,
              sizeof(summary->healthUpdate));
    read_text("  Well-being update: ", summary->wellbeing,
              sizeof(summary->wellbeing));
    summary->visibleToGuardian = read_yes_no("  Make visible to guardian?");
    current_timestamp_text(summary->createdAt, sizeof(summary->createdAt));
    g_db.careSummariesCount++;
    if (!db_save_care_summaries()) {
        g_db.careSummariesCount--;
        print_error("Care summary could not be saved.");
        return;
    }
    print_success("Monthly care summary recorded.");
    {
        Beneficiary *beneficiary = db_find_beneficiary(profile->beneficiaryID);
        if (summary->visibleToGuardian && beneficiary != NULL &&
            beneficiary->guardianUserID > 0) {
            db_send_notification(beneficiary->guardianUserID,
                                 "Monthly elderly care summary",
                                 "A new monthly care summary is available.");
        }
    }
    log_activity(g_session.userID, "Elderly Care", "Care summary",
                 "Monthly care summary recorded");
}

static void view_care_summaries(int guardianScope) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Monthly Elderly Care Summaries (FR-19)");
    for (index = 0; index < g_db.careSummariesCount; index++) {
        CareSummary *summary = &g_db.careSummaries[index];
        ElderlyProfile *profile = elderly_by_id(summary->elderlyID);
        Beneficiary *beneficiary;
        if (profile == NULL) continue;
        beneficiary = db_find_beneficiary(profile->beneficiaryID);
        if (guardianScope &&
            (!summary->visibleToGuardian ||
             !db_is_guardian_of(g_session.userID, profile->beneficiaryID))) {
            continue;
        }
        printf("\n  %s | %s | Room %s\n", summary->month,
               beneficiary != NULL ? beneficiary->name : "Unknown",
               profile->roomNo);
        printf("      Health: %s\n", summary->healthUpdate);
        printf("      Well-being: %s\n", summary->wellbeing);
        printf("      Recorded: %s\n", summary->createdAt);
        found++;
    }
    if (!found) print_info("No care summaries available.");
}

void view_care_summaries_for_beneficiary(int beneficiaryID) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("My Elderly Care Summaries");
    for (index = 0; index < g_db.careSummariesCount; index++) {
        CareSummary *summary = &g_db.careSummaries[index];
        ElderlyProfile *profile = elderly_by_id(summary->elderlyID);
        if (profile == NULL || profile->beneficiaryID != beneficiaryID) {
            continue;
        }
        printf("\n  %s\n", summary->month);
        printf("      Health: %s\n", summary->healthUpdate);
        printf("      Well-being: %s\n", summary->wellbeing);
        printf("      Recorded: %s\n", summary->createdAt);
        found++;
    }
    if (!found) print_info("No care summaries available.");
}

static void billing_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Elderly Residential Care Fees (FR-17)");
        printf("  1. Create monthly fee bill\n");
        printf("  2. Record fee payment\n");
        printf("  3. View outstanding dues\n");
        printf("  4. View full billing history\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 4);
        switch (choice) {
            case 1: create_care_fee(); pause_screen(); break;
            case 2: record_fee_payment(); pause_screen(); break;
            case 3: view_dues(); pause_screen(); break;
            case 4: {
                int id = read_int("  Elderly profile ID: ", 1, INT_MAX);
                elderly_view_resident(id);
                pause_screen();
                break;
            }
            default: break;
        }
    } while (choice != 0);
}

static void family_visit_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Elderly Family Visit Scheduling (FR-18)");
        printf("  1. Schedule a visit\n");
        printf("  2. Approve/reject a pending visit\n");
        printf("  3. View visit schedule and history\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: schedule_family_visit(0); pause_screen(); break;
            case 2: approve_family_visit(); pause_screen(); break;
            case 3: view_family_visits(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void elderly_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Elderly Care - Biddhashrom (FR-17 to FR-19)");
        printf("  1. Register elderly resident\n");
        printf("  2. Add care profile for existing beneficiary\n");
        printf("  3. List residents\n");
        printf("  4. View resident details\n");
        printf("  5. Care fee billing\n");
        printf("  6. Family visit scheduling\n");
        printf("  7. Record monthly care summary\n");
        printf("  8. View monthly care summaries\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 8);
        switch (choice) {
            case 1: register_elderly_resident(); pause_screen(); break;
            case 2: {
                int id = read_int("  Beneficiary ID: ", 1, INT_MAX);
                add_elderly_profile_for_beneficiary(id);
                pause_screen();
                break;
            }
            case 3: elderly_list_residents(); pause_screen(); break;
            case 4: {
                int id = read_int("  Elderly profile ID: ", 1, INT_MAX);
                elderly_view_resident(id);
                pause_screen();
                break;
            }
            case 5: billing_menu(); break;
            case 6: family_visit_menu(); break;
            case 7: record_care_summary(); pause_screen(); break;
            case 8: view_care_summaries(0); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void elderly_guardian_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Elderly Care - Guardian Access");
        printf("  1. View assigned elderly residents\n");
        printf("  2. Schedule a family visit\n");
        printf("  3. View my visit history\n");
        printf("  4. View monthly care summaries\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 4);
        switch (choice) {
            case 1: {
                int index;
                int found = 0;
                for (index = 0; index < g_db.elderlyProfilesCount; index++) {
                    ElderlyProfile *profile = &g_db.elderlyProfiles[index];
                    if (db_is_guardian_of(g_session.userID, profile->beneficiaryID)) {
                        elderly_view_resident(profile->id);
                        print_line();
                        found++;
                    }
                }
                if (!found) print_info("No assigned elderly resident.");
                pause_screen();
                break;
            }
            case 2: schedule_family_visit(1); pause_screen(); break;
            case 3: view_family_visits(); pause_screen(); break;
            case 4: view_care_summaries(1); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void elderly_beneficiary_menu(void) {
    int beneficiaryID = beneficiary_find_by_user(g_session.userID);
    ElderlyProfile *profile;
    if (beneficiaryID == 0) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    profile = elderly_by_beneficiary(beneficiaryID);
    if (profile == NULL) {
        print_info("This account does not have an elderly care profile.");
        return;
    }
    elderly_view_resident(profile->id);
    view_care_summaries_for_beneficiary(beneficiaryID);
}
