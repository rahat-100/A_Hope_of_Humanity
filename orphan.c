#include "orphan.h"
#include "database.h"
#include "beneficiary.h"
#include "donation.h"

static void view_orphan(const Beneficiary *orphan) {
    int sponsorshipID;
    if (orphan == NULL || !db_is_active_orphan(orphan->id)) {
        print_error("Active orphan not found.");
        return;
    }
    beneficiary_view_record(orphan);
    sponsorshipID = db_active_sponsorship_for_orphan(orphan->id);
    if (sponsorshipID > 0) {
        int index;
        for (index = 0; index < g_db.sponsorshipsCount; index++) {
            if (g_db.sponsorships[index].id == sponsorshipID) {
                char donor[150];
                db_user_name(g_db.sponsorships[index].donorUserID, donor,
                             sizeof(donor));
                printf("  Active sponsor: %s | %.2f BDT/month since %s\n",
                       donor, g_db.sponsorships[index].monthlyAmount,
                       g_db.sponsorships[index].startDate);
                break;
            }
        }
    } else {
        printf("  Active sponsor: Not assigned\n");
    }
}

void orphan_list(void) {
    int index;
    clear_screen();
    print_heading("Orphan Profiles");
    printf("  %-5s %-25s %-5s %-20s %-15s %s\n",
           "ID", "Name", "Age", "Location", "Guardian ID", "Sponsor");
    print_line();
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *orphan = &g_db.beneficiaries[index];
        if (!db_is_active_orphan(orphan->id)) continue;
        printf("  %-5d %-25.25s %-5d %-20.20s %-15d %s\n",
               orphan->id, orphan->name, orphan->age, orphan->location,
               orphan->guardianUserID,
               db_active_sponsorship_for_orphan(orphan->id) > 0 ? "Yes" : "No");
    }
}

static void register_orphan(void) {
    int id = beneficiary_create_record(0, "Orphan", g_session.userID);
    if (id > 0) {
        print_success("Orphan beneficiary profile created.");
    }
}

static void assign_sponsor(void) {
    int orphanID;
    int donorID;
    double amount;
    Beneficiary *orphan;
    User *donor;
    Sponsorship *sponsorship;

    orphan_list();
    orphanID = read_int("  Orphan beneficiary ID: ", 1, INT_MAX);
    orphan = db_find_beneficiary(orphanID);
    if (!db_is_active_orphan(orphanID)) {
        print_error("Active orphan not found.");
        return;
    }
    if (db_active_sponsorship_for_orphan(orphanID) != 0) {
        print_error("This orphan already has an active sponsor.");
        return;
    }
    donorID = read_int("  Donor user ID: ", 1, MAX_USERS);
    donor = db_find_user(donorID);
    if (donor == NULL || donor->role != ROLE_DONOR || !donor->active) {
        print_error("Donor must be an active Donor account.");
        return;
    }
    amount = read_double("  Monthly sponsorship amount (BDT): ",
                         1.0, 10000000.0);
    if (g_db.sponsorshipsCount >= MAX_SPONSORSHIPS) {
        print_error("Sponsorship storage is full.");
        return;
    }
    sponsorship = &g_db.sponsorships[g_db.sponsorshipsCount];
    memset(sponsorship, 0, sizeof(*sponsorship));
    sponsorship->id = next_id_from_records(g_db.sponsorships,
                                           sizeof(g_db.sponsorships[0]),
                                           g_db.sponsorshipsCount);
    sponsorship->donorUserID = donorID;
    sponsorship->orphanID = orphanID;
    sponsorship->monthlyAmount = amount;
    today_text(sponsorship->startDate, sizeof(sponsorship->startDate));
    copy_text(sponsorship->status, sizeof(sponsorship->status), "Active");
    g_db.sponsorshipsCount++;
    if (!db_save_sponsorships()) {
        g_db.sponsorshipsCount--;
        print_error("Sponsorship could not be saved.");
        return;
    }
    {
        char message[400];
        snprintf(message, sizeof(message),
                 "You were assigned as sponsor of %s (#%d), %.2f BDT/month.",
                 orphan->name, orphan->id, amount);
        db_send_notification(donorID, "Orphan sponsorship assignment", message);
    }
    print_success("Sponsor assigned.");
    log_activity(g_session.userID, "Orphan Care", "Assign sponsor",
                 "Sponsor assigned to orphan");
}

