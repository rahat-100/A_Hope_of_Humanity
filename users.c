#include "users.h"
#include "database.h"
#include "auth.h"
#include "beneficiary.h"

static int user_has_linked_profile(int userID, Role role) {
    int index;
    if (beneficiary_find_by_user(userID) != 0) {
        return 1;
    }
    if (db_find_volunteer_by_user(userID) != NULL) {
        return 1;
    }
    for (index = 0; index < g_db.ngosCount; index++) {
        if (g_db.ngos[index].leaderUserID == userID) {
            return 1;
        }
    }
    (void)role;
    return 0;
}

void user_list_all(void) {
    clear_screen();
    int index;
    print_heading("All User Accounts");
    printf("  %-4s %-18s %-32s %-14s %s\n",
           "ID", "Username", "Full name", "Role", "Status");
    print_line();
    for (index = 0; index < g_db.usersCount; index++) {
        User *user = &g_db.users[index];
        printf("  %-4d %-18.18s %-32.32s %-14.14s %s\n",
               user->id, user->username, user->fullName,
               role_name(user->role), user->active ? "Active" : "Inactive");
    }
    printf("\n  Total users: %d\n", g_db.usersCount);
}

static void update_user(void) {
    int id = read_int("  User ID: ", 1, INT_MAX);
    User *user = db_find_user(id);
    char input[200];
    if (user == NULL) {
        print_error("User not found.");
        return;
    }
    print_heading("Update User Account");
    printf("  Leave a value blank to keep the current value.\n");
    read_optional_text("  Full name: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(user->fullName, sizeof(user->fullName), input);
    read_optional_text("  Phone: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(user->phone, sizeof(user->phone), input);
    read_optional_text("  Email: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(user->email, sizeof(user->email), input);
    read_optional_text("  Address: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(user->address, sizeof(user->address), input);

    if (read_yes_no("  Change role?")) {
        Role newRole;
        if (user->id == g_session.userID) {
            print_error("You cannot change your own role.");
        } else if (user->role == ROLE_ADMIN && user->active &&
                   db_count_active_users_by_role(ROLE_ADMIN) <= 1) {
            print_error("The last active administrator cannot be demoted.");
        } else if (user_has_linked_profile(user->id, user->role)) {
            print_error("Role change refused because this user has linked domain records.");
            print_info("Deactivate this account and create a correctly typed account instead.");
        } else {
            newRole = choose_role(1);
            user->role = newRole;
            print_success("Role updated.");
        }
    }
    if (read_yes_no("  Toggle active/inactive status?")) {
        if (user->id == g_session.userID) {
            print_error("You cannot deactivate your own account.");
        } else if (user->active && user->role == ROLE_ADMIN &&
                   db_count_active_users_by_role(ROLE_ADMIN) <= 1) {
            print_error("The last active administrator cannot be deactivated.");
        } else {
            user->active = !user->active;
            print_success(user->active ? "Account activated." : "Account deactivated.");
        }
    }
    if (db_save_users()) {
        print_success("User account saved.");
        log_activity(g_session.userID, "Admin", "Update user",
                     "User account details updated");
    } else {
        print_error("User account could not be saved.");
    }
}

void user_search_menu(void) {
    clear_screen();
    char keyword[100];
    int index;
    int found = 0;
    read_text("  Search username/full name/phone: ", keyword, sizeof(keyword));
    print_heading("User Search Results");
    for (index = 0; index < g_db.usersCount; index++) {
        User *user = &g_db.users[index];
        if (text_contains_ignore_case(user->username, keyword) ||
            text_contains_ignore_case(user->fullName, keyword) ||
            text_contains_ignore_case(user->phone, keyword)) {
            printf("  ID %-4d  %-20s  %-30.30s  %-14.14s  %s\n",
                   user->id, user->username, user->fullName,
                   role_name(user->role), user->active ? "Active" : "Inactive");
            found++;
        }
    }
    if (found == 0) {
        print_info("No matching user found.");
    }
}

void user_management_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Manage Users (FR-01 / FR-02)");
        printf("  1. List users\n");
        printf("  2. Search users\n");
        printf("  3. Add user account\n");
        printf("  4. Update user / role / status\n");
        printf("  5. Reset user password\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1:
                user_list_all();
                pause_screen();
                break;
            case 2:
                user_search_menu();
                pause_screen();
                break;
            case 3:
                auth_add_user_by_admin();
                pause_screen();
                break;
            case 4:
                update_user();
                pause_screen();
                break;
            case 5: {
                int id = read_int("  User ID: ", 1, INT_MAX);
                auth_admin_reset_password(id);
                pause_screen();
                break;
            }
            default:
                break;
        }
    } while (choice != 0);
}
