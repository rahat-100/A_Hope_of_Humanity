#include "donation.h"
#include "database.h"
#include "hunger.h"
#include "auth.h"
#include "ngo.h"

static void campaign_list_active(void) {
    int index;
    clear_screen();
    print_heading("Active Fundraising Campaigns");
    printf("  %-4s %-28s %-18s %12s %12s %s\n",
           "ID", "Campaign", "NGO", "Target", "Raised", "End date");
    print_line();
    for (index = 0; index < g_db.campaignsCount; index++) {
        Campaign *campaign = &g_db.campaigns[index];
        char ngoName[120];
        if (!text_equals_ignore_case(campaign->status, "active")) {
            continue;
        }
        if (campaign->ngoID > 0) {
            db_ngo_name(campaign->ngoID, ngoName, sizeof(ngoName));
        } else {
            copy_text(ngoName, sizeof(ngoName), "Central platform");
        }
        printf("  %-4d %-28.28s %-18.18s %12.2f %12.2f %s\n",
               campaign->id, campaign->name, ngoName,
               campaign->targetAmount, campaign->raisedAmount,
               campaign->endDate);
    }
}

int donation_add_record(int donorUserID, const char *kind, double amount,
                        double quantity, const char *item,
                        int targetBeneficiaryID, int ngoID, int campaignID,
                        const char *status, const char *note) {
    Donation *donation;
    if (g_db.donationsCount >= MAX_DONATIONS) {
        print_error("Donation storage is full.");
        return 0;
    }
    if (amount < 0.0 || quantity < 0.0 || (amount == 0.0 && quantity == 0.0)) {
        print_error("Donation amount or quantity must be positive.");
        return 0;
    }
    if (donorUserID > 0 && db_find_user(donorUserID) == NULL) {
        print_error("Donor account not found.");
        return 0;
    }
    if (targetBeneficiaryID > 0 && db_find_beneficiary(targetBeneficiaryID) == NULL) {
        print_error("Target beneficiary not found.");
        return 0;
    }
    if (ngoID > 0 && db_find_ngo(ngoID) == NULL) {
        print_error("Target NGO not found.");
        return 0;
    }
    if (campaignID > 0 && db_find_campaign(campaignID) == NULL) {
        print_error("Target campaign not found.");
        return 0;
    }
    donation = &g_db.donations[g_db.donationsCount];
    memset(donation, 0, sizeof(*donation));
    donation->id = next_id_from_records(g_db.donations,
                                        sizeof(g_db.donations[0]),
                                        g_db.donationsCount);
    donation->donorUserID = donorUserID;
    copy_text(donation->kind, sizeof(donation->kind), kind);
    donation->amount = amount;
    donation->quantity = quantity;
    copy_text(donation->item, sizeof(donation->item), item);
    donation->targetBeneficiaryID = targetBeneficiaryID;
    donation->ngoID = ngoID;
    donation->campaignID = campaignID;
    today_text(donation->date, sizeof(donation->date));
    copy_text(donation->status, sizeof(donation->status),
              status == NULL || status[0] == '\0' ? "Completed" : status);
    copy_text(donation->note, sizeof(donation->note), note);
    g_db.donationsCount++;
    if (!db_save_donations()) {
        g_db.donationsCount--;
        print_error("Donation could not be saved.");
        return 0;
    }
    log_activity(donorUserID == 0 ? g_session.userID : donorUserID,
                 "Donation", "Record donation", "Donation recorded");
    return donation->id;
}

static void donate_money(void) {
    double amount;
    int ngoID;
    char note[200];
    int id;

    clear_screen();
    print_heading("Make a Monetary Donation");
    ngo_list_all();
    ngoID = read_int("  NGO ID to receive the donation (0 = central fund): ",
                     0, INT_MAX);
    if (ngoID > 0 && db_find_ngo(ngoID) == NULL) {
        print_error("NGO not found.");
        return;
    }
    amount = read_double("  Amount (BDT): ", 1.0, 100000000.0);
    read_optional_text("  Note (optional): ", note, sizeof(note));
    id = donation_add_record(g_session.userID, "Money", amount, 0, "",
                             0, ngoID, 0, "Completed", note);
    if (id > 0) {
        char message[300];
        print_success("Donation recorded.");
        printf("  Donation ID: %d\n", id);
        db_notify_admins("New donation", "A monetary donation was recorded.");
        if (ngoID > 0) {
            NGO *ngo = db_find_ngo(ngoID);
            if (ngo != NULL) {
                snprintf(message, sizeof(message),
                         "A donation of %.2f BDT was recorded for your NGO.", amount);
                db_send_notification(ngo->leaderUserID, "Donation received", message);
            }
        }
    }
}