static void financial_aid_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Scholarship & Stipend Management (FR-27)");
        printf("  1. Record scholarship/stipend/tuition payment\n");
        printf("  2. View financial-aid history\n");
        printf("  3. Update payment status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: {
                int orphanID;
                int aidChoice;
                FinancialAid *aid;
                Beneficiary *orphan;
                orphan_list();
                orphanID = read_int("  Orphan beneficiary ID: ", 1, INT_MAX);
                orphan = db_find_beneficiary(orphanID);
                if (!db_is_active_orphan(orphanID)) {
                    print_error("Active orphan not found.");
                    break;
                }
                if (g_db.financialAidCount >= MAX_FINANCIAL_AID) {
                    print_error("Financial aid storage is full.");
                    break;
                }
                aid = &g_db.financialAid[g_db.financialAidCount];
                memset(aid, 0, sizeof(*aid));
                aid->id = next_id_from_records(g_db.financialAid,
                                               sizeof(g_db.financialAid[0]),
                                               g_db.financialAidCount);
                aid->orphanID = orphanID;
                printf("  Type: 1. Scholarship  2. Stipend  3. Tuition fee\n");
                aidChoice = read_int("  Choose type: ", 1, 3);
                copy_text(aid->aidType, sizeof(aid->aidType),
                          aidChoice == 1 ? "Scholarship" :
                          (aidChoice == 2 ? "Stipend" : "Tuition"));
                aid->amount = read_double("  Amount (BDT): ", 0.01, 10000000.0);
                read_text("  Period / term: ", aid->period, sizeof(aid->period));
                read_date("  Payment/record date (YYYY-MM-DD): ",
                          aid->aidDate, sizeof(aid->aidDate));
                if (read_yes_no("  Mark as paid now?")) {
                    copy_text(aid->status, sizeof(aid->status), "Paid");
                } else {
                    copy_text(aid->status, sizeof(aid->status), "Pending");
                }
                read_optional_text("  Note: ", aid->note, sizeof(aid->note));
                g_db.financialAidCount++;
                if (!db_save_financial_aid()) {
                    g_db.financialAidCount--;
                    print_error("Financial aid record could not be saved.");
                    break;
                }
                print_success("Scholarship/stipend/tuition record saved.");
                if (orphan != NULL && orphan->guardianUserID > 0) {
                    db_send_notification(orphan->guardianUserID,
                                         "Orphan financial aid",
                                         "A scholarship, stipend, or tuition payment was recorded.");
                }
                log_activity(g_session.userID, "Orphan Care", "Financial aid",
                             "Scholarship/stipend/tuition record created");
                pause_screen();
                break;
            }
            case 2: {
                int index;
                int found = 0;
                clear_screen();
                print_heading("Financial Aid History");
                printf("  %-4s %-20s %-12s %12s %-12s %-12s %s\n",
                       "ID", "Orphan", "Type", "Amount", "Period", "Status", "Date");
                print_line();
                for (index = 0; index < g_db.financialAidCount; index++) {
                    FinancialAid *aid = &g_db.financialAid[index];
                    char orphan[120];
                    db_beneficiary_name(aid->orphanID, orphan, sizeof(orphan));
                    printf("  %-4d %-20.20s %-12.12s %12.2f %-12.12s %-12.12s %s\n",
                           aid->id, orphan, aid->aidType, aid->amount,
                           aid->period, aid->status, aid->aidDate);
                }
                if (!found && g_db.financialAidCount == 0) {
                    print_info("No financial-aid records.");
                }
                pause_screen();
                break;
            }
            case 3: {
                int id = read_int("  Financial aid ID: ", 1, INT_MAX);
                int index;
                FinancialAid *aid = NULL;
                char status[20];
                for (index = 0; index < g_db.financialAidCount; index++) {
                    if (g_db.financialAid[index].id == id) {
                        aid = &g_db.financialAid[index];
                        break;
                    }
                }
                if (aid == NULL) {
                    print_error("Financial aid record not found.");
                } else {
                    printf("  Status options: Pending, Paid, Cancelled\n");
                    read_text("  New status: ", status, sizeof(status));
                    copy_text(aid->status, sizeof(aid->status), status);
                    if (db_save_financial_aid()) {
                        print_success("Financial aid status updated.");
                        log_activity(g_session.userID, "Orphan Care",
                                     "Update financial aid",
                                     "Financial aid status updated");
                    } else {
                        print_error("Update could not be saved.");
                    }
                }
                pause_screen();
                break;
            }
            default: break;
        }
    } while (choice != 0);
}

