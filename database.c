#include "database.h"

static int g_storageWarnings = 0;

Database g_db;

/* ---------- Generic binary table storage ---------- */

static int load_table(const char *path, void *records, size_t recordSize,
                      int maximum, int *count, const char *tableName) {
    FILE *file;
    long fileSize;
    long recordCount;
    int loaded;
    size_t readCount;

    *count = 0;
    file = fopen(path, "rb");
    if (file == NULL) {
        /* A missing file is expected on the first run. */
        return 1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        print_error("Could not inspect data file.");
        fclose(file);
        g_storageWarnings++;
        return 0;
    }
    fileSize = ftell(file);
    if (fileSize < 0) {
        fclose(file);
        g_storageWarnings++;
        return 0;
    }
    rewind(file);
    recordCount = fileSize / (long)recordSize;
    if (recordCount > maximum) {
        printf("  [WARNING] %s contains more records than the supported limit. "
               "Only the first %d are loaded.\n", tableName, maximum);
        recordCount = maximum;
        g_storageWarnings++;
    }
    if (fileSize % (long)recordSize != 0) {
        printf("  [WARNING] %s has an incomplete final record; it was ignored.\n",
               tableName);
        g_storageWarnings++;
    }
    loaded = (int)recordCount;
    readCount = fread(records, recordSize, (size_t)loaded, file);
    if ((int)readCount != loaded || ferror(file)) {
        printf("  [WARNING] %s could not be fully read. %d valid records loaded.\n",
               tableName, (int)readCount);
        loaded = (int)readCount;
        *count = loaded;
        fclose(file);
        g_storageWarnings++;
        return 0;
    }
    fclose(file);
    *count = loaded;
    return 1;
}

static int save_table(const char *path, const void *records, size_t recordSize,
                      int count) {
    char temporaryPath[MAX_PATH_TEXT];
    char backupPath[MAX_PATH_TEXT];
    FILE *file;
    FILE *exists;
    size_t written;

    if (count < 0) {
        print_error("Refusing to save a negative record count.");
        return 0;
    }
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", path);
    snprintf(backupPath, sizeof(backupPath), "%s.bak", path);

    file = fopen(temporaryPath, "wb");
    if (file == NULL) {
        print_error("Could not create a temporary data file.");
        return 0;
    }
    written = fwrite(records, recordSize, (size_t)count, file);
    if (written != (size_t)count || fflush(file) != 0) {
        print_error("Could not write all records to disk.");
        fclose(file);
        remove(temporaryPath);
        return 0;
    }
    if (fclose(file) != 0) {
        print_error("Could not finish writing the data file.");
        remove(temporaryPath);
        return 0;
    }

    /* Keep one previous good version while replacing the active file. */
    exists = fopen(path, "rb");
    if (exists != NULL) {
        fclose(exists);
        remove(backupPath);
        if (rename(path, backupPath) != 0) {
            print_error("Could not prepare the existing data file for replacement.");
            remove(temporaryPath);
            return 0;
        }
    }
    if (rename(temporaryPath, path) != 0) {
        print_error("Could not activate the new data file.");
        remove(temporaryPath);
        if (exists != NULL) {
            rename(backupPath, path);
        }
        return 0;
    }
    remove(backupPath);
    return 1;
}

