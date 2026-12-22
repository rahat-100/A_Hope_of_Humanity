#include "volunteer.h"
#include "database.h"
#include "auth.h"

static Volunteer *volunteer_by_id(int volunteerID) {
    int index;
    for (index = 0; index < g_db.volunteersCount; index++) {
        if (g_db.volunteers[index].id == volunteerID) {
            return &g_db.volunteers[index];
        }
    }
    return NULL;
}

static Task *task_by_id(int taskID) {
    int index;
    for (index = 0; index < g_db.tasksCount; index++) {
        if (g_db.tasks[index].id == taskID) {
            return &g_db.tasks[index];
        }
    }
    return NULL;
}

static void volunteer_view(const Volunteer *volunteer) {
    char user[140];
    char ngo[120];
    if (volunteer == NULL) {
        print_error("Volunteer not found.");
        return;
    }
    db_user_name(volunteer->userID, user, sizeof(user));
    if (volunteer->ngoID > 0) db_ngo_name(volunteer->ngoID, ngo, sizeof(ngo));
    else copy_text(ngo, sizeof(ngo), "Independent");
    printf("\n  Volunteer ID: %d\n", volunteer->id);
    printf("  User: %s\n", user);
    printf("  NGO: %s\n", ngo);
    printf("  Skills: %s\n", volunteer->skills);
    printf("  Availability: %s\n", volunteer->availability);
    printf("  Status: %s\n", volunteer->status);
    printf("  Joined: %s\n", volunteer->joinedDate);
}

void volunteer_list_all(void) {
    int index;
    clear_screen();
    print_heading("Volunteer Network");
    printf("  %-4s %-22s %-22s %-12s %s\n",
           "ID", "Volunteer", "NGO", "Status", "Skills");
    print_line();
    for (index = 0; index < g_db.volunteersCount; index++) {
        Volunteer *volunteer = &g_db.volunteers[index];
        char user[120];
        char ngo[120];
        db_user_name(volunteer->userID, user, sizeof(user));
        if (volunteer->ngoID > 0) {
            db_ngo_name(volunteer->ngoID, ngo, sizeof(ngo));
        } else {
            copy_text(ngo, sizeof(ngo), "Independent");
        }
        printf("  %-4d %-22.22s %-22.22s %-12.12s %.25s\n",
               volunteer->id, user, ngo, volunteer->status, volunteer->skills);
    }
    if (g_db.volunteersCount == 0) {
        print_info("No volunteers registered.");
    }
}

int volunteer_create_for_user(int userID, int actorUserID) {
    User *user = db_find_user(userID);
    Volunteer *volunteer;
    if (user == NULL || user->role != ROLE_VOLUNTEER || !user->active) {
        print_error("User must be an active account with the Volunteer role.");
        return 0;
    }
    if (db_find_volunteer_by_user(userID) != NULL) {
        print_error("This user already has a volunteer profile.");
        return 0;
    }
    if (g_db.volunteersCount >= MAX_VOLUNTEERS) {
        print_error("Volunteer storage is full.");
        return 0;
    }
    volunteer = &g_db.volunteers[g_db.volunteersCount];
    memset(volunteer, 0, sizeof(*volunteer));
    volunteer->id = next_id_from_records(g_db.volunteers,
                                         sizeof(g_db.volunteers[0]),
                                         g_db.volunteersCount);
    volunteer->userID = userID;
    read_text("  Skills: ", volunteer->skills, sizeof(volunteer->skills));
    read_text("  Availability: ", volunteer->availability,
              sizeof(volunteer->availability));
    copy_text(volunteer->status, sizeof(volunteer->status), "Active");
    today_text(volunteer->joinedDate, sizeof(volunteer->joinedDate));
    g_db.volunteersCount++;
    if (!db_save_volunteers()) {
        g_db.volunteersCount--;
        print_error("Volunteer profile could not be saved.");
        return 0;
    }
    print_success("Volunteer registered.");
    log_activity(actorUserID, "Volunteer", "Register volunteer",
                 "Volunteer profile created");
    return volunteer->id;
}

