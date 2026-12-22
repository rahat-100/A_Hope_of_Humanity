#include "street_children.h"
#include "database.h"
#include "beneficiary.h"

static StreetChild *street_child_by_id(int id) {
    int index;
    for (index = 0; index < g_db.streetChildrenCount; index++) {
        if (g_db.streetChildren[index].id == id) {
            return &g_db.streetChildren[index];
        }
    }
    return NULL;
}

static void view_street_child(const StreetChild *child) {
    Beneficiary *beneficiary;
    if (child == NULL) {
        print_error("Street child record not found.");
        return;
    }
    beneficiary = db_find_beneficiary(child->beneficiaryID);
    printf("\n  Street Child ID: %d | Beneficiary ID: %d\n", child->id,
           child->beneficiaryID);
    if (beneficiary != NULL) {
        printf("  Name / age / gender: %s / %d / %s\n", beneficiary->name,
               beneficiary->age, beneficiary->gender);
    }
    printf("  Identified at: %s on %s\n", child->location,
           child->identifiedDate);
    printf("  Photo path: %s\n",
           child->photoPath[0] == '\0' ? "Not provided" : child->photoPath);
    printf("  Risk level: %s | Status: %s\n", child->riskLevel, child->status);
    printf("  Notes: %s\n", child->notes);
}

void street_children_register(void) {
    int beneficiaryID;
    StreetChild *child;
    beneficiaryID = beneficiary_create_record(0, "Street Child",
                                              g_session.userID);
    if (beneficiaryID == 0) {
        return;
    }
    if (g_db.streetChildrenCount >= MAX_STREET_CHILDREN) {
        print_error("Street child mapping storage is full.");
        return;
    }
    child = &g_db.streetChildren[g_db.streetChildrenCount];
    memset(child, 0, sizeof(*child));
    child->id = next_id_from_records(g_db.streetChildren,
                                     sizeof(g_db.streetChildren[0]),
                                     g_db.streetChildrenCount);
    child->beneficiaryID = beneficiaryID;
    clear_screen();
    print_heading("Street Child Identification & Mapping (FR-13)");
    read_text("  Identification location: ", child->location,
              sizeof(child->location));
    read_optional_text("  Photograph file path (optional): ", child->photoPath,
                       sizeof(child->photoPath));
    read_date("  Identification date (YYYY-MM-DD): ", child->identifiedDate,
              sizeof(child->identifiedDate));
    printf("  Risk options: Low, Medium, High, Critical\n");
    read_text("  Risk level: ", child->riskLevel, sizeof(child->riskLevel));
    read_text("  Identification notes: ", child->notes, sizeof(child->notes));
    copy_text(child->status, sizeof(child->status), "Identified");
    g_db.streetChildrenCount++;
    if (!db_save_street_children()) {
        g_db.streetChildrenCount--;
        print_error("Street child mapping could not be saved.");
        return;
    }
    print_success("Street child identification record created.");
    printf("  Street child record ID: %d\n", child->id);
    log_activity(g_session.userID, "Street Children", "Identify child",
                 "Street child mapped and recorded");
}

void street_children_list(void) {
    int index;
    clear_screen();
    print_heading("Street Children Identification Records");
    printf("  %-4s %-6s %-22s %-24s %-12s %s\n",
           "ID", "Benef", "Name", "Location", "Risk", "Status");
    print_line();
    for (index = 0; index < g_db.streetChildrenCount; index++) {
        StreetChild *child = &g_db.streetChildren[index];
        Beneficiary *beneficiary = db_find_beneficiary(child->beneficiaryID);
        printf("  %-4d %-6d %-22.22s %-24.24s %-12.12s %s\n",
               child->id, child->beneficiaryID,
               beneficiary != NULL ? beneficiary->name : "Unknown",
               child->location, child->riskLevel, child->status);
    }
    if (g_db.streetChildrenCount == 0) {
        print_info("No street child records found.");
    }
}