static void personal_needs_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Personal Needs Requisition (FR-28)");
        printf("  1. Create personal needs request\n");
        printf("  2. View requests\n");
        printf("  3. Update fulfillment status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: {
                int orphanID;
                int categoryChoice;
                PersonalNeed *need;
                Beneficiary *orphan;
                orphan_list();
                orphanID = read_int("  Orphan beneficiary ID: ", 1, INT_MAX);
                orphan = db_find_beneficiary(orphanID);
                if (!db_is_active_orphan(orphanID)) {
                    print_error("Active orphan not found.");
                    pause_screen();
                    break;
                }
                if (g_db.personalNeedsCount >= MAX_PERSONAL_NEEDS) {
                    print_error("Personal needs storage is full.");
                    pause_screen();
                    break;
                }
                need = &g_db.personalNeeds[g_db.personalNeedsCount];
                memset(need, 0, sizeof(*need));
                need->id = next_id_from_records(g_db.personalNeeds,
                                                sizeof(g_db.personalNeeds[0]),
                                                g_db.personalNeedsCount);
                need->orphanID = orphanID;
                printf("  Category: 1. Clothing  2. Books  3. Personal Care  4. Other\n");
                categoryChoice = read_int("  Choose category: ", 1, 4);
                copy_text(need->category, sizeof(need->category),
                          categoryChoice == 1 ? "Clothing" :
                          (categoryChoice == 2 ? "Books" :
                           (categoryChoice == 3 ? "Personal Care" : "Other")));
                read_text("  Requirement description: ", need->description,
                          sizeof(need->description));
                need->quantity = read_int("  Quantity: ", 1, 100000);
                need->estimatedCost = read_double("  Estimated cost (BDT): ",
                                                  0.0, 10000000.0);
                copy_text(need->status, sizeof(need->status), "Requested");
                today_text(need->requestDate, sizeof(need->requestDate));
                current_timestamp_text(need->updatedAt, sizeof(need->updatedAt));
                g_db.personalNeedsCount++;
                if (!db_save_personal_needs()) {
                    g_db.personalNeedsCount--;
                    print_error("Personal needs request could not be saved.");
                    pause_screen();
                    break;
                }
                print_success("Personal needs request recorded.");
                if (orphan != NULL && orphan->guardianUserID > 0) {
                    db_send_notification(orphan->guardianUserID,
                                         "Orphan personal needs",
                                         "A new clothing/book/personal-care request was created.");
                }
                log_activity(g_session.userID, "Orphan Care", "Personal needs",
                             "Personal needs request created");
                pause_screen();
                break;
            }
            case 2: {
                int index;
                clear_screen();
                print_heading("Personal Needs Requests");
                printf("  %-4s %-18s %-15s %-6s %10s %-12s %s\n",
                       "ID", "Orphan", "Category", "Qty", "Cost", "Status", "Requested");
                print_line();
                for (index = 0; index < g_db.personalNeedsCount; index++) {
                    PersonalNeed *need = &g_db.personalNeeds[index];
                    char orphan[120];
                    db_beneficiary_name(need->orphanID, orphan, sizeof(orphan));
                    printf("  %-4d %-18.18s %-15.15s %-6d %10.2f %-12.12s %s\n",
                           need->id, orphan, need->category, need->quantity,
                           need->estimatedCost, need->status, need->requestDate);
                }
                if (g_db.personalNeedsCount == 0) print_info("No requests found.");
                pause_screen();
                break;
            }
            case 3: {
                int id = read_int("  Request ID: ", 1, INT_MAX);
                int index;
                PersonalNeed *need = NULL;
                char status[20];
                for (index = 0; index < g_db.personalNeedsCount; index++) {
                    if (g_db.personalNeeds[index].id == id) {
                        need = &g_db.personalNeeds[index];
                        break;
                    }
                }
                if (need == NULL) {
                    print_error("Request not found.");
                } else {
                    printf("  Status options: Requested, Approved, Ordered, Fulfilled, Rejected\n");
                    read_text("  New status: ", status, sizeof(status));
                    copy_text(need->status, sizeof(need->status), status);
                    current_timestamp_text(need->updatedAt, sizeof(need->updatedAt));
                    if (db_save_personal_needs()) {
                        print_success("Request status updated.");
                        log_activity(g_session.userID, "Orphan Care",
                                     "Update personal needs",
                                     "Personal needs status updated");
                    } else {
                        print_error("Update could not be saved.");
                    }
                }
                pause_screen();
                break;
            }
            default: break;
        }
    } while (choice != 0);
}

