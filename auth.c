#include "auth.h"
#include "database.h"
#include "beneficiary.h"

static int add_linked_profile(User *user) {
    if (user->role == ROLE_NGO) {
        NGO *ngo;
        if (g_db.ngosCount >= MAX_NGOS) {
            print_warning("NGO storage is full. The account was created without an NGO profile.");
            return 0;
        }
        ngo = &g_db.ngos[g_db.ngosCount];
        memset(ngo, 0, sizeof(*ngo));
        ngo->id = next_id_from_records(g_db.ngos, sizeof(g_db.ngos[0]),
                                       g_db.ngosCount);
        ngo->leaderUserID = user->id;
        print_heading("NGO Profile");
        read_text("  NGO / community organization name: ", ngo->name,
                  sizeof(ngo->name));
        copy_text(ngo->contact, sizeof(ngo->contact), user->phone);
        copy_text(ngo->address, sizeof(ngo->address), user->address);
        read_text("  Focus area (education, food, shelter, etc.): ",
                  ngo->focusArea, sizeof(ngo->focusArea));
        copy_text(ngo->status, sizeof(ngo->status), "Active");
        today_text(ngo->createdAt, sizeof(ngo->createdAt));
        g_db.ngosCount++;
        if (!db_save_ngos()) {
            g_db.ngosCount--;
            print_warning("NGO profile could not be saved.");
            return 0;
        }
        print_success("NGO profile created.");
        return 1;
    }
    if (user->role == ROLE_VOLUNTEER) {
        Volunteer *volunteer;
        if (g_db.volunteersCount >= MAX_VOLUNTEERS) {
            print_warning("Volunteer storage is full. Contact an administrator.");
            return 0;
        }
        volunteer = &g_db.volunteers[g_db.volunteersCount];
        memset(volunteer, 0, sizeof(*volunteer));
        volunteer->id = next_id_from_records(g_db.volunteers,
                                             sizeof(g_db.volunteers[0]),
                                             g_db.volunteersCount);
        volunteer->userID = user->id;
        print_heading("Volunteer Profile");
        read_text("  Skills: ", volunteer->skills, sizeof(volunteer->skills));
        read_text("  Availability: ", volunteer->availability,
                  sizeof(volunteer->availability));
        copy_text(volunteer->status, sizeof(volunteer->status), "Active");
        today_text(volunteer->joinedDate, sizeof(volunteer->joinedDate));
        g_db.volunteersCount++;
        if (!db_save_volunteers()) {
            g_db.volunteersCount--;
            print_warning("Volunteer profile could not be saved.");
            return 0;
        }
        print_success("Volunteer profile created.");
        return 1;
    }
    if (user->role == ROLE_BENEFICIARY) {
        return beneficiary_create_record(user->id, NULL, user->id) != 0;
    }
    return 1;
}

static int create_user_account(int allowAdminRole) {
    clear_screen();
    User *user;
    Role role;
    char username[50];
    char password[MAX_PASSWORD_TEXT];
    char confirmation[MAX_PASSWORD_TEXT];
    char salt[17];
    char hash[17];
    int newID;

    if (g_db.usersCount >= MAX_USERS) {
        print_error("User storage is full.");
        return 0;
    }
    print_heading("Create User Account");
    role = choose_role(allowAdminRole);

    while (1) {
        read_text("  Username (no spaces are required): ", username,
                  sizeof(username));
        if (strchr(username, ' ') != NULL) {
            print_error("Username cannot contain spaces.");
            continue;
        }
        if (strlen(username) < 3) {
            print_error("Username must contain at least 3 characters.");
            continue;
        }
        if (db_username_exists(username, 0)) {
            print_error("That username is already registered.");
            continue;
        }
        break;
    }

    user = &g_db.users[g_db.usersCount];
    memset(user, 0, sizeof(*user));
    newID = next_id_from_records(g_db.users, sizeof(g_db.users[0]),
                                 g_db.usersCount);
    user->id = newID;
    copy_text(user->username, sizeof(user->username), username);
    read_text("  Full name: ", user->fullName, sizeof(user->fullName));
    read_text("  Phone: ", user->phone, sizeof(user->phone));
    read_text("  Email: ", user->email, sizeof(user->email));
    read_text("  Address: ", user->address, sizeof(user->address));

    while (1) {
        read_text("  Password (minimum 6 characters): ", password,
                  sizeof(password));
        if (strlen(password) < MIN_PASSWORD_LENGTH) {
            print_error("Password is too short.");
            continue;
        }
        read_text("  Confirm password: ", confirmation, sizeof(confirmation));
        if (strcmp(password, confirmation) != 0) {
            print_error("Passwords do not match.");
            continue;
        }
        break;
    }

    make_salt(salt, sizeof(salt));
    hash_password(username, salt, password, hash, sizeof(hash));
    copy_text(user->salt, sizeof(user->salt), salt);
    copy_text(user->passwordHash, sizeof(user->passwordHash), hash);
    user->role = role;
    user->active = 1;
    today_text(user->createdAt, sizeof(user->createdAt));
    g_db.usersCount++;
    if (!db_save_users()) {
        g_db.usersCount--;
        print_error("Registration failed because the account could not be saved.");
        return 0;
    }

    print_success("Account created.");
    printf("  User ID: %d\n  Username: %s\n  Role: %s\n",
           user->id, user->username, role_name(user->role));
    log_activity(user->id, "Authentication", "Registration",
                 "A new user account was created");
    {
        char message[300];
        snprintf(message, sizeof(message),
                 "New %s account: %s (#%d).", role_name(user->role),
                 user->fullName, user->id);
        db_notify_admins("New user registration", message);
    }
    add_linked_profile(user);
    return user->id;
}

