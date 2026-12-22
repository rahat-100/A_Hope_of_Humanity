#include "emergency.h"
#include "database.h"

static Emergency *emergency_by_id(int id) {
    int index;
    for (index = 0; index < g_db.emergenciesCount; index++) {
        if (g_db.emergencies[index].id == id) {
            return &g_db.emergencies[index];
        }
    }
    return NULL;
}

int emergency_create_alert(const char *quickType) {
    Emergency *emergency;
    char type[60];
    char location[150];
    char description[400];
    char severity[20];
    char message[500];

    if (g_db.emergenciesCount >= MAX_EMERGENCIES) {
        print_error("Emergency storage is full.");
        return 0;
    }
    if (quickType != NULL && quickType[0] != '\0') {
        copy_text(type, sizeof(type), quickType);
        clear_screen();
        print_heading("Emergency SOS Alert");
        read_text("  Emergency location: ", location, sizeof(location));
        read_text("  What is happening? ", description, sizeof(description));
        copy_text(severity, sizeof(severity), "Critical");
    } else {
        clear_screen();
        print_heading("Create Emergency Alert");
        read_text("  Emergency type: ", type, sizeof(type));
        read_text("  Location: ", location, sizeof(location));
        read_text("  Description: ", description, sizeof(description));
        printf("  Severity options: Low, Medium, High, Critical\n");
        read_text("  Severity: ", severity, sizeof(severity));
    }

    emergency = &g_db.emergencies[g_db.emergenciesCount];
    memset(emergency, 0, sizeof(*emergency));
    emergency->id = next_id_from_records(g_db.emergencies,
                                         sizeof(g_db.emergencies[0]),
                                         g_db.emergenciesCount);
    emergency->reportedBy = g_session.userID;
    copy_text(emergency->type, sizeof(emergency->type), type);
    copy_text(emergency->location, sizeof(emergency->location), location);
    copy_text(emergency->description, sizeof(emergency->description), description);
    copy_text(emergency->severity, sizeof(emergency->severity), severity);
    copy_text(emergency->status, sizeof(emergency->status), "Open");
    current_timestamp_text(emergency->createdAt, sizeof(emergency->createdAt));
    copy_text(emergency->updatedAt, sizeof(emergency->updatedAt),
              emergency->createdAt);
    g_db.emergenciesCount++;
    if (!db_save_emergencies()) {
        g_db.emergenciesCount--;
        print_error("Emergency alert could not be saved.");
        return 0;
    }
    snprintf(message, sizeof(message),
             "[%s] %s at %s. Reported by user #%d. Alert #%d.",
             severity, type, location, g_session.userID, emergency->id);
    db_notify_admins("EMERGENCY ALERT", message);
    db_notify_role(ROLE_NGO, "Emergency alert for partner NGOs", message);
    print_success("Emergency alert created and administrators/NGOs notified.");
    printf("  Emergency ID: %d\n", emergency->id);
    log_activity(g_session.userID, "Emergency", "Create alert",
                 "Emergency alert raised");
    return emergency->id;
}

void emergency_list_all(void) {
    int index;
    clear_screen();
    print_heading("Emergency History");
    printf("  %-4s %-15s %-13s %-10s %-22s %-32s %s\n",
           "ID", "Type", "Severity", "Status", "Location", "Reported by", "Time");
    print_line();
    for (index = 0; index < g_db.emergenciesCount; index++) {
        Emergency *emergency = &g_db.emergencies[index];
        char reporter[120];
        db_user_name(emergency->reportedBy, reporter, sizeof(reporter));
        printf("  %-4d %-15.15s %-13.13s %-10.10s %-22.22s %-32.32s %s\n",
               emergency->id, emergency->type, emergency->severity,
               emergency->status, emergency->location, reporter,
               emergency->createdAt);
    }
    if (g_db.emergenciesCount == 0) {
        print_info("No emergency alerts recorded.");
    }
}

static void view_my_reports(void) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("My Emergency Reports");
    for (index = 0; index < g_db.emergenciesCount; index++) {
        Emergency *emergency = &g_db.emergencies[index];
        if (emergency->reportedBy != g_session.userID) {
            continue;
        }
        printf("  #%d [%s] %s - %s (%s)\n", emergency->id,
               emergency->severity, emergency->type, emergency->location,
               emergency->status);
        printf("      %s | %s\n", emergency->createdAt,
               emergency->description);
        found++;
    }
    if (!found) {
        print_info("You have not reported an emergency.");
    }
}

static void update_emergency(void) {
    int id = read_int("  Emergency ID: ", 1, INT_MAX);
    Emergency *emergency = emergency_by_id(id);
    char status[30];
    char note[300];
    if (emergency == NULL) {
        print_error("Emergency record not found.");
        return;
    }
    clear_screen();
    printf("  Current status: %s\n", emergency->status);
    printf("  Status options: Open, Responding, Resolved, Closed\n");
    read_text("  New status: ", status, sizeof(status));
    read_optional_text("  Add response note (optional): ", note, sizeof(note));
    copy_text(emergency->status, sizeof(emergency->status), status);
    if (note[0] != '\0') {
        char combined[700];
        snprintf(combined, sizeof(combined), "%.250s | Response: %.120s",
                 emergency->description, note);
        copy_text(emergency->description, sizeof(emergency->description),
                  combined);
    }
    current_timestamp_text(emergency->updatedAt, sizeof(emergency->updatedAt));
    if (db_save_emergencies()) {
        char message[350];
        snprintf(message, sizeof(message),
                 "Your emergency alert #%d is now: %s.", emergency->id, status);
        db_send_notification(emergency->reportedBy, "Emergency status", message);
        print_success("Emergency status updated.");
        log_activity(g_session.userID, "Emergency", "Update alert",
                     "Emergency status updated");
    } else {
        print_error("Emergency update could not be saved.");
    }
}

void emergency_self_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Emergency & SOS (FR-11)");
        printf("  1. Send Emergency SOS\n");
        printf("  2. Report an emergency\n");
        printf("  3. View my emergency reports\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1:
                emergency_create_alert("Emergency SOS");
                pause_screen();
                break;
            case 2:
                emergency_create_alert(NULL);
                pause_screen();
                break;
            case 3:
                view_my_reports();
                pause_screen();
                break;
            default:
                break;
        }
    } while (choice != 0);
}

void emergency_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Emergency Alert Management (FR-11)");
        printf("  1. View all emergency alerts\n");
        printf("  2. Update alert status / response\n");
        printf("  3. Create emergency alert\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: emergency_list_all(); pause_screen(); break;
            case 2: update_emergency(); pause_screen(); break;
            case 3: emergency_create_alert(NULL); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}