int campaign_create(int ngoID, int actorUserID) {
    Campaign *campaign;
    if (ngoID > 0 && db_find_ngo(ngoID) == NULL) {
        print_error("NGO not found.");
        return 0;
    }
    if (g_db.campaignsCount >= MAX_CAMPAIGNS) {
        print_error("Campaign storage is full.");
        return 0;
    }
    campaign = &g_db.campaigns[g_db.campaignsCount];
    memset(campaign, 0, sizeof(*campaign));
    campaign->id = next_id_from_records(g_db.campaigns,
                                        sizeof(g_db.campaigns[0]),
                                        g_db.campaignsCount);
    campaign->ngoID = ngoID;
    read_text("  Campaign name: ", campaign->name, sizeof(campaign->name));
    read_text("  Description: ", campaign->description,
              sizeof(campaign->description));
    campaign->targetAmount = read_double("  Target amount (BDT): ",
                                         1.0, 1000000000.0);
    read_date("  Start date (YYYY-MM-DD): ", campaign->startDate,
              sizeof(campaign->startDate));
    do {
        read_date("  End date (YYYY-MM-DD): ", campaign->endDate,
                  sizeof(campaign->endDate));
        if (strcmp(campaign->endDate, campaign->startDate) < 0) {
            print_error("End date cannot be before the start date.");
        } else {
            break;
        }
    } while (1);
    copy_text(campaign->status, sizeof(campaign->status), "Active");
    g_db.campaignsCount++;
    if (!db_save_campaigns()) {
        g_db.campaignsCount--;
        print_error("Campaign could not be saved.");
        return 0;
    }
    print_success("Campaign created.");
    log_activity(actorUserID, "Campaign", "Create campaign",
                 "Fundraising campaign created");
    return campaign->id;
}

void campaign_public_list(void) {
    int index;
    clear_screen();
    print_heading("Fundraising Campaigns");
    printf("  %-4s %-28s %-20s %12s %12s %-11s %s\n",
           "ID", "Campaign", "NGO", "Target", "Raised", "End date", "Status");
    print_line();
    for (index = 0; index < g_db.campaignsCount; index++) {
        Campaign *campaign = &g_db.campaigns[index];
        char ngo[120];
        if (campaign->ngoID > 0) db_ngo_name(campaign->ngoID, ngo, sizeof(ngo));
        else copy_text(ngo, sizeof(ngo), "Central platform");
        printf("  %-4d %-28.28s %-20.20s %12.2f %12.2f %-11s %s\n",
               campaign->id, campaign->name, ngo, campaign->targetAmount,
               campaign->raisedAmount, campaign->endDate, campaign->status);
    }
    if (g_db.campaignsCount == 0) {
        print_info("No campaigns available.");
    }
}

static void campaign_update_status(int campaignID, int ngoID) {
    Campaign *campaign = db_find_campaign(campaignID);
    char status[30];
    if (campaign == NULL) {
        print_error("Campaign not found.");
        return;
    }
    if (ngoID > 0 && campaign->ngoID != ngoID) {
        print_error("You can only update your own NGO's campaign.");
        return;
    }
    printf("  Status options: Active, Funded, Completed, Cancelled\n");
    read_text("  New status: ", status, sizeof(status));
    copy_text(campaign->status, sizeof(campaign->status), status);
    if (db_save_campaigns()) {
        print_success("Campaign status updated.");
        log_activity(g_session.userID, "Campaign", "Update campaign",
                     "Campaign status updated");
    } else {
        print_error("Campaign update could not be saved.");
    }
}

static void assign_task(int ngoID) {
    int campaignID;
    int volunteerID;
    Campaign *campaign;
    Volunteer *volunteer;
    Task *task;

    campaignID = read_int("  Campaign ID: ", 1, INT_MAX);
    campaign = db_find_campaign(campaignID);
    if (campaign == NULL) {
        print_error("Campaign not found.");
        return;
    }
    if (ngoID > 0 && campaign->ngoID != ngoID) {
        print_error("You can only assign tasks to your NGO's campaigns.");
        return;
    }
    volunteerID = read_int("  Volunteer ID: ", 1, INT_MAX);
    volunteer = volunteer_by_id(volunteerID);
    if (volunteer == NULL || !text_equals_ignore_case(volunteer->status, "active")) {
        print_error("Active volunteer not found.");
        return;
    }
    if (ngoID > 0 && volunteer->ngoID != 0 && volunteer->ngoID != ngoID) {
        print_error("This volunteer belongs to another NGO.");
        return;
    }
    if (g_db.tasksCount >= MAX_TASKS) {
        print_error("Task storage is full.");
        return;
    }
    task = &g_db.tasks[g_db.tasksCount];
    memset(task, 0, sizeof(*task));
    task->id = next_id_from_records(g_db.tasks, sizeof(g_db.tasks[0]),
                                    g_db.tasksCount);
    task->campaignID = campaignID;
    task->volunteerID = volunteerID;
    read_text("  Task description: ", task->description,
              sizeof(task->description));
    read_date("  Due date (YYYY-MM-DD): ", task->dueDate, sizeof(task->dueDate));
    copy_text(task->status, sizeof(task->status), "Assigned");
    current_timestamp_text(task->updatedAt, sizeof(task->updatedAt));
    g_db.tasksCount++;
    if (!db_save_tasks()) {
        g_db.tasksCount--;
        print_error("Task could not be saved.");
        return;
    }
    {
        char message[350];
        snprintf(message, sizeof(message),
                 "New field task #%d: %s (due %s).",
                 task->id, task->description, task->dueDate);
        db_send_notification(volunteer->userID, "New volunteer task", message);
    }
    print_success("Task assigned and volunteer notified.");
    log_activity(g_session.userID, "Volunteer", "Assign task",
                 "Field task assigned");
}

