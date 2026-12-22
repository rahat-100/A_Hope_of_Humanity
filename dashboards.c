#include "dashboards.h"
#include "database.h"
#include "auth.h"
#include "users.h"
#include "ngo.h"
#include "beneficiary.h"
#include "volunteer.h"
#include "donation.h"
#include "health.h"
#include "family.h"
#include "education.h"
#include "emergency.h"
#include "communications.h"
#include "street_children.h"
#include "elderly.h"
#include "hunger.h"
#include "orphan.h"
#include "reports.h"

static void show_dashboard_header(const char *title) {
    char unread[80];
    print_heading(title);
    printf("  User: %s | Role: %s | User ID: %d\n", g_session.fullName,
           role_name(g_session.role), g_session.userID);
    snprintf(unread, sizeof(unread), "Unread notifications: %d",
             db_unread_notifications(g_session.userID));
    printf("  %s\n", unread);
}

void dashboard_logout(void) {
    log_activity(g_session.userID, "Authentication", "Logout", "User logged out");
    memset(&g_session, 0, sizeof(g_session));
    g_session.role = ROLE_NONE;
    print_success("Logged out.");
}

static void assistance_history_for_current_beneficiary(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    int index;
    int found = 0;
    double money = 0.0;
    double food = 0.0;
    if (id == 0) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    print_heading("My Assistance History");
    for (index = 0; index < g_db.donationsCount; index++) {
        Donation *donation = &g_db.donations[index];
        if (donation->targetBeneficiaryID != id) continue;
        printf("  %s | %s | %.2f BDT | %.2f qty | %s\n",
               donation->date, donation->kind, donation->amount,
               donation->quantity, donation->status);
        money += donation->amount;
        food += donation->quantity;
        found++;
    }
    for (index = 0; index < g_db.distributionsCount; index++) {
        RationDistribution *distribution = &g_db.distributions[index];
        if (distribution->beneficiaryID != id) continue;
        printf("  %s | Ration package %s | %.2f kg | %s\n",
               distribution->distributedDate, distribution->packageCode,
               distribution->quantityKg, distribution->status);
        food += distribution->quantityKg;
        found++;
    }
    printf("\n  Monetary assistance: %.2f BDT\n", money);
    printf("  Food/ration assistance: %.2f kg/units\n", food);
    if (!found) print_info("No assistance records found yet.");
}

static void care_updates_for_current_beneficiary(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    Beneficiary *beneficiary = db_find_beneficiary(id);
    int index;
    if (id == 0 || beneficiary == NULL) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    clear_screen();
    print_heading("My Care Updates");
    if (db_is_active_orphan(id)) {
        printf("  [Orphan Profile]\n");
        for (index = 0; index < g_db.financialAidCount; index++) {
            FinancialAid *aid = &g_db.financialAid[index];
            if (aid->orphanID == id) {
                printf("  Financial Aid: %s - %.2f BDT - %s\n", aid->aidType, aid->amount, aid->status);
            }
        }
        for (index = 0; index < g_db.personalNeedsCount; index++) {
            PersonalNeed *need = &g_db.personalNeeds[index];
            if (need->orphanID == id) {
                printf("  Personal Need: %s - %s - %s\n", need->category, need->description, need->status);
            }
        }
    } else {
        int found = 0;
        for (index = 0; index < g_db.elderlyProfilesCount; index++) {
            if (g_db.elderlyProfiles[index].beneficiaryID == id) {
                view_care_summaries_for_beneficiary(id);
                found = 1;
                break;
            }
        }
        for (index = 0; index < g_db.streetChildrenCount; index++) {
            if (g_db.streetChildren[index].beneficiaryID == id) {
                printf("  [Street Child Profile]\n");
                printf("  Location: %s\n", g_db.streetChildren[index].location);
                printf("  Risk Level: %s\n", g_db.streetChildren[index].riskLevel);
                printf("  Status: %s\n", g_db.streetChildren[index].status);
                printf("\n  Addiction & Recovery Records:\n");
                int foundRecords = 0;
                for (int aidx = 0; aidx < g_db.addictionRecordsCount; aidx++) {
                    AddictionRecord *record = &g_db.addictionRecords[aidx];
                    if (record->streetChildID == g_db.streetChildren[index].id) {
                        printf("  - Substance: %s | Assessment: %s | Progress: %s | Date: %s\n",
                               record->substance, record->assessment, record->progress, record->recordDate);
                        foundRecords = 1;
                    }
                }
                if (!foundRecords) {
                    printf("  No addiction/recovery records.\n");
                }
                found = 1;
                break;
            }
        }
        if (!found) {
            print_info("No specific care updates available for this beneficiary type.");
        }
    }
}