/* Load macro: array field names and count fields follow the same stem. */
#define LOAD_TABLE(field, maximum, path) \
    load_table(path, g_db.field, sizeof(g_db.field[0]), maximum, \
               &g_db.field##Count, #field)

#define SAVE_TABLE(functionName, field, path) \
    int functionName(void) { \
        return save_table(path, g_db.field, sizeof(g_db.field[0]), \
                          g_db.field##Count); \
    }

SAVE_TABLE(db_save_users, users, "data/users.dat")
SAVE_TABLE(db_save_beneficiaries, beneficiaries, "data/beneficiaries.dat")
SAVE_TABLE(db_save_ngos, ngos, "data/ngos.dat")
SAVE_TABLE(db_save_volunteers, volunteers, "data/volunteers.dat")
SAVE_TABLE(db_save_campaigns, campaigns, "data/campaigns.dat")
SAVE_TABLE(db_save_tasks, tasks, "data/tasks.dat")
SAVE_TABLE(db_save_collaborations, collaborations, "data/collaborations.dat")
SAVE_TABLE(db_save_tickets, tickets, "data/tickets.dat")
SAVE_TABLE(db_save_donations, donations, "data/donations.dat")
SAVE_TABLE(db_save_health_profiles, healthProfiles, "data/health_profiles.dat")
SAVE_TABLE(db_save_medical_visits, medicalVisits, "data/medical_visits.dat")
SAVE_TABLE(db_save_families, families, "data/families.dat")
SAVE_TABLE(db_save_home_visits, homeVisits, "data/home_visits.dat")
SAVE_TABLE(db_save_education, educationRecords, "data/education.dat")
SAVE_TABLE(db_save_emergencies, emergencies, "data/emergencies.dat")
SAVE_TABLE(db_save_notifications, notifications, "data/notifications.dat")
SAVE_TABLE(db_save_activities, activities, "data/activities.dat")
SAVE_TABLE(db_save_street_children, streetChildren, "data/street_children.dat")
SAVE_TABLE(db_save_addiction, addictionRecords, "data/addiction.dat")
SAVE_TABLE(db_save_shelters, shelters, "data/shelters.dat")
SAVE_TABLE(db_save_protection, protectionIncidents, "data/protection.dat")
SAVE_TABLE(db_save_elderly, elderlyProfiles, "data/elderly.dat")
SAVE_TABLE(db_save_care_fees, careFees, "data/care_fees.dat")
SAVE_TABLE(db_save_family_visits, familyVisits, "data/family_visits.dat")
SAVE_TABLE(db_save_care_summaries, careSummaries, "data/care_summaries.dat")
SAVE_TABLE(db_save_food_shortages, foodShortages, "data/food_shortages.dat")
SAVE_TABLE(db_save_area_demands, areaDemands, "data/area_demand.dat")
SAVE_TABLE(db_save_inventory, inventory, "data/food_inventory.dat")
SAVE_TABLE(db_save_stock_moves, stockMoves, "data/stock_moves.dat")
SAVE_TABLE(db_save_distributions, distributions, "data/distributions.dat")
SAVE_TABLE(db_save_food_matches, foodMatches, "data/food_matches.dat")
SAVE_TABLE(db_save_sponsorships, sponsorships, "data/sponsorships.dat")
SAVE_TABLE(db_save_financial_aid, financialAid, "data/financial_aid.dat")
SAVE_TABLE(db_save_personal_needs, personalNeeds, "data/personal_needs.dat")

void db_load_all(void) {
    if (!ensure_data_directories()) {
        print_warning("Could not create the data directory. Saving may fail.");
    }
    LOAD_TABLE(users, MAX_USERS, "data/users.dat");
    LOAD_TABLE(beneficiaries, MAX_BENEFICIARIES, "data/beneficiaries.dat");
    LOAD_TABLE(ngos, MAX_NGOS, "data/ngos.dat");
    LOAD_TABLE(volunteers, MAX_VOLUNTEERS, "data/volunteers.dat");
    LOAD_TABLE(campaigns, MAX_CAMPAIGNS, "data/campaigns.dat");
    LOAD_TABLE(tasks, MAX_TASKS, "data/tasks.dat");
    LOAD_TABLE(collaborations, MAX_COLLABORATIONS, "data/collaborations.dat");
    LOAD_TABLE(tickets, MAX_TICKETS, "data/tickets.dat");
    LOAD_TABLE(donations, MAX_DONATIONS, "data/donations.dat");
    LOAD_TABLE(healthProfiles, MAX_HEALTH_PROFILES, "data/health_profiles.dat");
    LOAD_TABLE(medicalVisits, MAX_MEDICAL_VISITS, "data/medical_visits.dat");
    LOAD_TABLE(families, MAX_FAMILIES, "data/families.dat");
    LOAD_TABLE(homeVisits, MAX_HOME_VISITS, "data/home_visits.dat");
    LOAD_TABLE(educationRecords, MAX_EDUCATION, "data/education.dat");
    LOAD_TABLE(emergencies, MAX_EMERGENCIES, "data/emergencies.dat");
    LOAD_TABLE(notifications, MAX_NOTIFICATIONS, "data/notifications.dat");
    LOAD_TABLE(activities, MAX_ACTIVITIES, "data/activities.dat");
    LOAD_TABLE(streetChildren, MAX_STREET_CHILDREN, "data/street_children.dat");
    LOAD_TABLE(addictionRecords, MAX_ADDICTION_RECORDS, "data/addiction.dat");
    LOAD_TABLE(shelters, MAX_SHELTERS, "data/shelters.dat");
    LOAD_TABLE(protectionIncidents, MAX_PROTECTION, "data/protection.dat");
    LOAD_TABLE(elderlyProfiles, MAX_ELDERLY, "data/elderly.dat");
    LOAD_TABLE(careFees, MAX_CARE_FEES, "data/care_fees.dat");
    LOAD_TABLE(familyVisits, MAX_FAMILY_VISITS, "data/family_visits.dat");
    LOAD_TABLE(careSummaries, MAX_CARE_SUMMARIES, "data/care_summaries.dat");
    LOAD_TABLE(foodShortages, MAX_SHORTAGES, "data/food_shortages.dat");
    LOAD_TABLE(areaDemands, MAX_AREA_DEMANDS, "data/area_demand.dat");
    LOAD_TABLE(inventory, MAX_INVENTORY, "data/food_inventory.dat");
    LOAD_TABLE(stockMoves, MAX_STOCK_MOVES, "data/stock_moves.dat");
    LOAD_TABLE(distributions, MAX_DISTRIBUTIONS, "data/distributions.dat");
    LOAD_TABLE(foodMatches, MAX_FOOD_MATCHES, "data/food_matches.dat");
    LOAD_TABLE(sponsorships, MAX_SPONSORSHIPS, "data/sponsorships.dat");
    LOAD_TABLE(financialAid, MAX_FINANCIAL_AID, "data/financial_aid.dat");
    LOAD_TABLE(personalNeeds, MAX_PERSONAL_NEEDS, "data/personal_needs.dat");
}

void db_save_all(void) {
    db_save_users();
    db_save_beneficiaries();
    db_save_ngos();
    db_save_volunteers();
    db_save_campaigns();
    db_save_tasks();
    db_save_collaborations();
    db_save_tickets();
    db_save_donations();
    db_save_health_profiles();
    db_save_medical_visits();
    db_save_families();
    db_save_home_visits();
    db_save_education();
    db_save_emergencies();
    db_save_notifications();
    db_save_activities();
    db_save_street_children();
    db_save_addiction();
    db_save_shelters();
    db_save_protection();
    db_save_elderly();
    db_save_care_fees();
    db_save_family_visits();
    db_save_care_summaries();
    db_save_food_shortages();
    db_save_area_demands();
    db_save_inventory();
    db_save_stock_moves();
    db_save_distributions();
    db_save_food_matches();
    db_save_sponsorships();
    db_save_financial_aid();
    db_save_personal_needs();
}

/* Adds one seeded demo user at *nextId (1-based) and advances it. */
static void add_demo_user(int *nextId, const char *username, const char *password,
                          int role, const char *fullName, const char *phone,
                          const char *email, const char *address) {
    User *user = &g_db.users[*nextId - 1];
    char salt[17];
    char hash[17];

    memset(user, 0, sizeof(*user));
    user->id = (*nextId)++;
    make_salt(salt, sizeof(salt));
    hash_password(username, salt, password, hash, sizeof(hash));
    copy_text(user->username, sizeof(user->username), username);
    copy_text(user->salt, sizeof(user->salt), salt);
    copy_text(user->passwordHash, sizeof(user->passwordHash), hash);
    user->role = role;
    copy_text(user->fullName, sizeof(user->fullName), fullName);
    copy_text(user->phone, sizeof(user->phone), phone);
    copy_text(user->email, sizeof(user->email), email);
    copy_text(user->address, sizeof(user->address), address);
    user->active = 1;
    today_text(user->createdAt, sizeof(user->createdAt));
}

void db_create_default_admin_if_needed(void) {
    int id = 1;

    if (g_db.usersCount > 0) {
        return;
    }

    /* Admin */
    add_demo_user(&id, "admin", "admin123", ROLE_ADMIN,
                  "System Administrator", "01700000001",
                  "admin@hopeofhumanity.local", "Head Office, Dhaka");

    /* NGO */
    add_demo_user(&id, "ngo_dhaka", "ngo123", ROLE_NGO,
                  "Rahman Foundation", "01700000002",
                  "ngo.dhaka@hopeofhumanity.org", "Gulshan, Dhaka");
    add_demo_user(&id, "ngo_chittagong", "ngo123", ROLE_NGO,
                  "Chittagong Care", "01700000003",
                  "ngo.ctg@hopeofhumanity.org", "Agrabad, Chittagong");

    /* Donor */
    add_demo_user(&id, "donor_rahman", "donor123", ROLE_DONOR,
                  "Karim Hassan", "01700000004",
                  "karim.hassan@email.com", "Dhanmondi, Dhaka");
    add_demo_user(&id, "donor_corp", "donor123", ROLE_DONOR,
                  "Corp Donor Ltd", "01700000005",
                  "corp@donor.com", "Motijheel, Dhaka");

    /* Volunteer */
    add_demo_user(&id, "volunteer_kamal", "vol123", ROLE_VOLUNTEER,
                  "Kamal Uddin", "01700000006",
                  "kamal.vol@email.com", "Mirpur, Dhaka");
    add_demo_user(&id, "volunteer_salma", "vol123", ROLE_VOLUNTEER,
                  "Salma Akter", "01700000007",
                  "salma.vol@email.com", "Banani, Dhaka");
    add_demo_user(&id, "volunteer_rafi", "vol123", ROLE_VOLUNTEER,
                  "Rafi Ahmed", "01700000008",
                  "rafi.vol@email.com", "Uttara, Dhaka");

    /* Guardian */
    add_demo_user(&id, "guardian_farida", "guard123", ROLE_GUARDIAN,
                  "Farida Begum", "01700000009",
                  "farida.guard@email.com", "Mirpur, Dhaka");
    add_demo_user(&id, "guardian_karim", "guard123", ROLE_GUARDIAN,
                  "Karim Uddin", "01700000010",
                  "karim.guard@email.com", "Dhanmondi, Dhaka");
    add_demo_user(&id, "guardian_amina", "guard123", ROLE_GUARDIAN,
                  "Amina Khatun", "01700000011",
                  "amina.guard@email.com", "Gulshan, Dhaka");

    /* Beneficiary - Elderly */
    add_demo_user(&id, "elderly_rahima", "ben123", ROLE_BENEFICIARY,
                  "Rahima Begum", "01700000012",
                  "rahima@beneficiary.com", "Mirpur, Dhaka");
    add_demo_user(&id, "elderly_hamid", "ben123", ROLE_BENEFICIARY,
                  "Abdul Hamid", "01700000013",
                  "hamid@beneficiary.com", "Gulshan, Dhaka");

    /* Beneficiary - Orphan */
    add_demo_user(&id, "orphan_arif", "ben123", ROLE_BENEFICIARY,
                  "Arif Hossain", "01700000014",
                  "arif@beneficiary.com", "Uttara, Dhaka");

    /* Beneficiary - Street Child */
    add_demo_user(&id, "street_rajib", "ben123", ROLE_BENEFICIARY,
                  "Rajib", "01700000015",
                  "rajib@beneficiary.com", "Sadarghat, Dhaka");
    add_demo_user(&id, "street_moni", "ben123", ROLE_BENEFICIARY,
                  "Moni", "01700000016",
                  "moni@beneficiary.com", "Kamalapur, Dhaka");
    add_demo_user(&id, "street_sagar", "ben123", ROLE_BENEFICIARY,
                  "Sagar", "01700000017",
                  "sagar@beneficiary.com", "New Market, Dhaka");

    /* Beneficiary - Generic */
    add_demo_user(&id, "beneficiary_generic", "ben123", ROLE_BENEFICIARY,
                  "Ayesha", "01700000018",
                  "ayesha@beneficiary.com", "Dhanmondi, Dhaka");

    /* Hunger staff (NGO with hunger access) */
    add_demo_user(&id, "hunger_staff", "hunger123", ROLE_NGO,
                  "Hunger Program Staff", "01700000019",
                  "hunger@hopeofhumanity.org", "Head Office, Dhaka");

    g_db.usersCount = id - 1;
    db_save_users();

    /* Linked demo profiles */
    /* NGO 1 */
    g_db.ngosCount = 2;
    memset(&g_db.ngos[0], 0, sizeof(g_db.ngos[0]));
    g_db.ngos[0].id = 1;
    copy_text(g_db.ngos[0].name, sizeof(g_db.ngos[0].name), "Rahman Foundation");
    g_db.ngos[0].leaderUserID = 2;
    copy_text(g_db.ngos[0].contact, sizeof(g_db.ngos[0].contact), "01700000002");
    copy_text(g_db.ngos[0].address, sizeof(g_db.ngos[0].address), "Gulshan, Dhaka");
    copy_text(g_db.ngos[0].focusArea, sizeof(g_db.ngos[0].focusArea), "Education & Health");
    copy_text(g_db.ngos[0].status, sizeof(g_db.ngos[0].status), "Active");
    today_text(g_db.ngos[0].createdAt, sizeof(g_db.ngos[0].createdAt));

    memset(&g_db.ngos[1], 0, sizeof(g_db.ngos[1]));
    g_db.ngos[1].id = 2;
    copy_text(g_db.ngos[1].name, sizeof(g_db.ngos[1].name), "Chittagong Care");
    g_db.ngos[1].leaderUserID = 3;
    copy_text(g_db.ngos[1].contact, sizeof(g_db.ngos[1].contact), "01700000003");
    copy_text(g_db.ngos[1].address, sizeof(g_db.ngos[1].address), "Agrabad, Chittagong");
    copy_text(g_db.ngos[1].focusArea, sizeof(g_db.ngos[1].focusArea), "Child Welfare");
    copy_text(g_db.ngos[1].status, sizeof(g_db.ngos[1].status), "Active");
    today_text(g_db.ngos[1].createdAt, sizeof(g_db.ngos[1].createdAt));
    db_save_ngos();

    /* Volunteer */
    g_db.volunteersCount = 3;
    for (int i = 0; i < 3; i++) {
        memset(&g_db.volunteers[i], 0, sizeof(g_db.volunteers[i]));
        g_db.volunteers[i].id = i + 1;
        g_db.volunteers[i].userID = 6 + i;
        g_db.volunteers[i].ngoID = 1;
        copy_text(g_db.volunteers[i].skills, sizeof(g_db.volunteers[i].skills), "Teaching, First Aid");
        copy_text(g_db.volunteers[i].availability, sizeof(g_db.volunteers[i].availability), "Weekends");
        copy_text(g_db.volunteers[i].status, sizeof(g_db.volunteers[i].status), "Active");
        today_text(g_db.volunteers[i].joinedDate, sizeof(g_db.volunteers[i].joinedDate));
    }
    db_save_volunteers();

    /* Beneficiaries - 7 total (2 elderly, 1 orphan, 3 street child, 1 generic) */
    g_db.beneficiariesCount = 7;
    /* BEN-001: Rahima Begum (Elderly) */
    memset(&g_db.beneficiaries[0], 0, sizeof(g_db.beneficiaries[0]));
    g_db.beneficiaries[0].id = 1;
    g_db.beneficiaries[0].userID = 12;
    g_db.beneficiaries[0].age = 78;
    copy_text(g_db.beneficiaries[0].gender, sizeof(g_db.beneficiaries[0].gender), "Female");
    copy_text(g_db.beneficiaries[0].name, sizeof(g_db.beneficiaries[0].name), "Rahima Begum");
    copy_text(g_db.beneficiaries[0].type, sizeof(g_db.beneficiaries[0].type), "Elderly");
    g_db.beneficiaries[0].guardianUserID = 9;
    copy_text(g_db.beneficiaries[0].location, sizeof(g_db.beneficiaries[0].location), "Mirpur, Dhaka");
    copy_text(g_db.beneficiaries[0].needs, sizeof(g_db.beneficiaries[0].needs), "Health care, Medication");
    copy_text(g_db.beneficiaries[0].status, sizeof(g_db.beneficiaries[0].status), "Active");
    today_text(g_db.beneficiaries[0].createdAt, sizeof(g_db.beneficiaries[0].createdAt));

    /* BEN-002: Abdul Hamid (Elderly) */
    memset(&g_db.beneficiaries[1], 0, sizeof(g_db.beneficiaries[1]));
    g_db.beneficiaries[1].id = 2;
    g_db.beneficiaries[1].userID = 13;
    g_db.beneficiaries[1].age = 82;
    copy_text(g_db.beneficiaries[1].gender, sizeof(g_db.beneficiaries[1].gender), "Male");
    copy_text(g_db.beneficiaries[1].name, sizeof(g_db.beneficiaries[1].name), "Abdul Hamid");
    copy_text(g_db.beneficiaries[1].type, sizeof(g_db.beneficiaries[1].type), "Elderly");
    g_db.beneficiaries[1].guardianUserID = 11;
    copy_text(g_db.beneficiaries[1].location, sizeof(g_db.beneficiaries[1].location), "Gulshan, Dhaka");
    copy_text(g_db.beneficiaries[1].needs, sizeof(g_db.beneficiaries[1].needs), "Memory care, Cardiac");
    copy_text(g_db.beneficiaries[1].status, sizeof(g_db.beneficiaries[1].status), "Active");
    today_text(g_db.beneficiaries[1].createdAt, sizeof(g_db.beneficiaries[1].createdAt));

    /* BEN-003: Arif (Orphan) */
    memset(&g_db.beneficiaries[2], 0, sizeof(g_db.beneficiaries[2]));
    g_db.beneficiaries[2].id = 3;
    g_db.beneficiaries[2].userID = 14;
    g_db.beneficiaries[2].age = 10;
    copy_text(g_db.beneficiaries[2].gender, sizeof(g_db.beneficiaries[2].gender), "Male");
    copy_text(g_db.beneficiaries[2].name, sizeof(g_db.beneficiaries[2].name), "Arif Hossain");
    copy_text(g_db.beneficiaries[2].type, sizeof(g_db.beneficiaries[2].type), "Orphan");
    g_db.beneficiaries[2].guardianUserID = 10;
    copy_text(g_db.beneficiaries[2].location, sizeof(g_db.beneficiaries[2].location), "Uttara, Dhaka");
    copy_text(g_db.beneficiaries[2].needs, sizeof(g_db.beneficiaries[2].needs), "Education, Nutrition");
    copy_text(g_db.beneficiaries[2].status, sizeof(g_db.beneficiaries[2].status), "Active");
    today_text(g_db.beneficiaries[2].createdAt, sizeof(g_db.beneficiaries[2].createdAt));

    /* BEN-004: Rajib (Street Child) */
    memset(&g_db.beneficiaries[3], 0, sizeof(g_db.beneficiaries[3]));
    g_db.beneficiaries[3].id = 4;
    g_db.beneficiaries[3].userID = 15;
    g_db.beneficiaries[3].age = 14;
    copy_text(g_db.beneficiaries[3].gender, sizeof(g_db.beneficiaries[3].gender), "Male");
    copy_text(g_db.beneficiaries[3].name, sizeof(g_db.beneficiaries[3].name), "Rajib");
    copy_text(g_db.beneficiaries[3].type, sizeof(g_db.beneficiaries[3].type), "Street Child");
    copy_text(g_db.beneficiaries[3].location, sizeof(g_db.beneficiaries[3].location), "Sadarghat, Dhaka");
    copy_text(g_db.beneficiaries[3].needs, sizeof(g_db.beneficiaries[3].needs), "Shelter, Education");
    copy_text(g_db.beneficiaries[3].status, sizeof(g_db.beneficiaries[3].status), "Active");
    today_text(g_db.beneficiaries[3].createdAt, sizeof(g_db.beneficiaries[3].createdAt));

    /* BEN-005: Moni (Street Child) */
    memset(&g_db.beneficiaries[4], 0, sizeof(g_db.beneficiaries[4]));
    g_db.beneficiaries[4].id = 5;
    g_db.beneficiaries[4].userID = 16;
    g_db.beneficiaries[4].age = 12;
    copy_text(g_db.beneficiaries[4].gender, sizeof(g_db.beneficiaries[4].gender), "Female");
    copy_text(g_db.beneficiaries[4].name, sizeof(g_db.beneficiaries[4].name), "Moni");
    copy_text(g_db.beneficiaries[4].type, sizeof(g_db.beneficiaries[4].type), "Street Child");
    copy_text(g_db.beneficiaries[4].location, sizeof(g_db.beneficiaries[4].location), "Kamalapur, Dhaka");
    copy_text(g_db.beneficiaries[4].needs, sizeof(g_db.beneficiaries[4].needs), "Counseling, Education");
    copy_text(g_db.beneficiaries[4].status, sizeof(g_db.beneficiaries[4].status), "Active");
    today_text(g_db.beneficiaries[4].createdAt, sizeof(g_db.beneficiaries[4].createdAt));

    /* BEN-006: Sagar (Street Child) */
    memset(&g_db.beneficiaries[5], 0, sizeof(g_db.beneficiaries[5]));
    g_db.beneficiaries[5].id = 6;
    g_db.beneficiaries[5].userID = 17;
    g_db.beneficiaries[5].age = 16;
    copy_text(g_db.beneficiaries[5].gender, sizeof(g_db.beneficiaries[5].gender), "Male");
    copy_text(g_db.beneficiaries[5].name, sizeof(g_db.beneficiaries[5].name), "Sagar");
    copy_text(g_db.beneficiaries[5].type, sizeof(g_db.beneficiaries[5].type), "Street Child");
    copy_text(g_db.beneficiaries[5].location, sizeof(g_db.beneficiaries[5].location), "New Market, Dhaka");
    copy_text(g_db.beneficiaries[5].needs, sizeof(g_db.beneficiaries[5].needs), "Rehabilitation, Education");
    copy_text(g_db.beneficiaries[5].status, sizeof(g_db.beneficiaries[5].status), "Active");
    today_text(g_db.beneficiaries[5].createdAt, sizeof(g_db.beneficiaries[5].createdAt));

    /* BEN-007: Ayesha (Generic) */
    memset(&g_db.beneficiaries[6], 0, sizeof(g_db.beneficiaries[6]));
    g_db.beneficiaries[6].id = 7;
    g_db.beneficiaries[6].userID = 18;
    g_db.beneficiaries[6].age = 35;
    copy_text(g_db.beneficiaries[6].gender, sizeof(g_db.beneficiaries[6].gender), "Female");
    copy_text(g_db.beneficiaries[6].name, sizeof(g_db.beneficiaries[6].name), "Ayesha");
    copy_text(g_db.beneficiaries[6].type, sizeof(g_db.beneficiaries[6].type), "Generic");
    copy_text(g_db.beneficiaries[6].location, sizeof(g_db.beneficiaries[6].location), "Dhanmondi, Dhaka");
    copy_text(g_db.beneficiaries[6].needs, sizeof(g_db.beneficiaries[6].needs), "Food assistance, Vocational training");
    copy_text(g_db.beneficiaries[6].status, sizeof(g_db.beneficiaries[6].status), "Active");
    today_text(g_db.beneficiaries[6].createdAt, sizeof(g_db.beneficiaries[6].createdAt));
    db_save_beneficiaries();

    /* Street children profiles */
    g_db.streetChildrenCount = 3;
    /* Rajib */
    memset(&g_db.streetChildren[0], 0, sizeof(g_db.streetChildren[0]));
    g_db.streetChildren[0].id = 1;
    g_db.streetChildren[0].beneficiaryID = 4;
    copy_text(g_db.streetChildren[0].location, sizeof(g_db.streetChildren[0].location), "Sadarghat, Dhaka");
    copy_text(g_db.streetChildren[0].riskLevel, sizeof(g_db.streetChildren[0].riskLevel), "High");
    copy_text(g_db.streetChildren[0].notes, sizeof(g_db.streetChildren[0].notes), "Found near river port");
    copy_text(g_db.streetChildren[0].status, sizeof(g_db.streetChildren[0].status), "Active");
    today_text(g_db.streetChildren[0].identifiedDate, sizeof(g_db.streetChildren[0].identifiedDate));

    /* Moni */
    memset(&g_db.streetChildren[1], 0, sizeof(g_db.streetChildren[1]));
    g_db.streetChildren[1].id = 2;
    g_db.streetChildren[1].beneficiaryID = 5;
    copy_text(g_db.streetChildren[1].location, sizeof(g_db.streetChildren[1].location), "Kamalapur Station, Dhaka");
    copy_text(g_db.streetChildren[1].riskLevel, sizeof(g_db.streetChildren[1].riskLevel), "Medium");
    copy_text(g_db.streetChildren[1].notes, sizeof(g_db.streetChildren[1].notes), "Glue sniffing - under counseling");
    copy_text(g_db.streetChildren[1].status, sizeof(g_db.streetChildren[1].status), "Active");
    today_text(g_db.streetChildren[1].identifiedDate, sizeof(g_db.streetChildren[1].identifiedDate));

    /* Sagar */
    memset(&g_db.streetChildren[2], 0, sizeof(g_db.streetChildren[2]));
    g_db.streetChildren[2].id = 3;
    g_db.streetChildren[2].beneficiaryID = 6;
    copy_text(g_db.streetChildren[2].location, sizeof(g_db.streetChildren[2].location), "New Market, Dhaka");
    copy_text(g_db.streetChildren[2].riskLevel, sizeof(g_db.streetChildren[2].riskLevel), "High");
    copy_text(g_db.streetChildren[2].notes, sizeof(g_db.streetChildren[2].notes), "Drug abuse - recovery in progress");
    copy_text(g_db.streetChildren[2].status, sizeof(g_db.streetChildren[2].status), "Active");
    today_text(g_db.streetChildren[2].identifiedDate, sizeof(g_db.streetChildren[2].identifiedDate));
    db_save_street_children();

    /* Addiction records */
    g_db.addictionRecordsCount = 2;
    memset(&g_db.addictionRecords[0], 0, sizeof(g_db.addictionRecords[0]));
    g_db.addictionRecords[0].id = 1;
    g_db.addictionRecords[0].streetChildID = 2;
    copy_text(g_db.addictionRecords[0].substance, sizeof(g_db.addictionRecords[0].substance), "Glue sniffing");
    copy_text(g_db.addictionRecords[0].assessment, sizeof(g_db.addictionRecords[0].assessment), "Moderate dependency");
    copy_text(g_db.addictionRecords[0].counseling, sizeof(g_db.addictionRecords[0].counseling), "Weekly counseling sessions");
    copy_text(g_db.addictionRecords[0].progress, sizeof(g_db.addictionRecords[0].progress), "Improving - 2 months clean");
    today_text(g_db.addictionRecords[0].recordDate, sizeof(g_db.addictionRecords[0].recordDate));

    memset(&g_db.addictionRecords[1], 0, sizeof(g_db.addictionRecords[1]));
    g_db.addictionRecords[1].id = 2;
    g_db.addictionRecords[1].streetChildID = 3;
    copy_text(g_db.addictionRecords[1].substance, sizeof(g_db.addictionRecords[1].substance), "Drug abuse");
    copy_text(g_db.addictionRecords[1].assessment, sizeof(g_db.addictionRecords[1].assessment), "Severe dependency");
    copy_text(g_db.addictionRecords[1].counseling, sizeof(g_db.addictionRecords[1].counseling), "Intensive rehab program");
    copy_text(g_db.addictionRecords[1].progress, sizeof(g_db.addictionRecords[1].progress), "In recovery - 1 month");
    today_text(g_db.addictionRecords[1].recordDate, sizeof(g_db.addictionRecords[1].recordDate));
    db_save_addiction();

    /* Elderly profiles */
    g_db.elderlyProfilesCount = 2;
    memset(&g_db.elderlyProfiles[0], 0, sizeof(g_db.elderlyProfiles[0]));
    g_db.elderlyProfiles[0].id = 1;
    g_db.elderlyProfiles[0].beneficiaryID = 1;
    copy_text(g_db.elderlyProfiles[0].roomNo, sizeof(g_db.elderlyProfiles[0].roomNo), "Room 101");
    g_db.elderlyProfiles[0].monthlyFee = 5000.0;
    copy_text(g_db.elderlyProfiles[0].careNotes, sizeof(g_db.elderlyProfiles[0].careNotes), "Diabetes, Hypertension, Arthritis - Metformin 500mg, Amlodipine 5mg - Daily check-up, Weekly doctor visit");
    today_text(g_db.elderlyProfiles[0].updatedAt, sizeof(g_db.elderlyProfiles[0].updatedAt));

    memset(&g_db.elderlyProfiles[1], 0, sizeof(g_db.elderlyProfiles[1]));
    g_db.elderlyProfiles[1].id = 2;
    g_db.elderlyProfiles[1].beneficiaryID = 2;
    copy_text(g_db.elderlyProfiles[1].roomNo, sizeof(g_db.elderlyProfiles[1].roomNo), "Room 102");
    g_db.elderlyProfiles[1].monthlyFee = 5500.0;
    copy_text(g_db.elderlyProfiles[1].careNotes, sizeof(g_db.elderlyProfiles[1].careNotes), "Heart disease, Dementia (early) - Aspirin 75mg, Donepezil 5mg - 24/7 monitoring, Monthly cardiologist");
    today_text(g_db.elderlyProfiles[1].updatedAt, sizeof(g_db.elderlyProfiles[1].updatedAt));
    db_save_elderly();

    printf("\n  Demo users created (from user manual/demo_users.txt):\n");
    printf("  admin / admin123            (Admin)\n");
    printf("  ngo_dhaka / ngo123          (NGO - Dhaka)\n");
    printf("  ngo_chittagong / ngo123     (NGO - Chittagong)\n");
    printf("  donor_rahman / donor123     (Donor)\n");
    printf("  donor_corp / donor123       (Donor - Corporate)\n");
    printf("  volunteer_kamal / vol123    (Volunteer)\n");
    printf("  volunteer_salma / vol123    (Volunteer)\n");
    printf("  volunteer_rafi / vol123     (Volunteer)\n");
    printf("  guardian_farida / guard123  (Guardian)\n");
    printf("  guardian_karim / guard123   (Guardian)\n");
    printf("  guardian_amina / guard123   (Guardian)\n");
    printf("  elderly_rahima / ben123     (Beneficiary - Elderly)\n");
    printf("  elderly_hamid / ben123      (Beneficiary - Elderly)\n");
    printf("  orphan_arif / ben123        (Beneficiary - Orphan)\n");
    printf("  street_rajib / ben123       (Beneficiary - Street Child)\n");
    printf("  street_moni / ben123        (Beneficiary - Street Child)\n");
    printf("  street_sagar / ben123       (Beneficiary - Street Child)\n");
    printf("  beneficiary_generic / ben123 (Beneficiary - Generic)\n");
    printf("  hunger_staff / hunger123    (NGO - Hunger Program)\n");
    printf("  Linked demo profiles created for all roles.\n");
    printf("  Please change passwords after first login.\n");
}

void db_show_storage_warnings(void) {
    if (g_storageWarnings > 0) {
        printf("  %d data-file warning(s) occurred. Valid records were preserved.\n",
               g_storageWarnings);
    }
}

/* ---------- Lookups ---------- */

User *db_find_user(int userID) {
    int index;
    for (index = 0; index < g_db.usersCount; index++) {
        if (g_db.users[index].id == userID) {
            return &g_db.users[index];
        }
    }
    return NULL;
}

User *db_find_username(const char *username) {
    int index;
    for (index = 0; index < g_db.usersCount; index++) {
        if (text_equals_ignore_case(g_db.users[index].username, username)) {
            return &g_db.users[index];
        }
    }
    return NULL;
}

int db_username_exists(const char *username, int exceptUserID) {
    User *user = db_find_username(username);
    return user != NULL && user->id != exceptUserID;
}

Beneficiary *db_find_beneficiary(int beneficiaryID) {
    int index;
    for (index = 0; index < g_db.beneficiariesCount; index++) {
        if (g_db.beneficiaries[index].id == beneficiaryID) {
            return &g_db.beneficiaries[index];
        }
    }
    return NULL;
}

NGO *db_find_ngo(int ngoID) {
    int index;
    for (index = 0; index < g_db.ngosCount; index++) {
        if (g_db.ngos[index].id == ngoID) {
            return &g_db.ngos[index];
        }
    }
    return NULL;
}

Volunteer *db_find_volunteer_by_user(int userID) {
    int index;
    for (index = 0; index < g_db.volunteersCount; index++) {
        if (g_db.volunteers[index].userID == userID) {
            return &g_db.volunteers[index];
        }
    }
    return NULL;
}

Campaign *db_find_campaign(int campaignID) {
    int index;
    for (index = 0; index < g_db.campaignsCount; index++) {
        if (g_db.campaigns[index].id == campaignID) {
            return &g_db.campaigns[index];
        }
    }
    return NULL;
}

int db_find_ngo_by_leader(int userID) {
    int index;
    for (index = 0; index < g_db.ngosCount; index++) {
        if (g_db.ngos[index].leaderUserID == userID) {
            return g_db.ngos[index].id;
        }
    }
    return 0;
}

int db_is_guardian_of(int guardianUserID, int beneficiaryID) {
    Beneficiary *beneficiary;
    int index;
    if (guardianUserID <= 0) {
        return 0;
    }
    beneficiary = db_find_beneficiary(beneficiaryID);
    if (beneficiary != NULL && beneficiary->guardianUserID == guardianUserID) {
        return 1;
    }
    for (index = 0; index < g_db.familiesCount; index++) {
        if (g_db.families[index].beneficiaryID == beneficiaryID &&
            g_db.families[index].guardianUserID == guardianUserID) {
            return 1;
        }
    }
    return 0;
}

int db_is_active_orphan(int beneficiaryID) {
    Beneficiary *orphan = db_find_beneficiary(beneficiaryID);
    return orphan != NULL &&
           text_contains_ignore_case(orphan->type, "orphan") &&
           !text_equals_ignore_case(orphan->status, "inactive");
}

int db_active_sponsorship_for_orphan(int orphanID) {
    int index;
    for (index = 0; index < g_db.sponsorshipsCount; index++) {
        if (g_db.sponsorships[index].orphanID == orphanID &&
            text_equals_ignore_case(g_db.sponsorships[index].status, "active")) {
            return g_db.sponsorships[index].id;
        }
    }
    return 0;
}

void db_user_name(int userID, char *output, size_t size) {
    User *user = db_find_user(userID);
    if (user == NULL) {
        snprintf(output, size, "User #%d (not found)", userID);
    } else {
        snprintf(output, size, "%s (%s)", user->fullName, user->username);
    }
}

void db_beneficiary_name(int beneficiaryID, char *output, size_t size) {
    Beneficiary *beneficiary = db_find_beneficiary(beneficiaryID);
    if (beneficiary == NULL) {
        snprintf(output, size, "Beneficiary #%d (not found)", beneficiaryID);
    } else {
        snprintf(output, size, "%s (#%d, %s)", beneficiary->name,
                 beneficiary->id, beneficiary->type);
    }
}

void db_ngo_name(int ngoID, char *output, size_t size) {
    NGO *ngo = db_find_ngo(ngoID);
    if (ngo == NULL) {
        snprintf(output, size, "NGO #%d (not found)", ngoID);
    } else {
        snprintf(output, size, "%s (#%d)", ngo->name, ngo->id);
    }
}

int db_count_active_users_by_role(Role role) {
    int index;
    int count = 0;
    for (index = 0; index < g_db.usersCount; index++) {
        if (g_db.users[index].role == role && g_db.users[index].active) {
            count++;
        }
    }
    return count;
}

/* ---------- Notifications and activity ---------- */

static int append_notification(int userID, const char *title, const char *message) {
    Notification *notification;
    if (userID <= 0 || db_find_user(userID) == NULL) {
        return 0;
    }
    if (g_db.notificationsCount >= MAX_NOTIFICATIONS) {
        memmove(&g_db.notifications[0], &g_db.notifications[1],
                sizeof(Notification) * (size_t)(MAX_NOTIFICATIONS - 1));
        g_db.notificationsCount = MAX_NOTIFICATIONS - 1;
    }
    notification = &g_db.notifications[g_db.notificationsCount];
    memset(notification, 0, sizeof(*notification));
    notification->id = next_id_from_records(g_db.notifications,
                                           sizeof(g_db.notifications[0]),
                                           g_db.notificationsCount);
    notification->userID = userID;
    copy_text(notification->title, sizeof(notification->title), title);
    copy_text(notification->message, sizeof(notification->message), message);
    current_timestamp_text(notification->createdAt,
                           sizeof(notification->createdAt));
    notification->isRead = 0;
    g_db.notificationsCount++;
    return 1;
}

void db_send_notification(int userID, const char *title, const char *message) {
    if (append_notification(userID, title, message)) {
        db_save_notifications();
    }
}

void db_notify_role(Role role, const char *title, const char *message) {
    int index;
    int added = 0;
    for (index = 0; index < g_db.usersCount; index++) {
        if (g_db.users[index].role == role && g_db.users[index].active) {
            added += append_notification(g_db.users[index].id, title, message);
        }
    }
    if (added > 0) {
        db_save_notifications();
    }
}

void db_notify_admins(const char *title, const char *message) {
    db_notify_role(ROLE_ADMIN, title, message);
}

int db_unread_notifications(int userID) {
    int index;
    int count = 0;
    for (index = 0; index < g_db.notificationsCount; index++) {
        if (g_db.notifications[index].userID == userID &&
            !g_db.notifications[index].isRead) {
            count++;
        }
    }
    return count;
}

void log_activity(int userID, const char *module, const char *action,
                  const char *details) {
    ActivityLog *log;
    if (g_db.activitiesCount >= MAX_ACTIVITIES) {
        memmove(&g_db.activities[0], &g_db.activities[1],
                sizeof(ActivityLog) * (size_t)(MAX_ACTIVITIES - 1));
        g_db.activitiesCount = MAX_ACTIVITIES - 1;
    }
    log = &g_db.activities[g_db.activitiesCount];
    memset(log, 0, sizeof(*log));
    log->id = next_id_from_records(g_db.activities, sizeof(g_db.activities[0]),
                                   g_db.activitiesCount);
    log->userID = userID;
    copy_text(log->module, sizeof(log->module), module);
    copy_text(log->action, sizeof(log->action), action);
    copy_text(log->details, sizeof(log->details), details);
    current_timestamp_text(log->createdAt, sizeof(log->createdAt));
    g_db.activitiesCount++;
    db_save_activities();
}