static void view_assigned_orphans(void) {
    int index;
    int found = 0;
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *orphan = &g_db.beneficiaries[index];
        if (db_is_active_orphan(orphan->id) &&
            db_is_guardian_of(g_session.userID, orphan->id)) {
            view_orphan(orphan);
            print_line();
            found++;
        }
    }
    if (!found) print_info("No assigned orphan profiles.");
}

void orphan_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Orphans Care - Etim (FR-26 to FR-28)");
        printf("  1. Register orphan\n");
        printf("  2. List orphan profiles\n");
        printf("  3. Assign sponsor\n");
        printf("  4. Assign guardian\n");
        printf("  5. View sponsorship relationships\n");
        printf("  6. Scholarship/stipend/tuition management\n");
        printf("  7. Personal needs requisition\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 7);
        switch (choice) {
            case 1: register_orphan(); pause_screen(); break;
            case 2: orphan_list(); pause_screen(); break;
            case 3: assign_sponsor(); pause_screen(); break;
            case 4: {
                int orphanID = read_int("  Orphan beneficiary ID: ", 1, INT_MAX);
                int guardianID = read_int("  Guardian user ID: ", 1, MAX_USERS);
                beneficiary_assign_guardian(orphanID, guardianID,
                                            g_session.userID);
                pause_screen();
                break;
            }
            case 5: donation_view_sponsorships(0, 1); pause_screen(); break;
            case 6: financial_aid_menu(); break;
            case 7: personal_needs_menu(); break;
            default: break;
        }
    } while (choice != 0);
}

void orphan_guardian_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Guardian - Orphan Care");
        printf("  1. View assigned orphan profiles\n");
        printf("  2. View orphan financial-aid history\n");
        printf("  3. View orphan personal needs\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: view_assigned_orphans(); pause_screen(); break;
            case 2: {
                int index;
                int found = 0;
                clear_screen();
                print_heading("Financial Aid for Assigned Orphans");
                for (index = 0; index < g_db.financialAidCount; index++) {
                    FinancialAid *aid = &g_db.financialAid[index];
                    if (db_is_guardian_of(g_session.userID, aid->orphanID)) {
                        char orphan[120];
                        db_beneficiary_name(aid->orphanID, orphan, sizeof(orphan));
                        printf("  #%d %s | %s | %.2f BDT | %s | %s\n",
                               aid->id, orphan, aid->aidType, aid->amount,
                               aid->period, aid->status);
                        found++;
                    }
                }
                if (!found) print_info("No financial-aid records.");
                pause_screen();
                break;
            }
            case 3: {
                int index;
                int found = 0;
                clear_screen();
                print_heading("Personal Needs for Assigned Orphans");
                for (index = 0; index < g_db.personalNeedsCount; index++) {
                    PersonalNeed *need = &g_db.personalNeeds[index];
                    if (db_is_guardian_of(g_session.userID, need->orphanID)) {
                        char orphan[120];
                        db_beneficiary_name(need->orphanID, orphan, sizeof(orphan));
                        printf("  #%d %s | %s | Qty %d | %s\n", need->id,
                               orphan, need->category, need->quantity,
                               need->status);
                        found++;
                    }
                }
                if (!found) print_info("No personal needs requests.");
                pause_screen();
                break;
            }
            default: break;
        }
    } while (choice != 0);
}

void orphan_beneficiary_menu(void) {
    int beneficiaryID = beneficiary_find_by_user(g_session.userID);
    int index;
    int found = 0;
    if (beneficiaryID == 0 || !db_is_active_orphan(beneficiaryID)) {
        print_error("This account is not linked to an active orphan profile.");
        return;
    }
    clear_screen();
    print_heading("My Orphan Profile");
    view_orphan(db_find_beneficiary(beneficiaryID));
    printf("\n  My financial aid:\n");
    for (index = 0; index < g_db.financialAidCount; index++) {
        FinancialAid *aid = &g_db.financialAid[index];
        if (aid->orphanID == beneficiaryID) {
            printf("  %s - %.2f BDT - %s\n", aid->aidType, aid->amount,
                   aid->status);
            found++;
        }
    }
    if (!found) print_info("No financial-aid records.");
    printf("\n  My personal needs:\n");
    found = 0;
    for (index = 0; index < g_db.personalNeedsCount; index++) {
        PersonalNeed *need = &g_db.personalNeeds[index];
        if (need->orphanID == beneficiaryID) {
            printf("  %s - %s - %s\n", need->category, need->description,
                   need->status);
            found++;
        }
    }
    if (!found) print_info("No personal needs requests.");
}