typedef enum {
    BENEFICIARY_KIND_GENERIC = 0,
    BENEFICIARY_KIND_ELDERLY,
    BENEFICIARY_KIND_ORPHAN,
    BENEFICIARY_KIND_STREET_CHILD
} BeneficiaryKind;

// Classifies the logged-in beneficiary by linked record type/profile so
// each gets a separate interface.
static BeneficiaryKind beneficiary_kind_for_current_user(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    Beneficiary *beneficiary = db_find_beneficiary(id);
    int index;
    if (beneficiary == NULL) return BENEFICIARY_KIND_GENERIC;
    if (db_is_active_orphan(id)) return BENEFICIARY_KIND_ORPHAN;
    for (index = 0; index < g_db.streetChildrenCount; index++) {
        if (g_db.streetChildren[index].beneficiaryID == id) {
            return BENEFICIARY_KIND_STREET_CHILD;
        }
    }
    for (index = 0; index < g_db.elderlyProfilesCount; index++) {
        if (g_db.elderlyProfiles[index].beneficiaryID == id) {
            return BENEFICIARY_KIND_ELDERLY;
        }
    }
    if (text_contains_ignore_case(beneficiary->type, "elderly")) {
        return BENEFICIARY_KIND_ELDERLY;
    }
    if (text_contains_ignore_case(beneficiary->type, "street")) {
        return BENEFICIARY_KIND_STREET_CHILD;
    }
    return BENEFICIARY_KIND_GENERIC;
}

static void show_beneficiary_type_line(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    Beneficiary *beneficiary = db_find_beneficiary(id);
    if (beneficiary != NULL) {
        printf("  Beneficiary type: %s\n", beneficiary->type);
    }
}

