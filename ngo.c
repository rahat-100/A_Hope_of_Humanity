#include "ngo.h"
#include "database.h"

int ngo_current_id(void) {
    return db_find_ngo_by_leader(g_session.userID);
}

void ngo_view_record(const NGO *ngo) {
    if (ngo == NULL) {
        print_error("NGO record not found.");
        return;
    }
    printf("\n  ID: %d\n", ngo->id);
    printf("  Name: %s\n", ngo->name);
    printf("  Focus area: %s\n", ngo->focusArea);
    printf("  Contact: %s\n", ngo->contact);
    printf("  Address: %s\n", ngo->address);
    printf("  Status: %s\n", ngo->status);
    printf("  Leader user ID: %d\n", ngo->leaderUserID);
    printf("  Registered: %s\n", ngo->createdAt);
}

void ngo_list_all(void) {
    clear_screen();
    int index;
    print_heading("Registered NGOs / Community Organizations");
    printf("  %-4s %-28s %-20s %-12s %s\n",
           "ID", "Name", "Focus", "Status", "Address");
    print_line();
    for (index = 0; index < g_db.ngosCount; index++) {
        NGO *ngo = &g_db.ngos[index];
        printf("  %-4d %-28.28s %-20.20s %-12.12s %.30s\n",
               ngo->id, ngo->name, ngo->focusArea, ngo->status, ngo->address);
    }
    if (g_db.ngosCount == 0) {
        print_info("No NGO records found. Create an NGO user account first.");
    }
}

int ngo_create_record(int leaderUserID, int actorUserID) {
    User *leader;
    NGO *ngo;
    int index;

    if (actorUserID != g_session.userID) {
        actorUserID = g_session.userID;
    }
    leader = db_find_user(leaderUserID);
    if (leader == NULL || leader->role != ROLE_NGO) {
        print_error("Leader must be an existing user with the NGO Partner role.");
        return 0;
    }
    for (index = 0; index < g_db.ngosCount; index++) {
        if (g_db.ngos[index].leaderUserID == leaderUserID) {
            print_error("This NGO user already leads an organization.");
            return 0;
        }
    }
    if (g_db.ngosCount >= MAX_NGOS) {
        print_error("NGO storage is full.");
        return 0;
    }
    ngo = &g_db.ngos[g_db.ngosCount];
    memset(ngo, 0, sizeof(*ngo));
    ngo->id = next_id_from_records(g_db.ngos, sizeof(g_db.ngos[0]),
                                   g_db.ngosCount);
    ngo->leaderUserID = leaderUserID;
    read_text("  NGO name: ", ngo->name, sizeof(ngo->name));
    read_text("  Contact number: ", ngo->contact, sizeof(ngo->contact));
    read_text("  Address: ", ngo->address, sizeof(ngo->address));
    read_text("  Focus area: ", ngo->focusArea, sizeof(ngo->focusArea));
    copy_text(ngo->status, sizeof(ngo->status), "Active");
    today_text(ngo->createdAt, sizeof(ngo->createdAt));
    g_db.ngosCount++;
    if (!db_save_ngos()) {
        g_db.ngosCount--;
        print_error("NGO profile could not be saved.");
        return 0;
    }
    print_success("NGO profile created.");
    log_activity(actorUserID, "NGO", "Create NGO", "NGO profile created");
    return ngo->id;
}

