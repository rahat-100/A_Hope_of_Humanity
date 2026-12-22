#include "communications.h"
#include "database.h"
#include "auth.h"

int ticket_submit(int userID, const char *category) {
    Ticket *ticket;
    char subject[120];
    if (userID <= 0 || db_find_user(userID) == NULL) {
        print_error("A valid logged-in user is required.");
        return 0;
    }
    if (g_db.ticketsCount >= MAX_TICKETS) {
        print_error("Support ticket storage is full.");
        return 0;
    }
    clear_screen();
    print_heading("Submit Help & Support Ticket");
    read_text("  Subject: ", subject, sizeof(subject));
    ticket = &g_db.tickets[g_db.ticketsCount];
    memset(ticket, 0, sizeof(*ticket));
    ticket->id = next_id_from_records(g_db.tickets, sizeof(g_db.tickets[0]),
                                      g_db.ticketsCount);
    ticket->userID = userID;
    if (category != NULL && category[0] != '\0') {
        snprintf(ticket->subject, sizeof(ticket->subject), "[%.20s] %.90s",
                 category, subject);
    } else {
        copy_text(ticket->subject, sizeof(ticket->subject), subject);
    }
    read_text("  Describe the problem or request: ", ticket->description,
              sizeof(ticket->description));
    copy_text(ticket->status, sizeof(ticket->status), "Open");
    current_timestamp_text(ticket->createdAt, sizeof(ticket->createdAt));
    copy_text(ticket->updatedAt, sizeof(ticket->updatedAt), ticket->createdAt);
    g_db.ticketsCount++;
    if (!db_save_tickets()) {
        g_db.ticketsCount--;
        print_error("Support ticket could not be saved.");
        return 0;
    }
    print_success("Support ticket submitted.");
    printf("  Ticket ID: %d\n", ticket->id);
    {
        char message[300];
        snprintf(message, sizeof(message),
                 "Ticket #%d from user #%d: %s", ticket->id, userID,
                 ticket->subject);
        db_notify_admins("New support ticket", message);
    }
    log_activity(userID, "Support", "Submit ticket", "Support ticket submitted");
    return ticket->id;
}

void ticket_view_my(int userID) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("My Support Tickets");
    for (index = 0; index < g_db.ticketsCount; index++) {
        Ticket *ticket = &g_db.tickets[index];
        if (ticket->userID != userID) {
            continue;
        }
        printf("\n  Ticket #%d  [%s]  %s\n", ticket->id, ticket->status,
               ticket->subject);
        printf("  Created: %s  Updated: %s\n", ticket->createdAt,
               ticket->updatedAt);
        printf("  Request: %s\n", ticket->description);
        if (ticket->response[0] != '\0') {
            printf("  Admin response: %s\n", ticket->response);
        }
        found++;
    }
    if (!found) {
        print_info("You have no support tickets.");
    }
}

static void ticket_list_all(void) {
    int index;
    clear_screen();
    print_heading("All Support Tickets");
    printf("  %-4s %-18s %-12s %-22s %s\n",
           "ID", "User", "Status", "Created", "Subject");
    print_line();
    for (index = 0; index < g_db.ticketsCount; index++) {
        Ticket *ticket = &g_db.tickets[index];
        char user[120];
        db_user_name(ticket->userID, user, sizeof(user));
        printf("  %-4d %-18.18s %-12.12s %-22s %.45s\n",
               ticket->id, user, ticket->status, ticket->createdAt,
               ticket->subject);
    }
    if (g_db.ticketsCount == 0) {
        print_info("No support tickets found.");
    }
}

static void ticket_update(void) {
    clear_screen();
    int id = read_int("  Ticket ID: ", 1, INT_MAX);
    int index;
    Ticket *ticket = NULL;
    char status[20];
    char response[600];
    for (index = 0; index < g_db.ticketsCount; index++) {
        if (g_db.tickets[index].id == id) {
            ticket = &g_db.tickets[index];
            break;
        }
    }
    if (ticket == NULL) {
        print_error("Ticket not found.");
        return;
    }
    printf("  Subject: %s\n  Request: %s\n", ticket->subject,
           ticket->description);
    printf("  Status options: Open, In Progress, Resolved, Closed\n");
    read_text("  New status: ", status, sizeof(status));
    read_text("  Response to user: ", response, sizeof(response));
    copy_text(ticket->status, sizeof(ticket->status), status);
    copy_text(ticket->response, sizeof(ticket->response), response);
    current_timestamp_text(ticket->updatedAt, sizeof(ticket->updatedAt));
    if (db_save_tickets()) {
        char message[700];
        snprintf(message, sizeof(message),
                 "Your ticket #%d is now %s. Response: %s",
                 ticket->id, status, response);
        db_send_notification(ticket->userID, "Support ticket update", message);
        print_success("Ticket updated and user notified.");
        log_activity(g_session.userID, "Support", "Update ticket",
                     "Support ticket resolved or updated");
    } else {
        print_error("Ticket update could not be saved.");
    }
}