static void donate_to_campaign(void) {
    int campaignID;
    double amount;
    Campaign *campaign;
    char note[200];
    int id;

    campaign_list_active();
    campaignID = read_int("  Campaign ID: ", 1, INT_MAX);
    campaign = db_find_campaign(campaignID);
    if (campaign == NULL || !text_equals_ignore_case(campaign->status, "active")) {
        print_error("Active campaign not found.");
        return;
    }
    amount = read_double("  Amount (BDT): ", 1.0, 100000000.0);
    read_optional_text("  Note (optional): ", note, sizeof(note));
    id = donation_add_record(g_session.userID, "Campaign", amount, 0, "",
                             0, campaign->ngoID, campaign->id,
                             "Completed", note);
    if (id == 0) {
        return;
    }
    campaign->raisedAmount += amount;
    if (campaign->raisedAmount >= campaign->targetAmount) {
        copy_text(campaign->status, sizeof(campaign->status), "Funded");
    }
    if (db_save_campaigns()) {
        print_success("Campaign donation recorded.");
    } else {
        print_warning("Donation saved, but the campaign total could not be updated.");
    }
    if (campaign->ngoID > 0) {
        NGO *ngo = db_find_ngo(campaign->ngoID);
        if (ngo != NULL) {
            char message[300];
            snprintf(message, sizeof(message),
                     "Your campaign '%s' received %.2f BDT.",
                     campaign->name, amount);
            db_send_notification(ngo->leaderUserID, "Campaign donation", message);
        }
    }
}

static void donate_food(void) {
    char item[100];
    char expiry[11];
    char warehouse[100];
    char note[200];
    double quantity;
    int itemID;
    int donationID;

    clear_screen();
    print_heading("Donate Food");
    read_text("  Food item name: ", item, sizeof(item));
    quantity = read_double("  Quantity (kg): ", 0.1, 1000000.0);
    read_date("  Expiry date (YYYY-MM-DD): ", expiry, sizeof(expiry));
    read_text("  Warehouse / delivery point: ", warehouse, sizeof(warehouse));
    read_optional_text("  Note (optional): ", note, sizeof(note));

    itemID = hunger_add_inventory_item(item, "Donated Food", quantity,
                                       expiry, warehouse, g_session.userID);
    if (itemID == 0) {
        print_error("Food stock could not be recorded, so no donation was saved.");
        return;
    }
    donationID = donation_add_record(g_session.userID, "Food", 0, quantity,
                                     item, 0, 0, 0, "Completed", note);
    if (donationID == 0) {
        print_warning("Food stock was added, but the donation history entry failed.");
        return;
    }
    print_success("Food donation and inventory entry recorded.");
    db_notify_admins("Food donation", "A food donation was added to inventory.");
}

