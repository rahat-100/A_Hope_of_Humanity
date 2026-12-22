#include "beneficiary.h"
#include "database.h"

static const char *beneficiary_type_choices(void) {
    printf("  Types: 1. Street Child  2. Elderly  3. Orphan\n");
    printf("         4. Hunger Relief  5. General\n");
    return "";
}

static int choose_beneficiary_type(char *output, size_t size) {
    int choice;
    beneficiary_type_choices();
    choice = read_int("  Choose type: ", 1, 5);
    switch (choice) {
        case 1: copy_text(output, size, "Street Child"); break;
        case 2: copy_text(output, size, "Elderly"); break;
        case 3: copy_text(output, size, "Orphan"); break;
        case 4: copy_text(output, size, "Hunger Relief"); break;
        default: copy_text(output, size, "General"); break;
    }
    return 1;
}

int beneficiary_find_by_user(int userID) {
    int index;
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        if (g_db.beneficiaries[index].userID == userID) {
            return g_db.beneficiaries[index].id;
        }
    }
    return 0;
}

int beneficiary_create_record(int linkedUserID, const char *fixedType,
                              int actorUserID) {
    clear_screen();
    Beneficiary *beneficiary;
    User *linkedUser = NULL;
    int guardianID = 0;
    int newID;

    if (g_db.beneficiariesCount >= MAX_BENEFICIARIES) {
        print_error("Beneficiary storage is full.");
        return 0;
    }
    if (linkedUserID > 0) {
        linkedUser = db_find_user(linkedUserID);
        if (linkedUser == NULL) {
            print_error("The linked user account does not exist.");
            return 0;
        }
        if (linkedUser->role != ROLE_BENEFICIARY) {
            print_error("Only an account with the Beneficiary role can be linked.");
            return 0;
        }
        if (beneficiary_find_by_user(linkedUserID) != 0) {
            print_error("This user account already has a beneficiary profile.");
            return 0;
        }
    }

    beneficiary = &g_db.beneficiaries[g_db.beneficiariesCount];
    memset(beneficiary, 0, sizeof(*beneficiary));
    newID = next_id_from_records(g_db.beneficiaries,
                                 sizeof(g_db.beneficiaries[0]),
                                 g_db.beneficiariesCount);
    beneficiary->id = newID;
    beneficiary->userID = linkedUserID > 0 ? linkedUserID : 0;

    print_heading("Create Beneficiary Profile");
    read_text("  Full name: ", beneficiary->name, sizeof(beneficiary->name));
    beneficiary->age = read_int("  Age: ", 0, 120);
    read_text("  Gender: ", beneficiary->gender, sizeof(beneficiary->gender));
    if (fixedType != NULL && fixedType[0] != '\0') {
        copy_text(beneficiary->type, sizeof(beneficiary->type), fixedType);
        printf("  Beneficiary type: %s\n", beneficiary->type);
    } else {
        choose_beneficiary_type(beneficiary->type, sizeof(beneficiary->type));
    }
    read_text("  Location / address: ", beneficiary->location,
              sizeof(beneficiary->location));
    read_text("  Current needs: ", beneficiary->needs, sizeof(beneficiary->needs));
    copy_text(beneficiary->status, sizeof(beneficiary->status), "Active");
    today_text(beneficiary->createdAt, sizeof(beneficiary->createdAt));

    guardianID = read_int("  Guardian user ID (0 if none): ", 0, MAX_USERS);
    if (guardianID > 0) {
        User *guardian = db_find_user(guardianID);
        if (guardian == NULL || guardian->role != ROLE_GUARDIAN || !guardian->active) {
            print_warning("Guardian not assigned: the ID must be an active Guardian user.");
            guardianID = 0;
        }
    }
    beneficiary->guardianUserID = guardianID;

    g_db.beneficiariesCount++;
    if (!db_save_beneficiaries()) {
        g_db.beneficiariesCount--;
        print_error("The profile was not added because saving failed.");
        return 0;
    }
    if (guardianID > 0) {
        char message[300];
        snprintf(message, sizeof(message),
                 "You were assigned as guardian of beneficiary %s (#%d).",
                 beneficiary->name, beneficiary->id);
        db_send_notification(guardianID, "New guardian assignment", message);
    }
    {
        char details[200];
        snprintf(details, sizeof(details), "Created beneficiary #%d (%s)",
                 beneficiary->id, beneficiary->name);
        log_activity(actorUserID, "Beneficiary", "Create profile", details);
    }
    print_success("Beneficiary profile created.");
    printf("  Beneficiary ID: %d\n", beneficiary->id);
    return beneficiary->id;
}