static void list_tasks(int volunteerID, int ngoID) {
    int index;
    int found = 0;
    print_heading("Volunteer Tasks");
    printf("  %-4s %-12s %-22s %-12s %-11s %s\n",
           "ID", "Campaign", "Volunteer", "Status", "Due", "Description");
    print_line();
    for (index = 0; index < g_db.tasksCount; index++) {
        Task *task = &g_db.tasks[index];
        Volunteer *volunteer = volunteer_by_id(task->volunteerID);
        Campaign *campaign = db_find_campaign(task->campaignID);
        char volunteerName[120];
        char campaignName[120];
        if (volunteerID > 0 && task->volunteerID != volunteerID) {
            continue;
        }
        if (ngoID > 0 && (campaign == NULL || campaign->ngoID != ngoID)) {
            continue;
        }
        if (volunteer != NULL) db_user_name(volunteer->userID, volunteerName, sizeof(volunteerName));
        else copy_text(volunteerName, sizeof(volunteerName), "Unknown");
        if (campaign != NULL) copy_text(campaignName, sizeof(campaignName), campaign->name);
        else copy_text(campaignName, sizeof(campaignName), "No campaign");
        printf("  %-4d %-12.12s %-22.22s %-12.12s %-11s %.35s\n",
               task->id, campaignName, volunteerName, task->status,
               task->dueDate, task->description);
        found++;
    }
    if (!found) {
        print_info("No matching tasks.");
    }
}

static void update_task_status(int volunteerUserID, Role actorRole) {
    int taskID = read_int("  Task ID: ", 1, INT_MAX);
    Task *task = task_by_id(taskID);
    Volunteer *volunteer;
    Campaign *campaign;
    char status[30];
    if (task == NULL) {
        print_error("Task not found.");
        return;
    }
    volunteer = volunteer_by_id(task->volunteerID);
    campaign = db_find_campaign(task->campaignID);
    if (actorRole == ROLE_VOLUNTEER &&
        (volunteer == NULL || volunteer->userID != volunteerUserID)) {
        print_error("You can only update your own assigned tasks.");
        return;
    }
    if (actorRole == ROLE_NGO) {
        int ngoID = db_find_ngo_by_leader(volunteerUserID);
        if (campaign == NULL || campaign->ngoID != ngoID) {
            print_error("You can only update tasks for your NGO's campaigns.");
            return;
        }
    }
    printf("  Status options: Assigned, In Progress, Completed, Cancelled\n");
    read_text("  New status: ", status, sizeof(status));
    copy_text(task->status, sizeof(task->status), status);
    current_timestamp_text(task->updatedAt, sizeof(task->updatedAt));
    if (db_save_tasks()) {
        print_success("Task status updated.");
        log_activity(volunteerUserID, "Volunteer", "Update task",
                     "Volunteer task status changed");
    } else {
        print_error("Task update could not be saved.");
    }
}

void volunteer_view_my_tasks(void) {
    Volunteer *volunteer = db_find_volunteer_by_user(g_session.userID);
    if (volunteer == NULL) {
        print_error("No volunteer profile is linked to this account.");
        return;
    }
    list_tasks(volunteer->id, 0);
}