int donation_sponsor_orphan(int donorUserID) {
    int index;
    int orphanID;
    double monthlyAmount;
    Beneficiary *orphan;
    Sponsorship *sponsorship;
    int firstMonthID;

    clear_screen();
    print_heading("Sponsor an Orphan");
    printf("  %-5s %-25s %-18s %s\n", "ID", "Orphan", "Location", "Status");
    print_line();
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *candidate = &g_db.beneficiaries[index];
        if (db_is_active_orphan(candidate->id) &&
            db_active_sponsorship_for_orphan(candidate->id) == 0) {
            printf("  %-5d %-25.25s %-18.18s %s\n",
                   candidate->id, candidate->name, candidate->location,
                   candidate->status);
        }
    }
    orphanID = read_int("  Orphan beneficiary ID: ", 1, INT_MAX);
    orphan = db_find_beneficiary(orphanID);
    if (!db_is_active_orphan(orphanID)) {
        print_error("That beneficiary is not an active orphan.");
        return 0;
    }
    if (db_active_sponsorship_for_orphan(orphanID) != 0) {
        print_error("This orphan already has an active sponsor.");
        return 0;
    }
    monthlyAmount = read_double("  Monthly sponsorship amount (BDT): ",
                                1.0, 10000000.0);
    if (g_db.sponsorshipsCount >= MAX_SPONSORSHIPS) {
        print_error("Sponsorship storage is full.");
        return 0;
    }
    sponsorship = &g_db.sponsorships[g_db.sponsorshipsCount];
    memset(sponsorship, 0, sizeof(*sponsorship));
    sponsorship->id = next_id_from_records(g_db.sponsorships,
                                           sizeof(g_db.sponsorships[0]),
                                           g_db.sponsorshipsCount);
    sponsorship->donorUserID = donorUserID;
    sponsorship->orphanID = orphanID;
    sponsorship->monthlyAmount = monthlyAmount;
    today_text(sponsorship->startDate, sizeof(sponsorship->startDate));
    copy_text(sponsorship->status, sizeof(sponsorship->status), "Active");
    g_db.sponsorshipsCount++;
    if (!db_save_sponsorships()) {
        g_db.sponsorshipsCount--;
        print_error("Sponsorship could not be saved.");
        return 0;
    }
    firstMonthID = donation_add_record(donorUserID, "Orphan Sponsorship",
                                       monthlyAmount, 0, "",
                                       orphanID, 0, 0, "Completed",
                                       "First monthly sponsorship payment");
    {
        char message[350];
        snprintf(message, sizeof(message),
                 "A sponsor was assigned to orphan %s (#%d). Monthly amount: %.2f BDT.",
                 orphan->name, orphan->id, monthlyAmount);
        if (orphan->guardianUserID > 0) {
            db_send_notification(orphan->guardianUserID,
                                 "New orphan sponsor", message);
        }
        db_notify_admins("New orphan sponsorship", message);
    }
    print_success("Sponsorship created.");
    if (firstMonthID > 0) {
        printf("  First monthly payment recorded as donation ID %d.\n", firstMonthID);
    } else {
        print_warning("Sponsorship saved, but the first payment record failed.");
    }
    return sponsorship->id;
}

void donation_list_all(void) {
    int index;
    clear_screen();
    print_heading("All Donation Records");
    printf("  %-5s %-18s %-13s %12s %10s %-18s %s\n",
           "ID", "Kind", "Date", "Amount", "Qty", "Donor", "Status");
    print_line();
    for (index = 0; index < g_db.donationsCount; index++) {
        Donation *donation = &g_db.donations[index];
        char donor[120];
        if (donation->donorUserID > 0) {
            db_user_name(donation->donorUserID, donor, sizeof(donor));
        } else {
            copy_text(donor, sizeof(donor), "Anonymous / offline");
        }
        printf("  %-5d %-18.18s %-13s %12.2f %10.2f %-18.18s %s\n",
               donation->id, donation->kind, donation->date,
               donation->amount, donation->quantity, donor, donation->status);
        if (donation->item[0] != '\0') {
            printf("        Item: %s\n", donation->item);
        }
    }
    if (g_db.donationsCount == 0) {
        print_info("No donations recorded.");
    }
}

void donation_history_for_user(int userID) {
    int index;
    int found = 0;
    double totalMoney = 0.0;
    double totalFood = 0.0;
    clear_screen();
    print_heading("My Donation History");
    for (index = 0; index < g_db.donationsCount; index++) {
        Donation *donation = &g_db.donations[index];
        if (donation->donorUserID != userID) {
            continue;
        }
        printf("  #%d  %-12s  Amount: %10.2f  Qty: %9.2f kg  Date: %s  %s\n",
               donation->id, donation->kind, donation->amount,
               donation->quantity, donation->date, donation->status);
        if (donation->item[0] != '\0') {
            printf("        Item: %s\n", donation->item);
        }
        totalMoney += donation->amount;
        totalFood += donation->quantity;
        found++;
    }
    if (!found) {
        print_info("You have no donation history.");
    } else {
        printf("\n  Total monetary value: %.2f BDT\n", totalMoney);
        printf("  Total food quantity: %.2f kg\n", totalFood);
    }
}