void beneficiary_view_record(const Beneficiary *beneficiary) {
    char guardian[150];
    if (beneficiary == NULL) {
        print_error("Beneficiary record not found.");
        return;
    }
    printf("\n  ID: %d\n", beneficiary->id);
    printf("  Name: %s\n", beneficiary->name);
    printf("  Age / Gender: %d / %s\n", beneficiary->age, beneficiary->gender);
    printf("  Type: %s\n", beneficiary->type);
    printf("  Location: %s\n", beneficiary->location);
    printf("  Needs: %s\n", beneficiary->needs);
    printf("  Status: %s\n", beneficiary->status);
    if (beneficiary->guardianUserID > 0) {
        db_user_name(beneficiary->guardianUserID, guardian, sizeof(guardian));
        printf("  Guardian: %s\n", guardian);
    } else {
        printf("  Guardian: Not assigned\n");
    }
    if (beneficiary->userID > 0) {
        printf("  Linked user account ID: %d\n", beneficiary->userID);
    }
    printf("  Registered: %s\n", beneficiary->createdAt);
}

void beneficiary_list_all(void) {
    int index;
    clear_screen();
    print_heading("All Beneficiaries");
    printf("  %-5s %-25s %-5s %-16s %-16s %s\n",
           "ID", "Name", "Age", "Type", "Status", "Location");
    print_line();
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        printf("  %-5d %-25.25s %-5d %-16.16s %-16.16s %.30s\n",
               beneficiary->id, beneficiary->name, beneficiary->age,
               beneficiary->type, beneficiary->status, beneficiary->location);
    }
    if (g_db.beneficiariesCount == 0) {
        print_info("No beneficiary records found.");
    }
}

static void search_beneficiaries(void) {
    char keyword[100];
    int index;
    int found = 0;
    clear_screen();
    read_text("  Search name/location/type: ", keyword, sizeof(keyword));
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        if (text_contains_ignore_case(beneficiary->name, keyword) ||
            text_contains_ignore_case(beneficiary->location, keyword) ||
            text_contains_ignore_case(beneficiary->type, keyword)) {
            beneficiary_view_record(beneficiary);
            print_line();
            found++;
        }
    }
    if (found == 0) {
        print_info("No matching beneficiary found.");
    } else {
        printf("  %d match(es).\n", found);
    }
}

static void update_beneficiary(void) {
    int id;
    Beneficiary *beneficiary;
    clear_screen();
    print_heading("Update Beneficiary");
    id = read_int("  Beneficiary ID: ", 1, INT_MAX);
    beneficiary = db_find_beneficiary(id);
    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    printf("  Leave a value blank to keep the current value.\n");
    {
        char input[300];
        read_optional_text("  Name: ", input, sizeof(input));
        if (input[0] != '\0') copy_text(beneficiary->name, sizeof(beneficiary->name), input);
        read_optional_text("  Age (0-120): ", input, sizeof(input));
        if (input[0] != '\0') {
            int age = atoi(input);
            if (age >= 0 && age <= 120) beneficiary->age = age;
            else print_warning("Invalid age ignored.");
        }
        read_optional_text("  Gender: ", input, sizeof(input));
        if (input[0] != '\0') copy_text(beneficiary->gender, sizeof(beneficiary->gender), input);
        read_optional_text("  Location: ", input, sizeof(input));
        if (input[0] != '\0') copy_text(beneficiary->location, sizeof(beneficiary->location), input);
        read_optional_text("  Needs: ", input, sizeof(input));
        if (input[0] != '\0') copy_text(beneficiary->needs, sizeof(beneficiary->needs), input);
        printf("  Status options: Active, Inactive, Reintegrated, Closed\n");
        read_optional_text("  Status: ", input, sizeof(input));
        if (input[0] != '\0') copy_text(beneficiary->status, sizeof(beneficiary->status), input);
    }
    if (db_save_beneficiaries()) {
        print_success("Beneficiary updated.");
        log_activity(g_session.userID, "Beneficiary", "Update profile", "Beneficiary updated");
    } else {
        print_error("Update could not be saved.");
    }
}