void ticket_admin_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Help & Support Ticketing (FR-05)");
        printf("  1. List all tickets\n");
        printf("  2. Update / resolve a ticket\n");
        printf("  3. View my tickets\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: ticket_list_all(); pause_screen(); break;
            case 2: ticket_update(); pause_screen(); break;
            case 3: ticket_view_my(g_session.userID); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void notification_view_menu(void) {
    int index;
    int count = 0;
    int unread = db_unread_notifications(g_session.userID);
    int choice;
    clear_screen();
    print_heading("Notification Hub (FR-12)");
    printf("  Unread notifications: %d\n\n", unread);
    for (index = 0; index < g_db.notificationsCount; index++) {
        Notification *notification = &g_db.notifications[index];
        if (notification->userID != g_session.userID) {
            continue;
        }
        printf("  %s  %s\n", notification->isRead ? "[read]  " : "[UNREAD]",
               notification->title);
        printf("      %s\n", notification->message);
        printf("      %s\n\n", notification->createdAt);
        count++;
    }
    if (count == 0) {
        print_info("You have no notifications.");
    }
    printf("  1. Mark all as read\n");
    printf("  0. Back\n");
    choice = read_menu_choice(0, 1);
    if (choice == 1) {
        for (index = 0; index < g_db.notificationsCount; index++) {
            if (g_db.notifications[index].userID == g_session.userID) {
                g_db.notifications[index].isRead = 1;
            }
        }
        if (db_save_notifications()) {
            print_success("All notifications marked as read.");
        } else {
            print_error("Notification status could not be saved.");
        }
    }
}

void notification_admin_menu(void) {
    int choice;
    if (!auth_require_admin()) {
        return;
    }
    do {
        clear_screen();
        print_heading("Notification & Reporting Hub - Admin (FR-12)");
        printf("  1. View my notifications\n");
        printf("  2. Send a system notification to a user\n");
        printf("  3. Send a notification to an entire role\n");
        printf("  4. View recent activity log\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 4);
        switch (choice) {
            case 1:
                notification_view_menu();
                pause_screen();
                break;
            case 2: {
                int userID = read_int("  Recipient user ID: ", 1, MAX_USERS);
                char title[120];
                char message[500];
                if (db_find_user(userID) == NULL) {
                    print_error("User not found.");
                } else {
                    read_text("  Title: ", title, sizeof(title));
                    read_text("  Message: ", message, sizeof(message));
                    db_send_notification(userID, title, message);
                    print_success("Notification sent.");
                }
                pause_screen();
                break;
            }
            case 3: {
                Role role = choose_role(1);
                char title[120];
                char message[500];
                read_text("  Title: ", title, sizeof(title));
                read_text("  Message: ", message, sizeof(message));
                db_notify_role(role, title, message);
                print_success("Role notification sent.");
                pause_screen();
                break;
            }
            case 4: {
                int index;
                int start = g_db.activitiesCount > 30 ?
                            g_db.activitiesCount - 30 : 0;
                clear_screen();
                print_heading("Recent Activity Log");
                for (index = start; index < g_db.activitiesCount; index++) {
                    ActivityLog *log = &g_db.activities[index];
                    printf("  %s  user #%d  [%s] %s - %s\n",
                           log->createdAt, log->userID, log->module,
                           log->action, log->details);
                }
                pause_screen();
                break;
            }
            default:
                break;
        }
    } while (choice != 0);
}

void support_menu_for_user(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Help & Support");
        printf("  1. Submit a support ticket\n");
        printf("  2. View my tickets\n");
        printf("  3. View notifications\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: ticket_submit(g_session.userID, NULL); pause_screen(); break;
            case 2: ticket_view_my(g_session.userID); pause_screen(); break;
            case 3: notification_view_menu(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}