static void ngo_update_record(int ngoID) {
    clear_screen();
    NGO *ngo = db_find_ngo(ngoID);
    char input[250];
    if (ngo == NULL) {
        print_error("NGO not found.");
        return;
    }
    if (g_session.role == ROLE_NGO && ngo->leaderUserID != g_session.userID) {
        print_error("You may only update your own NGO profile.");
        return;
    }
    print_heading("Update NGO Profile");
    printf("  Leave a value blank to keep the current value.\n");
    read_optional_text("  Name: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(ngo->name, sizeof(ngo->name), input);
    read_optional_text("  Contact: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(ngo->contact, sizeof(ngo->contact), input);
    read_optional_text("  Address: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(ngo->address, sizeof(ngo->address), input);
    read_optional_text("  Focus area: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(ngo->focusArea, sizeof(ngo->focusArea), input);
    if (g_session.role == ROLE_ADMIN) {
        read_optional_text("  Status (Active/Inactive/Suspended): ", input, sizeof(input));
        if (input[0] != '\0') copy_text(ngo->status, sizeof(ngo->status), input);
    }
    if (db_save_ngos()) {
        print_success("NGO profile updated.");
        log_activity(g_session.userID, "NGO", "Update NGO", "NGO profile updated");
    } else {
        print_error("NGO update could not be saved.");
    }
}

static void collaboration_list(void) {
    clear_screen();
    int index;
    print_heading("NGO Collaboration Records");
    printf("  %-4s %-25s %-25s %-12s %s\n",
           "ID", "NGO A", "NGO B", "Status", "Purpose");
    print_line();
    for (index = 0; index < g_db.collaborationsCount; index++) {
        Collaboration *collaboration = &g_db.collaborations[index];
        char nameA[150];
        char nameB[150];
        db_ngo_name(collaboration->ngoAID, nameA, sizeof(nameA));
        db_ngo_name(collaboration->ngoBID, nameB, sizeof(nameB));
        printf("  %-4d %-25.25s %-25.25s %-12.12s %.28s\n",
               collaboration->id, nameA, nameB,
               collaboration->status, collaboration->purpose);
    }
    if (g_db.collaborationsCount == 0) {
        print_info("No collaboration records found.");
    }
}

static void collaboration_add(int ownNgoID) {
    int partnerID;
    int firstID;
    int secondID;
    Collaboration *collaboration;
    NGO *partner;
    int index;
    int duplicate = 0;

    if (ownNgoID > 0) {
        firstID = ownNgoID;
        partnerID = read_int("  Partner NGO ID: ", 1, INT_MAX);
    } else {
        firstID = read_int("  First NGO ID: ", 1, INT_MAX);
        partnerID = read_int("  Second NGO ID: ", 1, INT_MAX);
    }
    secondID = partnerID;
    if (firstID == secondID) {
        print_error("An NGO cannot collaborate with itself.");
        return;
    }
    if (db_find_ngo(firstID) == NULL || db_find_ngo(secondID) == NULL) {
        print_error("One or both NGO IDs do not exist.");
        return;
    }
    for (index = 0; index < g_db.collaborationsCount; index++) {
        Collaboration *existing = &g_db.collaborations[index];
        if (((existing->ngoAID == firstID && existing->ngoBID == secondID) ||
             (existing->ngoAID == secondID && existing->ngoBID == firstID)) &&
            text_equals_ignore_case(existing->status, "active")) {
            duplicate = 1;
            break;
        }
    }
    if (duplicate) {
        print_error("An active collaboration already exists for these NGOs.");
        return;
    }
    if (g_db.collaborationsCount >= MAX_COLLABORATIONS) {
        print_error("Collaboration storage is full.");
        return;
    }
    collaboration = &g_db.collaborations[g_db.collaborationsCount];
    memset(collaboration, 0, sizeof(*collaboration));
    collaboration->id = next_id_from_records(g_db.collaborations,
                                             sizeof(g_db.collaborations[0]),
                                             g_db.collaborationsCount);
    collaboration->ngoAID = firstID;
    collaboration->ngoBID = secondID;
    read_text("  Purpose / shared task: ", collaboration->purpose,
              sizeof(collaboration->purpose));
    copy_text(collaboration->status, sizeof(collaboration->status), "Active");
    today_text(collaboration->date, sizeof(collaboration->date));
    g_db.collaborationsCount++;
    if (!db_save_collaborations()) {
        g_db.collaborationsCount--;
        print_error("Collaboration could not be saved.");
        return;
    }
    partner = db_find_ngo(secondID);
    if (partner != NULL && partner->leaderUserID > 0) {
        char message[400];
        snprintf(message, sizeof(message),
                 "NGO #%d proposed a collaboration: %s", firstID,
                 collaboration->purpose);
        db_send_notification(partner->leaderUserID, "NGO collaboration", message);
    }
    print_success("Collaboration record added.");
    log_activity(g_session.userID, "NGO", "Create collaboration",
                 "NGO-to-NGO collaboration recorded");
}

static void collaboration_update_status(void) {
    int id = read_int("  Collaboration ID: ", 1, INT_MAX);
    Collaboration *collaboration = NULL;
    char status[30];
    int index;
    for (index = 0; index < g_db.collaborationsCount; index++) {
        if (g_db.collaborations[index].id == id) {
            collaboration = &g_db.collaborations[index];
            break;
        }
    }
    if (collaboration == NULL) {
        print_error("Collaboration not found.");
        return;
    }
    printf("  Status options: Proposed, Active, Completed, Cancelled\n");
    read_text("  New status: ", status, sizeof(status));
    copy_text(collaboration->status, sizeof(collaboration->status), status);
    if (db_save_collaborations()) {
        print_success("Collaboration status updated.");
        log_activity(g_session.userID, "NGO", "Update collaboration",
                     "Collaboration status changed");
    } else {
        print_error("Status update could not be saved.");
    }
}

void ngo_collaboration_menu(int ownNgoID) {
    int choice;
    do {
        clear_screen();
        print_heading("NGO Networking & Collaboration (FR-04)");
        printf("  1. List collaborations\n");
        printf("  2. Add collaboration / shared task\n");
        printf("  3. Update collaboration status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1:
                collaboration_list();
                pause_screen();
                break;
            case 2:
                collaboration_add(ownNgoID);
                pause_screen();
                break;
            case 3:
                collaboration_update_status();
                pause_screen();
                break;
            default:
                break;
        }
    } while (choice != 0);
}

void ngo_self_profile_menu(void) {
    clear_screen();
    int id = ngo_current_id();
    if (id == 0) {
        print_error("No NGO profile is linked to this account. Contact an administrator.");
        return;
    }
    print_heading("My NGO Profile");
    ngo_view_record(db_find_ngo(id));
    if (read_yes_no("  Update profile now?")) {
        ngo_update_record(id);
    }
    ngo_collaboration_menu(id);
}

void ngo_admin_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Manage NGOs (FR-04)");
        printf("  1. List NGOs\n");
        printf("  2. Create NGO profile for an NGO user\n");
        printf("  3. Update an NGO\n");
        printf("  4. NGO collaboration records\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 4);
        switch (choice) {
            case 1:
                ngo_list_all();
                pause_screen();
                break;
            case 2: {
                int leaderID = read_int("  NGO leader user ID: ", 1, MAX_USERS);
                ngo_create_record(leaderID, g_session.userID);
                pause_screen();
                break;
            }
            case 3: {
                int id = read_int("  NGO ID: ", 1, INT_MAX);
                ngo_update_record(id);
                pause_screen();
                break;
            }
            case 4:
                ngo_collaboration_menu(0);
                break;
            default:
                break;
        }
    } while (choice != 0);
}