int beneficiary_assign_guardian(int beneficiaryID, int guardianUserID,
                                int actorUserID) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    User *guardian = db_find_user(guardianUserID);
    FamilyProfile *family = NULL;
    int index;

    if (beneficiary == NULL) {
        print_error("Beneficiary not found.");
        return 0;
    }
    if (guardian == NULL || guardian->role != ROLE_GUARDIAN || !guardian->active) {
        print_error("Guardian must be an active user with the Guardian role.");
        return 0;
    }
    beneficiary->guardianUserID = guardianUserID;
    for (index = 0; index < g_db.familiesCount; index++) {
        if (g_db.families[index].beneficiaryID == beneficiaryID) {
            family = &g_db.families[index];
            break;
        }
    }
    if (family == NULL && g_db.familiesCount < MAX_FAMILIES) {
        family = &g_db.families[g_db.familiesCount];
        memset(family, 0, sizeof(*family));
        family->id = next_id_from_records(g_db.families,
                                          sizeof(g_db.families[0]),
                                          g_db.familiesCount);
        family->beneficiaryID = beneficiaryID;
        g_db.familiesCount++;
    }
    if (family != NULL) {
        family->guardianUserID = guardianUserID;
        copy_text(family->contact, sizeof(family->contact), guardian->phone);
        copy_text(family->homeAddress, sizeof(family->homeAddress),
                  beneficiary->location);
        current_timestamp_text(family->updatedAt, sizeof(family->updatedAt));
        db_save_families();
    }
    if (!db_save_beneficiaries()) {
        print_error("Guardian assignment could not be saved.");
        return 0;
    }
    {
        char message[300];
        snprintf(message, sizeof(message),
                 "You are now guardian of %s (#%d), location: %s.",
                 beneficiary->name, beneficiary->id, beneficiary->location);
        db_send_notification(guardianUserID, "Guardian assignment", message);
        log_activity(actorUserID, "Family", "Assign guardian",
                     "Guardian linked to beneficiary");
    }
    print_success("Guardian assigned and notified.");
    return 1;
}

void beneficiary_management_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Beneficiary Profile Management (FR-03)");
        printf("  1. Add beneficiary\n");
        printf("  2. List all beneficiaries\n");
        printf("  3. Search beneficiaries\n");
        printf("  4. Update beneficiary\n");
        printf("  5. Assign guardian\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1:
                beneficiary_create_record(0, NULL, g_session.userID);
                pause_screen();
                break;
            case 2:
                beneficiary_list_all();
                pause_screen();
                break;
            case 3:
                search_beneficiaries();
                pause_screen();
                break;
            case 4:
                update_beneficiary();
                pause_screen();
                break;
            case 5: {
                int beneficiaryID = read_int("  Beneficiary ID: ", 1, INT_MAX);
                int guardianID = read_int("  Guardian user ID: ", 1, MAX_USERS);
                beneficiary_assign_guardian(beneficiaryID, guardianID,
                                            g_session.userID);
                pause_screen();
                break;
            }
            default:
                break;
        }
    } while (choice != 0);
}

int beneficiary_ensure_self_profile(void) {
    int id = beneficiary_find_by_user(g_session.userID);
    if (id != 0) {
        return id;
    }
    print_warning("No beneficiary profile is linked to this account yet.");
    if (read_yes_no("  Create one now?")) {
        return beneficiary_create_record(g_session.userID, NULL,
                                         g_session.userID);
    }
    return 0;
}

void beneficiary_self_profile_menu(void) {
    int id = beneficiary_ensure_self_profile();
    Beneficiary *beneficiary;
    if (id == 0) {
        return;
    }
    beneficiary = db_find_beneficiary(id);
    clear_screen();
    print_heading("My Beneficiary Profile");
    beneficiary_view_record(beneficiary);
}

void beneficiary_guardian_profiles_menu(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("Assigned Beneficiary Profiles");
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        Beneficiary *beneficiary = &g_db.beneficiaries[index];
        if (db_is_guardian_of(g_session.userID, beneficiary->id)) {
            beneficiary_view_record(beneficiary);
            print_line();
            found++;
        }
    }
    if (found == 0) {
        print_info("No beneficiary is currently assigned to you.");
    }
}