int auth_register_public(void) {
    return create_user_account(0);
}

int auth_add_user_by_admin(void) {
    if (!auth_require_admin()) {
        return 0;
    }
    return create_user_account(1);
}

int auth_login(void) {
    int attempts;
    for (attempts = 0; attempts < 3; attempts++) {
        clear_screen();
        char username[50];
        char password[MAX_PASSWORD_TEXT];
        Role role;
        User *user;
        char hash[17];

        print_heading("Login");
        role = choose_role(1);
        read_text("  Username: ", username, sizeof(username));
        read_text("  Password: ", password, sizeof(password));
        user = db_find_username(username);
        if (user == NULL) {
            print_error("Invalid username, password, or role.");
            continue;
        }
        hash_password(user->username, user->salt, password, hash, sizeof(hash));
        if (strcmp(hash, user->passwordHash) != 0 || user->role != role) {
            print_error("Invalid username, password, or role.");
            continue;
        }
        if (!user->active) {
            print_error("This account has been deactivated. Contact an administrator.");
            return 0;
        }
        g_session.userID = user->id;
        g_session.role = user->role;
        copy_text(g_session.username, sizeof(g_session.username), user->username);
        copy_text(g_session.fullName, sizeof(g_session.fullName), user->fullName);
        print_success("Login successful.");
        printf("  Welcome, %s (%s).\n", user->fullName, role_name(user->role));
        log_activity(user->id, "Authentication", "Login", "Login successful");
        if (db_unread_notifications(user->id) > 0) {
            printf("  You have %d unread notification(s).\n",
                   db_unread_notifications(user->id));
        }
        return 1;
    }
    print_error("Too many failed attempts. Returning to the main menu.");
    log_activity(0, "Authentication", "Failed login",
                 "Three failed login attempts");
    return 0;
}

int auth_change_password(void) {
    clear_screen();
    User *user = db_find_user(g_session.userID);
    char oldPassword[MAX_PASSWORD_TEXT];
    char newPassword[MAX_PASSWORD_TEXT];
    char confirmation[MAX_PASSWORD_TEXT];
    char oldHash[17];
    char salt[17];
    char newHash[17];

    if (user == NULL) {
        print_error("Current account not found.");
        return 0;
    }
    print_heading("Change Password");
    read_text("  Current password: ", oldPassword, sizeof(oldPassword));
    hash_password(user->username, user->salt, oldPassword, oldHash, sizeof(oldHash));
    if (strcmp(oldHash, user->passwordHash) != 0) {
        print_error("Current password is incorrect.");
        return 0;
    }
    read_text("  New password (minimum 6 characters): ", newPassword,
              sizeof(newPassword));
    if (strlen(newPassword) < MIN_PASSWORD_LENGTH) {
        print_error("New password is too short.");
        return 0;
    }
    read_text("  Confirm new password: ", confirmation, sizeof(confirmation));
    if (strcmp(newPassword, confirmation) != 0) {
        print_error("New passwords do not match.");
        return 0;
    }
    make_salt(salt, sizeof(salt));
    hash_password(user->username, salt, newPassword, newHash, sizeof(newHash));
    copy_text(user->salt, sizeof(user->salt), salt);
    copy_text(user->passwordHash, sizeof(user->passwordHash), newHash);
    if (!db_save_users()) {
        print_error("Password could not be saved.");
        return 0;
    }
    print_success("Password changed.");
    log_activity(user->id, "Authentication", "Password changed",
                 "User changed own password");
    return 1;
}

int auth_admin_reset_password(int userID) {
    User *user = db_find_user(userID);
    char newPassword[MAX_PASSWORD_TEXT];
    char confirmation[MAX_PASSWORD_TEXT];
    char salt[17];
    char hash[17];
    if (!auth_require_admin()) {
        return 0;
    }
    if (user == NULL) {
        print_error("User not found.");
        return 0;
    }
    read_text("  New password (minimum 6 characters): ", newPassword,
              sizeof(newPassword));
    if (strlen(newPassword) < MIN_PASSWORD_LENGTH) {
        print_error("Password is too short.");
        return 0;
    }
    read_text("  Confirm new password: ", confirmation, sizeof(confirmation));
    if (strcmp(newPassword, confirmation) != 0) {
        print_error("Passwords do not match.");
        return 0;
    }
    make_salt(salt, sizeof(salt));
    hash_password(user->username, salt, newPassword, hash, sizeof(hash));
    copy_text(user->salt, sizeof(user->salt), salt);
    copy_text(user->passwordHash, sizeof(user->passwordHash), hash);
    if (db_save_users()) {
        print_success("Password reset.");
        log_activity(g_session.userID, "Admin", "Reset password",
                     "Administrator reset a user password");
        return 1;
    }
    print_error("Password reset could not be saved.");
    return 0;
}

int auth_current_user_is_admin(void) {
    return g_session.role == ROLE_ADMIN;
}

int auth_require_admin(void) {
    if (g_session.role != ROLE_ADMIN) {
        print_error("Administrator permission is required for this operation.");
        return 0;
    }
    return 1;
}