void task_volunteer_menu(void) {
    int choice;
    Volunteer *volunteer = db_find_volunteer_by_user(g_session.userID);
    if (volunteer == NULL) {
        print_error("No volunteer profile is linked to this account.");
        return;
    }
    do {
        clear_screen();
        print_heading("My Volunteer Tasks (FR-07)");
        printf("  1. View assigned tasks\n");
        printf("  2. Update task status\n");
        printf("  3. View campaigns\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: list_tasks(volunteer->id, 0); pause_screen(); break;
            case 2: update_task_status(g_session.userID, ROLE_VOLUNTEER); pause_screen(); break;
            case 3: campaign_public_list(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void campaign_ngo_menu(int ngoID) {
    int choice;
    do {
        clear_screen();
        print_heading("NGO Campaigns & Field Tasks (FR-07)");
        printf("  1. Create campaign\n");
        printf("  2. View all campaigns\n");
        printf("  3. Update my campaign status\n");
        printf("  4. Assign a task to a volunteer\n");
        printf("  5. View tasks for my campaigns\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1: campaign_create(ngoID, g_session.userID); pause_screen(); break;
            case 2: campaign_public_list(); pause_screen(); break;
            case 3: {
                int id = read_int("  Campaign ID: ", 1, INT_MAX);
                campaign_update_status(id, ngoID);
                pause_screen();
                break;
            }
            case 4: assign_task(ngoID); pause_screen(); break;
            case 5: list_tasks(0, ngoID); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void volunteer_ngo_menu(int ngoID) {
    int choice;
    do {
        clear_screen();
        print_heading("NGO Volunteer Management (FR-04 / FR-07)");
        printf("  1. View volunteers linked to my NGO\n");
        printf("  2. Link an existing volunteer to my NGO\n");
        printf("  3. Campaigns and field tasks\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: {
                int index;
                int found = 0;
                for (index = 0; index < g_db.volunteersCount; index++) {
                    if (g_db.volunteers[index].ngoID == ngoID) {
                        volunteer_view(&g_db.volunteers[index]);
                        found++;
                    }
                }
                if (!found) print_info("No volunteers are linked to your NGO yet.");
                pause_screen();
                break;
            }
            case 2: {
                int volunteerID = read_int("  Volunteer ID: ", 1, INT_MAX);
                Volunteer *volunteer = volunteer_by_id(volunteerID);
                if (volunteer == NULL) {
                    print_error("Volunteer not found.");
                } else if (volunteer->ngoID != 0 && volunteer->ngoID != ngoID) {
                    print_error("Volunteer already belongs to another NGO.");
                } else {
                    volunteer->ngoID = ngoID;
                    if (db_save_volunteers()) {
                        print_success("Volunteer linked to your NGO.");
                        log_activity(g_session.userID, "NGO", "Link volunteer",
                                     "Volunteer joined NGO network");
                    } else {
                        print_error("Link could not be saved.");
                    }
                }
                pause_screen();
                break;
            }
            case 3: campaign_ngo_menu(ngoID); break;
            default: break;
        }
    } while (choice != 0);
}

void volunteer_self_menu(void) {
    Volunteer *volunteer = db_find_volunteer_by_user(g_session.userID);
    int choice;
    if (volunteer == NULL) {
        print_error("No volunteer profile is linked to this account.");
        return;
    }
    do {
        clear_screen();
        print_heading("Volunteer Services");
        printf("  1. View my volunteer profile\n");
        printf("  2. Update availability/skills\n");
        printf("  3. Tasks and campaigns\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: volunteer_view(volunteer); pause_screen(); break;
            case 2:
                read_text("  Skills: ", volunteer->skills, sizeof(volunteer->skills));
                read_text("  Availability: ", volunteer->availability,
                          sizeof(volunteer->availability));
                if (db_save_volunteers()) print_success("Profile updated.");
                else print_error("Profile update could not be saved.");
                pause_screen();
                break;
            case 3: task_volunteer_menu(); break;
            default: break;
        }
    } while (choice != 0);
}

void volunteer_admin_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Manage Volunteers, Campaigns & Tasks (FR-07)");
        printf("  1. Register volunteer profile for a Volunteer user\n");
        printf("  2. List volunteers\n");
        printf("  3. Create campaign\n");
        printf("  4. View campaigns\n");
        printf("  5. Assign task\n");
        printf("  6. View all tasks\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 6);
        switch (choice) {
            case 1: {
                int userID = read_int("  Volunteer user ID: ", 1, MAX_USERS);
                volunteer_create_for_user(userID, g_session.userID);
                pause_screen();
                break;
            }
            case 2: volunteer_list_all(); pause_screen(); break;
            case 3: campaign_create(0, g_session.userID); pause_screen(); break;
            case 4: campaign_public_list(); pause_screen(); break;
            case 5: assign_task(0); pause_screen(); break;
            case 6: list_tasks(0, 0); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}