void donation_summary(void) {
    typedef struct {
        char kind[40];
        double money;
        double quantity;
        int count;
    } KindTotal;
    KindTotal totals[32];
    int totalKinds = 0;
    int index;
    int k;
    double money = 0.0;
    double food = 0.0;

    memset(totals, 0, sizeof(totals));
    for (index = 0; index < g_db.donationsCount; index++) {
        Donation *donation = &g_db.donations[index];
        if (!text_equals_ignore_case(donation->status, "completed")) {
            continue;
        }
        money += donation->amount;
        if (!text_equals_ignore_case(donation->kind, "money")) {
            food += donation->quantity;
        }
        for (k = 0; k < totalKinds; k++) {
            if (text_equals_ignore_case(totals[k].kind, donation->kind)) {
                break;
            }
        }
        if (k == totalKinds && totalKinds < 32) {
            copy_text(totals[k].kind, sizeof(totals[k].kind), donation->kind);
            totalKinds++;
        }
        if (k < 32) {
            totals[k].money += donation->amount;
            totals[k].quantity += donation->quantity;
            totals[k].count++;
        }
    }
    clear_screen();
    print_heading("Donation Summary (FR-06)");
    printf("  %-25s %8s %15s %12s\n", "Kind", "Count", "Money (BDT)", "Quantity");
    print_line();
    for (k = 0; k < totalKinds; k++) {
        printf("  %-25.25s %8d %15.2f %12.2f\n", totals[k].kind,
               totals[k].count, totals[k].money, totals[k].quantity);
    }
    print_line();
    printf("  Total completed monetary value: %.2f BDT\n", money);
    printf("  Total completed food/other quantity: %.2f kg/units\n", food);
    printf("  Total donation records: %d\n", g_db.donationsCount);
}

void donation_view_sponsorships(int donorUserID, int allDonors) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Sponsorship Relationships (FR-26)");
    printf("  %-4s %-22s %-22s %12s %-12s %s\n",
           "ID", "Donor", "Orphan", "Monthly", "Status", "Started");
    print_line();
    for (index = 0; index < g_db.sponsorshipsCount; index++) {
        Sponsorship *sponsorship = &g_db.sponsorships[index];
        char donor[120];
        char orphan[120];
        if (!allDonors && sponsorship->donorUserID != donorUserID) {
            continue;
        }
        db_user_name(sponsorship->donorUserID, donor, sizeof(donor));
        db_beneficiary_name(sponsorship->orphanID, orphan, sizeof(orphan));
        printf("  %-4d %-22.22s %-22.22s %12.2f %-12.12s %s\n",
               sponsorship->id, donor, orphan, sponsorship->monthlyAmount,
               sponsorship->status, sponsorship->startDate);
        found++;
    }
    if (!found) {
        print_info("No matching sponsorship records.");
    }
}

void donation_admin_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Manage Donations (FR-06)");
        printf("  1. View all donations\n");
        printf("  2. Donation summary\n");
        printf("  3. Record offline/manual donation\n");
        printf("  4. View all sponsorships\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 4);
        switch (choice) {
            case 1:
                donation_list_all();
                pause_screen();
                break;
            case 2:
                donation_summary();
                pause_screen();
                break;
            case 3: {
                int donorID = read_int("  Donor user ID (0 for anonymous): ",
                                       0, MAX_USERS);
                char kind[40];
                double amount;
                double quantity;
                char item[100];
                char note[200];
                printf("  Kind examples: Money, Food, Care Fee, Offline\n");
                read_text("  Kind: ", kind, sizeof(kind));
                amount = read_double("  Amount (0 if not monetary): ", 0, 100000000.0);
                quantity = read_double("  Quantity (0 if not food/items): ", 0, 1000000.0);
                read_optional_text("  Item description: ", item, sizeof(item));
                read_optional_text("  Note: ", note, sizeof(note));
                if (donorID > 0 && db_find_user(donorID) == NULL) {
                    print_error("Donor user not found.");
                } else if (donation_add_record(donorID, kind, amount, quantity,
                                                item, 0, 0, 0, "Completed",
                                                note) > 0) {
                    print_success("Manual donation recorded.");
                }
                pause_screen();
                break;
            }
            case 4:
                donation_view_sponsorships(0, 1);
                pause_screen();
                break;
            default:
                break;
        }
    } while (choice != 0);
}

void donation_donor_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Donor Services");
        printf("  1. Make a monetary donation\n");
        printf("  2. Donate to a fundraising campaign\n");
        printf("  3. Donate food\n");
        printf("  4. Sponsor an orphan\n");
        printf("  5. View my donation history\n");
        printf("  6. View my sponsorships\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 6);
        switch (choice) {
            case 1: donate_money(); pause_screen(); break;
            case 2: donate_to_campaign(); pause_screen(); break;
            case 3: donate_food(); pause_screen(); break;
            case 4: donation_sponsor_orphan(g_session.userID); pause_screen(); break;
            case 5: donation_history_for_user(g_session.userID); pause_screen(); break;
            case 6: donation_view_sponsorships(g_session.userID, 0); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}