void dashboard_admin(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("ADMINISTRATOR DASHBOARD");
        printf("   1. Change my password\n");
        printf("   2. View notifications\n");
        printf("   3. Manage users\n");
        printf("   4. Manage NGOs & collaborations\n");
        printf("   5. Manage beneficiaries\n");
        printf("   6. Manage donations & sponsorships\n");
        printf("   7. Health management\n");
        printf("   8. Family & guardian management\n");
        printf("   9. Education & skill training\n");
        printf("  10. Emergency alerts\n");
        printf("  11. Support tickets\n");
        printf("  12. Reports & analytics\n");
        printf("  13. Backup data\n");
        printf("  14. Global search\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 14);
        switch (choice) {
            case 1: auth_change_password(); pause_screen(); break;
            case 2: notification_view_menu(); pause_screen(); break;
            case 3: user_management_menu(); break;
            case 4: ngo_admin_menu(); break;
            case 5: beneficiary_management_menu(); pause_screen(); break;
            case 6: donation_admin_menu(); break;
            case 7: health_staff_menu(); break;
            case 8: family_staff_menu(); break;
            case 9: education_staff_menu(); break;
            case 10: emergency_staff_menu(); break;
            case 11: ticket_admin_menu(); break;
            case 12: reports_menu(); break;
            case 13: backup_data(); pause_screen(); break;
            case 14: global_search(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_ngo(void) {
    int choice;
    int ngoID = ngo_current_id();
    do {
        clear_screen();
        show_dashboard_header("NGO PARTNER DASHBOARD");
        if (ngoID == 0) {
            print_warning("No NGO profile is linked to this account. Contact an administrator.");
        }
        printf("\n  1. Change my password\n");
        printf("  2. View notifications\n");
        printf("  3. Manage my NGO profile & networking\n");
        printf("  4. Manage volunteers & campaigns\n");
        printf("  5. Manage beneficiaries\n");
        printf("  6. Health records\n");
        printf("  0. Logout\n");
        choice = read_menu_choice(0, 6);
        switch (choice) {
            case 1: auth_change_password(); pause_screen(); break;
            case 2: notification_view_menu(); pause_screen(); break;
            case 3: ngo_self_profile_menu(); pause_screen(); break;
            case 4: if (ngoID > 0) volunteer_ngo_menu(ngoID); else campaign_ngo_menu(0); pause_screen(); break;
            case 5: beneficiary_management_menu(); pause_screen(); break;
            case 6: health_staff_menu(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_donor(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("DONOR DASHBOARD");
        printf("   1. Donate money / food / campaign / orphan\n");
        printf("   2. View my food delivery matches\n");
        printf("   3. View fundraising campaigns\n");
        printf("   4. View notifications\n");
        printf("   5. Help & support\n");
        printf("   6. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 6);
        switch (choice) {
            case 1: donation_donor_menu(); break;
            case 2:
                hunger_donor_food_matches_for_user(g_session.userID);
                pause_screen();
                break;
            case 3: campaign_public_list(); pause_screen(); break;
            case 4: notification_view_menu(); pause_screen(); break;
            case 5: support_menu_for_user(); break;
            case 6: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_volunteer(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("VOLUNTEER DASHBOARD");
        printf("   1. My profile, tasks & campaigns\n");
        printf("   2. Register a beneficiary\n");
        printf("   3. Report an emergency / send SOS\n");
        printf("   4. Report a food shortage\n");
        printf("   5. View notifications\n");
        printf("   6. Help & support\n");
        printf("   7. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 7);
        switch (choice) {
            case 1: volunteer_self_menu(); break;
            case 2: beneficiary_create_record(0, NULL, g_session.userID); pause_screen(); break;
            case 3: emergency_self_menu(); break;
            case 4: hunger_report_shortage_for_current(); pause_screen(); break;
            case 5: notification_view_menu(); pause_screen(); break;
            case 6: support_menu_for_user(); break;
            case 7: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_guardian(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("GUARDIAN DASHBOARD");
        printf("   1. View assigned beneficiary profiles\n");
        printf("   2. View health information\n");
        printf("   3. View education progress\n");
        printf("   4. View family & home-visit records\n");
        printf("   5. Elderly care: visits, fees & monthly summaries\n");
        printf("   6. Orphan care: sponsorship, aid & needs\n");
        printf("   7. View notifications\n");
        printf("   8. Help & support\n");
        printf("   9. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 9);
        switch (choice) {
            case 1: beneficiary_guardian_profiles_menu(); pause_screen(); break;
            case 2: health_guardian_menu(); pause_screen(); break;
            case 3: education_guardian_menu(); pause_screen(); break;
            case 4: family_guardian_menu(); pause_screen(); break;
            case 5: elderly_guardian_menu(); break;
            case 6: orphan_guardian_menu(); break;
            case 7: notification_view_menu(); pause_screen(); break;
            case 8: support_menu_for_user(); break;
            case 9: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_beneficiary_generic(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("BENEFICIARY DASHBOARD");
        show_beneficiary_type_line();
        printf("   1. View my profile\n");
        printf("   2. View my assistance history\n");
        printf("   3. View health information\n");
        printf("   4. View education progress\n");
        printf("   5. View care updates\n");
        printf("   6. Emergency SOS / report emergency\n");
        printf("   7. Submit a help request\n");
        printf("   8. View notifications\n");
        printf("   9. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 9);
        switch (choice) {
            case 1: beneficiary_self_profile_menu(); pause_screen(); break;
            case 2: assistance_history_for_current_beneficiary(); pause_screen(); break;
            case 3: health_beneficiary_menu(); pause_screen(); break;
            case 4: education_beneficiary_menu(); pause_screen(); break;
            case 5: care_updates_for_current_beneficiary(); pause_screen(); break;
            case 6: emergency_self_menu(); break;
            case 7: ticket_submit(g_session.userID, "Help request"); pause_screen(); break;
            case 8: notification_view_menu(); pause_screen(); break;
            case 9: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_beneficiary_elderly(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("ELDERLY BENEFICIARY DASHBOARD");
        show_beneficiary_type_line();
        printf("   1. View my profile\n");
        printf("   2. View my assistance history\n");
        printf("   3. View health information\n");
        printf("   4. View education progress\n");
        printf("   5. Elderly care: visits, fees & monthly summaries\n");
        printf("   6. Emergency SOS / report emergency\n");
        printf("   7. Submit a help request\n");
        printf("   8. View notifications\n");
        printf("   9. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 9);
        switch (choice) {
            case 1: beneficiary_self_profile_menu(); pause_screen(); break;
            case 2: assistance_history_for_current_beneficiary(); pause_screen(); break;
            case 3: health_beneficiary_menu(); pause_screen(); break;
            case 4: education_beneficiary_menu(); pause_screen(); break;
            case 5: elderly_beneficiary_menu(); pause_screen(); break;
            case 6: emergency_self_menu(); break;
            case 7: ticket_submit(g_session.userID, "Help request"); pause_screen(); break;
            case 8: notification_view_menu(); pause_screen(); break;
            case 9: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_beneficiary_orphan(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("ORPHAN BENEFICIARY DASHBOARD");
        show_beneficiary_type_line();
        printf("   1. View my profile\n");
        printf("   2. View my assistance history\n");
        printf("   3. View health information\n");
        printf("   4. View education progress\n");
        printf("   5. Orphan care: sponsorship, aid & needs\n");
        printf("   6. Emergency SOS / report emergency\n");
        printf("   7. Submit a help request\n");
        printf("   8. View notifications\n");
        printf("   9. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 9);
        switch (choice) {
            case 1: beneficiary_self_profile_menu(); pause_screen(); break;
            case 2: assistance_history_for_current_beneficiary(); pause_screen(); break;
            case 3: health_beneficiary_menu(); pause_screen(); break;
            case 4: education_beneficiary_menu(); pause_screen(); break;
            case 5: orphan_beneficiary_menu(); pause_screen(); break;
            case 6: emergency_self_menu(); break;
            case 7: ticket_submit(g_session.userID, "Help request"); pause_screen(); break;
            case 8: notification_view_menu(); pause_screen(); break;
            case 9: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

void dashboard_beneficiary_street_child(void) {
    int choice;
    do {
        clear_screen();
        show_dashboard_header("STREET CHILD BENEFICIARY DASHBOARD");
        show_beneficiary_type_line();
        printf("   1. View my profile\n");
        printf("   2. View my assistance history\n");
        printf("   3. View health information\n");
        printf("   4. View education progress\n");
        printf("   5. Street child care: identification, addiction, shelter & protection\n");
        printf("   6. Emergency SOS / report emergency\n");
        printf("   7. Submit a help request\n");
        printf("   8. View notifications\n");
        printf("   9. Change my password\n");
        printf("   0. Logout\n");
        choice = read_menu_choice(0, 9);
        switch (choice) {
            case 1: beneficiary_self_profile_menu(); pause_screen(); break;
            case 2: assistance_history_for_current_beneficiary(); pause_screen(); break;
            case 3: health_beneficiary_menu(); pause_screen(); break;
            case 4: education_beneficiary_menu(); pause_screen(); break;
            case 5: street_child_beneficiary_view(); pause_screen(); break;
            case 6: emergency_self_menu(); break;
            case 7: ticket_submit(g_session.userID, "Help request"); pause_screen(); break;
            case 8: notification_view_menu(); pause_screen(); break;
            case 9: auth_change_password(); pause_screen(); break;
            case 0: dashboard_logout(); break;
            default: break;
        }
    } while (choice != 0 && g_session.userID != 0);
}

// Legacy entry point retained for any direct callers; dispatches by type.
void dashboard_beneficiary(void) {
    switch (beneficiary_kind_for_current_user()) {
        case BENEFICIARY_KIND_ELDERLY: dashboard_beneficiary_elderly(); break;
        case BENEFICIARY_KIND_ORPHAN: dashboard_beneficiary_orphan(); break;
        case BENEFICIARY_KIND_STREET_CHILD: dashboard_beneficiary_street_child(); break;
        default: dashboard_beneficiary_generic(); break;
    }
}

void dashboard_for_current_user(void) {
    switch (g_session.role) {
        case ROLE_ADMIN: dashboard_admin(); break;
        case ROLE_NGO: dashboard_ngo(); break;
        case ROLE_DONOR: dashboard_donor(); break;
        case ROLE_VOLUNTEER: dashboard_volunteer(); break;
        case ROLE_GUARDIAN: dashboard_guardian(); break;
        case ROLE_BENEFICIARY:
            switch (beneficiary_kind_for_current_user()) {
                case BENEFICIARY_KIND_ELDERLY: dashboard_beneficiary_elderly(); break;
                case BENEFICIARY_KIND_ORPHAN: dashboard_beneficiary_orphan(); break;
                case BENEFICIARY_KIND_STREET_CHILD: dashboard_beneficiary_street_child(); break;
                default: dashboard_beneficiary_generic(); break;
            }
            break;
        default:
            print_error("No valid role is available for this session.");
            break;
    }
}