static void search_street_children(void) {
    char keyword[100];
    int index;
    int found = 0;
    read_text("  Search name/location/risk: ", keyword, sizeof(keyword));
    for (index = 0; index < g_db.streetChildrenCount; index++) {
        StreetChild *child = &g_db.streetChildren[index];
        Beneficiary *beneficiary = db_find_beneficiary(child->beneficiaryID);
        if ((beneficiary != NULL &&
             text_contains_ignore_case(beneficiary->name, keyword)) ||
            text_contains_ignore_case(child->location, keyword) ||
            text_contains_ignore_case(child->riskLevel, keyword)) {
            view_street_child(child);
            print_line();
            found++;
        }
    }
    if (!found) print_info("No matching street child record.");
}

static void update_street_child(void) {
    int id = read_int("  Street child record ID: ", 1, INT_MAX);
    StreetChild *child = street_child_by_id(id);
    char input[300];
    if (child == NULL) {
        print_error("Street child record not found.");
        return;
    }
    printf("  Leave blank to keep current values.\n");
    read_optional_text("  Location: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(child->location, sizeof(child->location), input);
    read_optional_text("  Photo path: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(child->photoPath, sizeof(child->photoPath), input);
    read_optional_text("  Risk level: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(child->riskLevel, sizeof(child->riskLevel), input);
    read_optional_text("  Notes: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(child->notes, sizeof(child->notes), input);
    read_optional_text("  Status (Identified/In Shelter/Reintegrated/Follow-up): ",
                       input, sizeof(input));
    if (input[0] != '\0') copy_text(child->status, sizeof(child->status), input);
    if (db_save_street_children()) {
        print_success("Identification record updated.");
        log_activity(g_session.userID, "Street Children", "Update record",
                     "Street child record updated");
    } else {
        print_error("Record update could not be saved.");
    }
}

static void addiction_assessment(void) {
    int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
    AddictionRecord *record;
    if (street_child_by_id(streetChildID) == NULL) {
        print_error("Street child record not found.");
        return;
    }
    if (g_db.addictionRecordsCount >= MAX_ADDICTION_RECORDS) {
        print_error("Addiction/recovery storage is full.");
        return;
    }
    record = &g_db.addictionRecords[g_db.addictionRecordsCount];
    memset(record, 0, sizeof(*record));
    record->id = next_id_from_records(g_db.addictionRecords,
                                      sizeof(g_db.addictionRecords[0]),
                                      g_db.addictionRecordsCount);
    record->streetChildID = streetChildID;
    clear_screen();
    print_heading("Addiction Assessment & Counseling (FR-14)");
    read_text("  Substance / addiction: ", record->substance,
              sizeof(record->substance));
    read_text("  Assessment: ", record->assessment, sizeof(record->assessment));
    read_text("  Counseling provided: ", record->counseling,
              sizeof(record->counseling));
    printf("  Progress options: Not Started, In Progress, Recovered, Relapsed\n");
    read_text("  Rehabilitation progress: ", record->progress,
              sizeof(record->progress));
    read_date("  Record date (YYYY-MM-DD): ", record->recordDate,
              sizeof(record->recordDate));
    g_db.addictionRecordsCount++;
    if (!db_save_addiction()) {
        g_db.addictionRecordsCount--;
        print_error("Addiction record could not be saved.");
        return;
    }
    print_success("Addiction assessment and counseling record saved.");
    log_activity(g_session.userID, "Street Children", "Addiction record",
                 "Recovery assessment recorded");
}

static void view_addiction_records(void) {
    int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
    int index;
    int found = 0;
    if (street_child_by_id(streetChildID) == NULL) {
        print_error("Street child record not found.");
        return;
    }
    clear_screen();
    print_heading("Addiction & Recovery History");
    for (index = 0; index < g_db.addictionRecordsCount; index++) {
        AddictionRecord *record = &g_db.addictionRecords[index];
        if (record->streetChildID != streetChildID) continue;
        printf("  %s | %s | Progress: %s\n", record->recordDate,
               record->substance, record->progress);
        printf("      Assessment: %s\n", record->assessment);
        printf("      Counseling: %s\n", record->counseling);
        found++;
    }
    if (!found) print_info("No addiction/recovery records for this child.");
}

static void shelter_admission(void) {
    int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
    ShelterRecord *shelter;
    StreetChild *child = street_child_by_id(streetChildID);
    if (child == NULL) {
        print_error("Street child record not found.");
        return;
    }
    if (g_db.sheltersCount >= MAX_SHELTERS) {
        print_error("Shelter storage is full.");
        return;
    }
    shelter = &g_db.shelters[g_db.sheltersCount];
    memset(shelter, 0, sizeof(*shelter));
    shelter->id = next_id_from_records(g_db.shelters,
                                       sizeof(g_db.shelters[0]),
                                       g_db.sheltersCount);
    shelter->streetChildID = streetChildID;
    clear_screen();
    print_heading("Shelter Admission & Reintegration (FR-15)");
    read_text("  Shelter name: ", shelter->shelterName,
              sizeof(shelter->shelterName));
    read_date("  Admission date (YYYY-MM-DD): ", shelter->admissionDate,
              sizeof(shelter->admissionDate));
    read_text("  Reintegration plan: ", shelter->plan, sizeof(shelter->plan));
    read_text("  Follow-up plan: ", shelter->followUp, sizeof(shelter->followUp));
    copy_text(shelter->status, sizeof(shelter->status), "In Shelter");
    current_timestamp_text(shelter->updatedAt, sizeof(shelter->updatedAt));
    g_db.sheltersCount++;
    if (!db_save_shelters()) {
        g_db.sheltersCount--;
        print_error("Shelter record could not be saved.");
        return;
    }
    copy_text(child->status, sizeof(child->status), "In Shelter");
    db_save_street_children();
    print_success("Shelter admission recorded.");
    log_activity(g_session.userID, "Street Children", "Shelter admission",
                 "Shelter admission and reintegration plan recorded");
}

static void update_shelter_plan(void) {
    int id = read_int("  Shelter record ID: ", 1, INT_MAX);
    int index;
    ShelterRecord *shelter = NULL;
    char input[400];
    for (index = 0; index < g_db.sheltersCount; index++) {
        if (g_db.shelters[index].id == id) {
            shelter = &g_db.shelters[index];
            break;
        }
    }
    if (shelter == NULL) {
        print_error("Shelter record not found.");
        return;
    }
    printf("  Leave blank to keep current values.\n");
    read_optional_text("  Reintegration plan: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(shelter->plan, sizeof(shelter->plan), input);
    read_optional_text("  Follow-up notes: ", input, sizeof(input));
    if (input[0] != '\0') copy_text(shelter->followUp, sizeof(shelter->followUp), input);
    read_optional_text("  Status (In Shelter/Reintegrated/Follow-up/Closed): ",
                       input, sizeof(input));
    if (input[0] != '\0') copy_text(shelter->status, sizeof(shelter->status), input);
    current_timestamp_text(shelter->updatedAt, sizeof(shelter->updatedAt));
    if (db_save_shelters()) {
        if (text_equals_ignore_case(shelter->status, "reintegrated")) {
            StreetChild *child = street_child_by_id(shelter->streetChildID);
            if (child != NULL) {
                copy_text(child->status, sizeof(child->status), "Reintegrated");
                db_save_street_children();
            }
        }
        print_success("Reintegration/follow-up record updated.");
        log_activity(g_session.userID, "Street Children", "Shelter follow-up",
                     "Reintegration plan updated");
    } else {
        print_error("Shelter update could not be saved.");
    }
}

static void view_shelter_records(void) {
    int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
    int index;
    int found = 0;
    for (index = 0; index < g_db.sheltersCount; index++) {
        ShelterRecord *shelter = &g_db.shelters[index];
        if (shelter->streetChildID != streetChildID) continue;
        printf("\n  Shelter #%d: %s | Admitted %s | %s\n", shelter->id,
               shelter->shelterName, shelter->admissionDate, shelter->status);
        printf("      Plan: %s\n", shelter->plan);
        printf("      Follow-up: %s\n", shelter->followUp);
        printf("      Updated: %s\n", shelter->updatedAt);
        found++;
    }
    if (!found) print_info("No shelter records for this child.");
}

static void report_protection_incident(void) {
    int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
    ProtectionIncident *incident;
    char message[500];
    if (street_child_by_id(streetChildID) == NULL) {
        print_error("Street child record not found.");
        return;
    }
    if (g_db.protectionIncidentsCount >= MAX_PROTECTION) {
        print_error("Child protection storage is full.");
        return;
    }
    incident = &g_db.protectionIncidents[g_db.protectionIncidentsCount];
    memset(incident, 0, sizeof(*incident));
    incident->id = next_id_from_records(g_db.protectionIncidents,
                                        sizeof(g_db.protectionIncidents[0]),
                                        g_db.protectionIncidentsCount);
    incident->streetChildID = streetChildID;
    clear_screen();
    print_heading("Child Protection Incident (FR-16)");
    read_text("  Incident description: ", incident->incident,
              sizeof(incident->incident));
    read_text("  Legal aid information: ", incident->legalAid,
              sizeof(incident->legalAid));
    printf("  Alert options: Low, Medium, High, Critical\n");
    read_text("  Safety alert level: ", incident->alertLevel,
              sizeof(incident->alertLevel));
    copy_text(incident->status, sizeof(incident->status), "Open");
    today_text(incident->reportedDate, sizeof(incident->reportedDate));
    current_timestamp_text(incident->updatedAt, sizeof(incident->updatedAt));
    g_db.protectionIncidentsCount++;
    if (!db_save_protection()) {
        g_db.protectionIncidentsCount--;
        print_error("Protection incident could not be saved.");
        return;
    }
    snprintf(message, sizeof(message),
             "Child protection incident #%d for street child record #%d. Alert: %s.",
             incident->id, streetChildID, incident->alertLevel);
    db_notify_admins("CHILD PROTECTION ALERT", message);
    db_notify_role(ROLE_NGO, "Child protection alert", message);
    print_success("Protection incident recorded and safety alerts sent.");
    log_activity(g_session.userID, "Street Children", "Protection incident",
                 "Child protection incident reported");
}

static void protection_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Child Protection Records (FR-16)");
        printf("  1. Report a new incident\n");
        printf("  2. View incidents for a street child\n");
        printf("  3. Update legal aid / status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1:
                report_protection_incident();
                pause_screen();
                break;
            case 2: {
                int streetChildID = read_int("  Street child record ID: ", 1, INT_MAX);
                int index;
                int found = 0;
                clear_screen();
                print_heading("Protection Incident History");
                for (index = 0; index < g_db.protectionIncidentsCount; index++) {
                    ProtectionIncident *incident = &g_db.protectionIncidents[index];
                    if (incident->streetChildID != streetChildID) continue;
                    printf("  #%d %s [%s] %s\n", incident->id,
                           incident->reportedDate, incident->alertLevel,
                           incident->status);
                    printf("      %s\n", incident->incident);
                    printf("      Legal aid: %s\n", incident->legalAid);
                    found++;
                }
                if (!found) print_info("No incidents found.");
                pause_screen();
                break;
            }
            case 3: {
                int id = read_int("  Incident ID: ", 1, INT_MAX);
                int index;
                ProtectionIncident *incident = NULL;
                char input[300];
                for (index = 0; index < g_db.protectionIncidentsCount; index++) {
                    if (g_db.protectionIncidents[index].id == id) {
                        incident = &g_db.protectionIncidents[index];
                        break;
                    }
                }
                if (incident == NULL) {
                    print_error("Incident not found.");
                } else {
                    read_text("  Legal aid update: ", input, sizeof(input));
                    copy_text(incident->legalAid, sizeof(incident->legalAid), input);
                    read_text("  Status (Open/Under Review/Legal Action/Closed): ",
                              input, sizeof(input));
                    copy_text(incident->status, sizeof(incident->status), input);
                    current_timestamp_text(incident->updatedAt,
                                           sizeof(incident->updatedAt));
                    if (db_save_protection()) {
                        print_success("Protection incident updated.");
                        log_activity(g_session.userID, "Street Children",
                                     "Update protection", "Legal aid/status updated");
                    } else {
                        print_error("Update could not be saved.");
                    }
                }
                pause_screen();
                break;
            }
            default:
                break;
        }
    } while (choice != 0);
}

void street_child_beneficiary_view(void) {
    int beneficiaryID = beneficiary_find_by_user(g_session.userID);
    StreetChild *child = NULL;
    int index;
    int found = 0;

    if (beneficiaryID == 0) {
        print_error("No beneficiary profile is linked to this account.");
        return;
    }
    for (index = 0; index < g_db.streetChildrenCount; index++) {
        if (g_db.streetChildren[index].beneficiaryID == beneficiaryID) {
            child = &g_db.streetChildren[index];
            break;
        }
    }
    if (child == NULL) {
        print_info("This account does not have a street child care profile.");
        return;
    }

    clear_screen();
    print_heading("My Street Child Care Profile");
    view_street_child(child);

    printf("\n  Addiction assessment & recovery records:\n");
    for (index = 0; index < g_db.addictionRecordsCount; index++) {
        AddictionRecord *record = &g_db.addictionRecords[index];
        if (record->streetChildID == child->id) {
            printf("  %s | %s | %s\n", record->recordDate, record->substance,
                   record->progress);
            printf("      Assessment: %s\n", record->assessment);
            printf("      Counseling: %s\n", record->counseling);
            found++;
        }
    }
    if (!found) print_info("No addiction/recovery records.");

    printf("\n  Shelter records:\n");
    found = 0;
    for (index = 0; index < g_db.sheltersCount; index++) {
        ShelterRecord *shelter = &g_db.shelters[index];
        if (shelter->streetChildID == child->id) {
            printf("  #%d %s | Admitted %s | %s\n", shelter->id,
                   shelter->shelterName, shelter->admissionDate, shelter->status);
            printf("      Plan: %s\n", shelter->plan);
            printf("      Follow-up: %s\n", shelter->followUp);
            found++;
        }
    }
    if (!found) print_info("No shelter records.");

    printf("\n  Child protection incidents:\n");
    found = 0;
    for (index = 0; index < g_db.protectionIncidentsCount; index++) {
        ProtectionIncident *incident = &g_db.protectionIncidents[index];
        if (incident->streetChildID == child->id) {
            printf("  #%d %s [%s] %s\n", incident->id, incident->reportedDate,
                   incident->alertLevel, incident->status);
            printf("      %s\n", incident->incident);
            printf("      Legal aid: %s\n", incident->legalAid);
            found++;
        }
    }
    if (!found) print_info("No protection incidents.");
}

void street_children_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Street Children Care - Pothoshishu (FR-13 to FR-16)");
        printf("  1. Identify / register a street child\n");
        printf("  2. List street child records\n");
        printf("  3. Search street child records\n");
        printf("  4. Update identification record\n");
        printf("  5. Addiction assessment / counseling\n");
        printf("  6. View addiction & recovery history\n");
        printf("  7. Shelter admission\n");
        printf("  8. Update reintegration / follow-up\n");
        printf("  9. View shelter records for a child\n");
        printf(" 10. Child protection reporting\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 10);
        switch (choice) {
            case 1: street_children_register(); pause_screen(); break;
            case 2: street_children_list(); pause_screen(); break;
            case 3: search_street_children(); pause_screen(); break;
            case 4: update_street_child(); pause_screen(); break;
            case 5: addiction_assessment(); pause_screen(); break;
            case 6: view_addiction_records(); pause_screen(); break;
            case 7: shelter_admission(); pause_screen(); break;
            case 8: update_shelter_plan(); pause_screen(); break;
            case 9: view_shelter_records(); pause_screen(); break;
            case 10: protection_menu(); break;
            default: break;
        }
    } while (choice != 0);
}
