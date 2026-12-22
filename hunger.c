#include "hunger.h"
#include "database.h"

static InventoryItem *inventory_by_id(int id) {
    int index;
    for (index = 0; index < g_db.inventoryCount; index++) {
        if (g_db.inventory[index].id == id) {
            return &g_db.inventory[index];
        }
    }
    return NULL;
}

static int append_stock_move(int itemID, const char *type, double quantity,
                             const char *note) {
    StockMove *move;
    if (g_db.stockMovesCount >= MAX_STOCK_MOVES) {
        print_warning("Stock movement log is full.");
        return 0;
    }
    move = &g_db.stockMoves[g_db.stockMovesCount];
    memset(move, 0, sizeof(*move));
    move->id = next_id_from_records(g_db.stockMoves,
                                    sizeof(g_db.stockMoves[0]),
                                    g_db.stockMovesCount);
    move->itemID = itemID;
    copy_text(move->type, sizeof(move->type), type);
    move->quantityKg = quantity;
    today_text(move->date, sizeof(move->date));
    copy_text(move->note, sizeof(move->note), note);
    g_db.stockMovesCount++;
    if (!db_save_stock_moves()) {
        g_db.stockMovesCount--;
        return 0;
    }
    return 1;
}

static int change_stock(int itemID, double quantity, const char *type,
                        const char *note, int actorUserID) {
    InventoryItem *item = inventory_by_id(itemID);
    double oldQuantity;
    double oldWasted;
    if (item == NULL) {
        print_error("Inventory item not found.");
        return 0;
    }
    if (quantity <= 0.0) {
        print_error("Quantity must be positive.");
        return 0;
    }
    oldQuantity = item->quantityKg;
    oldWasted = item->wastedKg;
    if (text_equals_ignore_case(type, "In")) {
        item->quantityKg += quantity;
    } else {
        if (quantity > item->quantityKg) {
            print_error("Insufficient stock. Negative stock is not allowed.");
            return 0;
        }
        item->quantityKg -= quantity;
        if (text_equals_ignore_case(type, "Waste")) {
            item->wastedKg += quantity;
        }
    }
    current_timestamp_text(item->updatedAt, sizeof(item->updatedAt));
    if (!db_save_inventory()) {
        item->quantityKg = oldQuantity;
        item->wastedKg = oldWasted;
        print_error("Inventory change could not be saved.");
        return 0;
    }
    if (!append_stock_move(itemID, type, quantity, note)) {
        print_warning("Stock changed but the movement log entry failed.");
    }
    log_activity(actorUserID, "Hunger Relief", "Stock movement",
                 "Food inventory changed");
    return 1;
}

int hunger_add_inventory_item(const char *name, const char *category,
                              double quantity, const char *expiry,
                              const char *warehouse, int actorUserID) {
    InventoryItem *item;
    if (name == NULL || name[0] == '\0' || quantity <= 0.0) {
        print_error("A food name and positive quantity are required.");
        return 0;
    }
    if (expiry != NULL && expiry[0] != '\0' && !valid_date(expiry)) {
        print_error("Invalid expiry date.");
        return 0;
    }
    if (g_db.inventoryCount >= MAX_INVENTORY) {
        print_error("Food inventory storage is full.");
        return 0;
    }
    item = &g_db.inventory[g_db.inventoryCount];
    memset(item, 0, sizeof(*item));
    item->id = next_id_from_records(g_db.inventory,
                                    sizeof(g_db.inventory[0]),
                                    g_db.inventoryCount);
    copy_text(item->name, sizeof(item->name), name);
    copy_text(item->category, sizeof(item->category), category);
    item->quantityKg = quantity;
    copy_text(item->expiryDate, sizeof(item->expiryDate), expiry);
    copy_text(item->warehouse, sizeof(item->warehouse), warehouse);
    current_timestamp_text(item->updatedAt, sizeof(item->updatedAt));
    g_db.inventoryCount++;
    if (!db_save_inventory()) {
        g_db.inventoryCount--;
        print_error("Food inventory item could not be saved.");
        return 0;
    }
    if (!append_stock_move(item->id, "In", quantity,
                           "Initial stock / donation")) {
        print_warning("Item saved, but the initial stock movement failed.");
    }
    log_activity(actorUserID, "Hunger Relief", "Add inventory",
                 "Food stock item added");
    return item->id;
}

static void add_inventory_interactive(void) {
    char name[100];
    char category[50];
    double quantity;
    char expiry[11];
    char warehouse[100];
    clear_screen();
    print_heading("Add Food Inventory / Stock");
    read_text("  Food item name: ", name, sizeof(name));
    read_text("  Category: ", category, sizeof(category));
    quantity = read_double("  Quantity (kg): ", 0.1, 1000000.0);
    read_date("  Expiry date (YYYY-MM-DD): ", expiry, sizeof(expiry));
    read_text("  Warehouse: ", warehouse, sizeof(warehouse));
    if (hunger_add_inventory_item(name, category, quantity, expiry, warehouse,
                                  g_session.userID) > 0) {
        print_success("Inventory item added.");
    }
}

static void list_inventory(void) {
    int index;
    double total = 0.0;
    clear_screen();
    print_heading("Food Inventory & Stock (FR-25)");
    printf("  %-4s %-22s %-15s %11s %-11s %-18s %s\n",
           "ID", "Item", "Category", "Qty (kg)", "Expiry", "Warehouse", "Wasted");
    print_line();
    for (index = 0; index < g_db.inventoryCount; index++) {
        InventoryItem *item = &g_db.inventory[index];
        printf("  %-4d %-22.22s %-15.15s %11.2f %-11s %-18.18s %.2f\n",
               item->id, item->name, item->category, item->quantityKg,
               item->expiryDate, item->warehouse, item->wastedKg);
        total += item->quantityKg;
    }
    printf("\n  Total stock: %.2f kg\n", total);
    if (g_db.inventoryCount == 0) print_info("Inventory is empty.");
}

static void stock_in_out(int outgoing, int waste) {
    int itemID = read_int("  Inventory item ID: ", 1, INT_MAX);
    InventoryItem *item = inventory_by_id(itemID);
    double quantity;
    char note[200];
    if (item == NULL) {
        print_error("Inventory item not found.");
        return;
    }
    printf("  Current quantity: %.2f kg\n", item->quantityKg);
    quantity = read_double("  Quantity (kg): ", 0.01, 1000000.0);
    read_text("  Note / reason: ", note, sizeof(note));
    if (change_stock(itemID, quantity,
                     waste ? "Waste" : (outgoing ? "Out" : "In"),
                     note, g_session.userID)) {
        print_success(waste ? "Wastage recorded." :
                      (outgoing ? "Stock issued." : "Stock received."));
    }
}

static void view_stock_moves(void) {
    int index;
    clear_screen();
    print_heading("Stock Movement History");
    printf("  %-4s %-11s %-7s %11s %-30s %s\n",
           "ID", "Date", "Type", "Qty (kg)", "Note", "Item");
    print_line();
    for (index = 0; index < g_db.stockMovesCount; index++) {
        StockMove *move = &g_db.stockMoves[index];
        InventoryItem *item = inventory_by_id(move->itemID);
        printf("  %-4d %-11s %-7s %11.2f %-30.30s %s\n",
               move->id, move->date, move->type, move->quantityKg,
               move->note, item != NULL ? item->name : "Deleted item");
    }
    if (g_db.stockMovesCount == 0) print_info("No stock movements recorded.");
}

static void inventory_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Inventory & Stock Tracking (FR-25)");
        printf("  1. Add food stock\n");
        printf("  2. View inventory\n");
        printf("  3. Stock in (receive)\n");
        printf("  4. Stock out (issue)\n");
        printf("  5. View stock movement history\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 5);
        switch (choice) {
            case 1: add_inventory_interactive(); pause_screen(); break;
            case 2: list_inventory(); pause_screen(); break;
            case 3: stock_in_out(0, 0); pause_screen(); break;
            case 4: stock_in_out(1, 0); pause_screen(); break;
            case 5: view_stock_moves(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

int hunger_report_shortage_for_current(void) {
    FoodShortage *shortage;
    char message[500];
    if (g_db.foodShortagesCount >= MAX_SHORTAGES) {
        print_error("Food shortage storage is full.");
        return 0;
    }
    shortage = &g_db.foodShortages[g_db.foodShortagesCount];
    memset(shortage, 0, sizeof(*shortage));
    shortage->id = next_id_from_records(g_db.foodShortages,
                                        sizeof(g_db.foodShortages[0]),
                                        g_db.foodShortagesCount);
    shortage->reportedBy = g_session.userID;
    clear_screen();
    print_heading("Report Food Shortage (FR-20)");
    read_text("  Affected area: ", shortage->area, sizeof(shortage->area));
    read_text("  Description of shortage: ", shortage->description,
              sizeof(shortage->description));
    printf("  Urgency options: Low, Medium, High, Critical\n");
    read_text("  Urgency: ", shortage->urgency, sizeof(shortage->urgency));
    shortage->peopleAffected = read_int("  Number of people affected: ",
                                        1, 10000000);
    shortage->requiredKg = read_double("  Estimated food required (kg): ",
                                       0.1, 100000000.0);
    copy_text(shortage->status, sizeof(shortage->status), "Open");
    today_text(shortage->reportedDate, sizeof(shortage->reportedDate));
    g_db.foodShortagesCount++;
    if (!db_save_food_shortages()) {
        g_db.foodShortagesCount--;
        print_error("Food shortage report could not be saved.");
        return 0;
    }
    snprintf(message, sizeof(message),
             "Food shortage #%d in %s. %d people. %.2f kg required. Urgency: %s.",
             shortage->id, shortage->area, shortage->peopleAffected,
             shortage->requiredKg, shortage->urgency);
    db_notify_admins("Food shortage alert", message);
    db_notify_role(ROLE_NGO, "Food shortage alert", message);
    print_success("Food shortage reported and administrators/NGOs notified.");
    log_activity(g_session.userID, "Hunger Relief", "Report shortage",
                 "Food shortage reported");
    return shortage->id;
}

static void view_shortages(void) {
    int index;
    clear_screen();
    print_heading("Food Shortage Reports");
    printf("  %-4s %-22s %-12s %10s %12s %-12s %s\n",
           "ID", "Area", "Urgency", "People", "Required kg", "Status", "Date");
    print_line();
    for (index = 0; index < g_db.foodShortagesCount; index++) {
        FoodShortage *shortage = &g_db.foodShortages[index];
        printf("  %-4d %-22.22s %-12.12s %10d %12.2f %-12.12s %s\n",
               shortage->id, shortage->area, shortage->urgency,
               shortage->peopleAffected, shortage->requiredKg,
               shortage->status, shortage->reportedDate);
    }
    if (g_db.foodShortagesCount == 0) print_info("No food shortage reports.");
}

static void update_shortage(void) {
    int id = read_int("  Shortage report ID: ", 1, INT_MAX);
    int index;
    FoodShortage *shortage = NULL;
    char status[20];
    for (index = 0; index < g_db.foodShortagesCount; index++) {
        if (g_db.foodShortages[index].id == id) {
            shortage = &g_db.foodShortages[index];
            break;
        }
    }
    if (shortage == NULL) {
        print_error("Shortage report not found.");
        return;
    }
    printf("  Status options: Open, Responding, Fulfilled, Closed\n");
    read_text("  New status: ", status, sizeof(status));
    copy_text(shortage->status, sizeof(shortage->status), status);
    if (db_save_food_shortages()) {
        print_success("Shortage status updated.");
        log_activity(g_session.userID, "Hunger Relief", "Update shortage",
                     "Food shortage status updated");
    } else {
        print_error("Update could not be saved.");
    }
}

static void shortage_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Food Shortage Reporting (FR-20)");
        printf("  1. Report food shortage\n");
        printf("  2. View all shortage reports\n");
        printf("  3. Update shortage status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: hunger_report_shortage_for_current(); pause_screen(); break;
            case 2: view_shortages(); pause_screen(); break;
            case 3: update_shortage(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

static void estimate_area_demand(void) {
    AreaDemand *demand;
    double recommended;
    if (g_db.areaDemandsCount >= MAX_AREA_DEMANDS) {
        print_error("Area demand storage is full.");
        return;
    }
    demand = &g_db.areaDemands[g_db.areaDemandsCount];
    memset(demand, 0, sizeof(*demand));
    demand->id = next_id_from_records(g_db.areaDemands,
                                      sizeof(g_db.areaDemands[0]),
                                      g_db.areaDemandsCount);
    clear_screen();
    print_heading("Area-Wise Demand Estimation (FR-21)");
    read_text("  Area: ", demand->area, sizeof(demand->area));
    demand->population = read_int("  Population: ", 1, 50000000);
    read_month("  Estimation month (YYYY-MM): ", demand->month,
               sizeof(demand->month));
    recommended = demand->population * 0.5;
    printf("  Planning formula: 0.5 kg food per person.\n");
    printf("  Recommended requirement: %.2f kg\n", recommended);
    if (read_yes_no("  Use the recommended quantity?")) {
        demand->requiredKg = recommended;
    } else {
        demand->requiredKg = read_double("  Required food (kg): ",
                                         0.1, 100000000.0);
    }
    read_optional_text("  Notes: ", demand->notes, sizeof(demand->notes));
    current_timestamp_text(demand->createdAt, sizeof(demand->createdAt));
    g_db.areaDemandsCount++;
    if (!db_save_area_demands()) {
        g_db.areaDemandsCount--;
        print_error("Area demand estimate could not be saved.");
        return;
    }
    print_success("Area demand estimate recorded.");
    log_activity(g_session.userID, "Hunger Relief", "Estimate demand",
                 "Area-wise food demand estimated");
}

static void view_area_demands(void) {
    int index;
    clear_screen();
    print_heading("Area-Wise Food Demand");
    printf("  %-4s %-25s %12s %14s %-9s %s\n",
           "ID", "Area", "Population", "Required kg", "Month", "Notes");
    print_line();
    for (index = 0; index < g_db.areaDemandsCount; index++) {
        AreaDemand *demand = &g_db.areaDemands[index];
        printf("  %-4d %-25.25s %12d %14.2f %-9s %.25s\n",
               demand->id, demand->area, demand->population,
               demand->requiredKg, demand->month, demand->notes);
    }
    if (g_db.areaDemandsCount == 0) print_info("No area demand estimates.");
}

static void demand_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Area-Wise Demand Estimation (FR-21)");
        printf("  1. Create demand estimate\n");
        printf("  2. View demand estimates\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 2);
        switch (choice) {
            case 1: estimate_area_demand(); pause_screen(); break;
            case 2: view_area_demands(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

static void view_expiry_alerts(void) {
    int index;
    int expired = 0;
    int expiring = 0;
    clear_screen();
    print_heading("Expiry & Wastage Monitoring (FR-23)");
    for (index = 0; index < g_db.inventoryCount; index++) {
        InventoryItem *item = &g_db.inventory[index];
        int days = days_until_date(item->expiryDate);
        if (days < 0) {
            printf("  [EXPIRED %d days] Item #%d %s - %.2f kg at %s\n",
                   -days, item->id, item->name, item->quantityKg,
                   item->warehouse);
            expired++;
        } else if (days <= 30) {
            printf("  [EXPIRING in %d days] Item #%d %s - %.2f kg, expiry %s\n",
                   days, item->id, item->name, item->quantityKg,
                   item->expiryDate);
            expiring++;
        }
    }
    printf("\n  Expired batches: %d | Expiring within 30 days: %d\n",
           expired, expiring);
    if (expired == 0 && expiring == 0) print_info("No expiry alerts.");
}

static void expiry_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Expiry & Wastage (FR-23)");
        printf("  1. View expiry alerts\n");
        printf("  2. Record wastage\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 2);
        switch (choice) {
            case 1: view_expiry_alerts(); pause_screen(); break;
            case 2: stock_in_out(0, 1); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

static int distribution_code_exists(const char *code) {
    int index;
    for (index = 0; index < g_db.distributionsCount; index++) {
        if (text_equals_ignore_case(g_db.distributions[index].packageCode, code)) {
            return 1;
        }
    }
    return 0;
}

static void create_distribution(void) {
    RationDistribution *distribution;
    char code[50];
    InventoryItem *item;
    int itemID;
    int statusChoice;
    if (g_db.distributionsCount >= MAX_DISTRIBUTIONS) {
        print_error("Distribution storage is full.");
        return;
    }
    clear_screen();
    print_heading("Ration Package Distribution (FR-22)");
    while (1) {
        read_text("  Package code: ", code, sizeof(code));
        if (distribution_code_exists(code)) {
            print_error("Package code must be unique.");
        } else {
            break;
        }
    }
    itemID = read_int("  Inventory item ID: ", 1, INT_MAX);
    item = inventory_by_id(itemID);
    if (item == NULL) {
        print_error("Inventory item not found.");
        return;
    }
    if (item->quantityKg <= 0.0) {
        print_error("This item has no available stock.");
        return;
    }
    distribution = &g_db.distributions[g_db.distributionsCount];
    memset(distribution, 0, sizeof(*distribution));
    distribution->id = next_id_from_records(g_db.distributions,
                                            sizeof(g_db.distributions[0]),
                                            g_db.distributionsCount);
    copy_text(distribution->packageCode, sizeof(distribution->packageCode), code);
    distribution->itemID = itemID;
    read_text("  Package contents: ", distribution->contents,
              sizeof(distribution->contents));
    distribution->quantityKg = read_double("  Quantity (kg): ",
                                           0.01, item->quantityKg);
    read_text("  Distribution area: ", distribution->area,
              sizeof(distribution->area));
    read_text("  Recipient name: ", distribution->recipientName,
              sizeof(distribution->recipientName));
    distribution->beneficiaryID = read_int("  Beneficiary ID (0 if not registered): ",
                                           0, INT_MAX);
    if (distribution->beneficiaryID > 0 &&
        db_find_beneficiary(distribution->beneficiaryID) == NULL) {
        print_error("Beneficiary not found.");
        return;
    }
    read_date("  Distribution date (YYYY-MM-DD): ",
              distribution->distributedDate,
              sizeof(distribution->distributedDate));
    printf("  Status: 1. Pending  2. Distributed\n");
    statusChoice = read_int("  Choose status: ", 1, 2);
    copy_text(distribution->status, sizeof(distribution->status),
              statusChoice == 2 ? "Distributed" : "Pending");
    g_db.distributionsCount++;
    if (!db_save_distributions()) {
        g_db.distributionsCount--;
        print_error("Distribution could not be saved.");
        return;
    }
    if (statusChoice == 2) {
        if (!change_stock(itemID, distribution->quantityKg, "Out",
                          "Ration package distribution", g_session.userID)) {
            copy_text(distribution->status, sizeof(distribution->status), "Pending");
            db_save_distributions();
            print_warning("Distribution saved as Pending because stock could not be deducted.");
            return;
        }
    }
    print_success("Ration package distribution recorded.");
    log_activity(g_session.userID, "Hunger Relief", "Create distribution",
                 "Ration package distribution recorded");
}

static void view_distributions(void) {
    int index;
    clear_screen();
    print_heading("Ration Distribution Tracking");
    printf("  %-4s %-14s %-22s %9s %-20s %-15s %s\n",
           "ID", "Package", "Area", "Qty", "Recipient", "Status", "Date");
    print_line();
    for (index = 0; index < g_db.distributionsCount; index++) {
        RationDistribution *distribution = &g_db.distributions[index];
        printf("  %-4d %-14.14s %-22.22s %9.2f %-20.20s %-15.15s %s\n",
               distribution->id, distribution->packageCode,
               distribution->area, distribution->quantityKg,
               distribution->recipientName, distribution->status,
               distribution->distributedDate);
    }
    if (g_db.distributionsCount == 0) print_info("No distributions recorded.");
}

static void update_distribution_status(void) {
    int id = read_int("  Distribution ID: ", 1, INT_MAX);
    int index;
    RationDistribution *distribution = NULL;
    char oldStatus[20];
    char status[20];
    for (index = 0; index < g_db.distributionsCount; index++) {
        if (g_db.distributions[index].id == id) {
            distribution = &g_db.distributions[index];
            break;
        }
    }
    if (distribution == NULL) {
        print_error("Distribution not found.");
        return;
    }
    copy_text(oldStatus, sizeof(oldStatus), distribution->status);
    printf("  Current status: %s\n", oldStatus);
    printf("  Status options: Pending, Distributed, Cancelled\n");
    read_text("  New status: ", status, sizeof(status));
    if (text_equals_ignore_case(status, "distributed") &&
        !text_equals_ignore_case(oldStatus, "distributed")) {
        if (!change_stock(distribution->itemID, distribution->quantityKg, "Out",
                          "Ration distribution status update",
                          g_session.userID)) {
            print_error("Status not changed because stock deduction failed.");
            return;
        }
    }
    copy_text(distribution->status, sizeof(distribution->status), status);
    if (db_save_distributions()) {
        print_success("Distribution status updated.");
        log_activity(g_session.userID, "Hunger Relief", "Update distribution",
                     "Distribution status updated");
    } else {
        print_error("Distribution update could not be saved.");
    }
}

static void distribution_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Ration Package Distribution (FR-22)");
        printf("  1. Create package/distribution\n");
        printf("  2. View distributions\n");
        printf("  3. Update distribution status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: create_distribution(); pause_screen(); break;
            case 2: view_distributions(); pause_screen(); break;
            case 3: update_distribution_status(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

static void create_food_match(void) {
    FoodMatch *match;
    int donorID;
    InventoryItem *item;
    int itemID;
    int statusChoice;
    User *donor;
    if (g_db.foodMatchesCount >= MAX_FOOD_MATCHES) {
        print_error("Food match storage is full.");
        return;
    }
    donorID = read_int("  Donor user ID (0 for offline donor): ", 0, MAX_USERS);
    donor = donorID > 0 ? db_find_user(donorID) : NULL;
    if (donorID > 0 && (donor == NULL || donor->role != ROLE_DONOR)) {
        print_error("Donor ID must belong to a Donor account.");
        return;
    }
    itemID = read_int("  Inventory item ID: ", 1, INT_MAX);
    item = inventory_by_id(itemID);
    if (item == NULL) {
        print_error("Inventory item not found.");
        return;
    }
    if (item->quantityKg <= 0.0) {
        print_error("This item has no available stock.");
        return;
    }
    match = &g_db.foodMatches[g_db.foodMatchesCount];
    memset(match, 0, sizeof(*match));
    match->id = next_id_from_records(g_db.foodMatches,
                                     sizeof(g_db.foodMatches[0]),
                                     g_db.foodMatchesCount);
    match->donorUserID = donorID;
    match->inventoryItemID = itemID;
    read_text("  Relief camp / recipient area: ", match->area,
              sizeof(match->area));
    match->quantityKg = read_double("  Quantity to deliver (kg): ",
                                    0.01, item->quantityKg);
    read_optional_text("  Delivery note: ", match->note, sizeof(match->note));
    today_text(match->date, sizeof(match->date));
    printf("  Delivery status: 1. Pending  2. In Transit  3. Delivered\n");
    statusChoice = read_int("  Choose status: ", 1, 3);
    copy_text(match->deliveryStatus, sizeof(match->deliveryStatus),
              statusChoice == 3 ? "Delivered" :
              (statusChoice == 2 ? "In Transit" : "Pending"));
    g_db.foodMatchesCount++;
    if (!db_save_food_matches()) {
        g_db.foodMatchesCount--;
        print_error("Food donor match could not be saved.");
        return;
    }
    if (statusChoice == 3) {
        if (!change_stock(itemID, match->quantityKg, "Out",
                          "Food donor match delivery", g_session.userID)) {
            copy_text(match->deliveryStatus, sizeof(match->deliveryStatus),
                      "Pending");
            db_save_food_matches();
            print_warning("Match saved as Pending because delivery stock could not be deducted.");
            return;
        }
    }
    print_success("Donor-to-recipient food match recorded.");
    log_activity(g_session.userID, "Hunger Relief", "Match donor",
                 "Food donor matched to recipient area");
}

static void view_food_matches(void) {
    int index;
    clear_screen();
    print_heading("Donor-to-Recipient Food Matching (FR-24)");
    printf("  %-4s %-18s %-22s %-18s %9s %-12s %s\n",
           "ID", "Donor", "Area", "Item", "Qty", "Status", "Date");
    print_line();
    for (index = 0; index < g_db.foodMatchesCount; index++) {
        FoodMatch *match = &g_db.foodMatches[index];
        InventoryItem *item = inventory_by_id(match->inventoryItemID);
        char donor[120];
        if (match->donorUserID > 0) {
            db_user_name(match->donorUserID, donor, sizeof(donor));
        } else {
            copy_text(donor, sizeof(donor), "Offline donor");
        }
        printf("  %-4d %-18.18s %-22.22s %-18.18s %9.2f %-12.12s %s\n",
               match->id, donor, match->area,
               item != NULL ? item->name : "Unknown",
               match->quantityKg, match->deliveryStatus, match->date);
    }
    if (g_db.foodMatchesCount == 0) print_info("No food matches recorded.");
}

static void update_food_match(void) {
    int id = read_int("  Food match ID: ", 1, INT_MAX);
    int index;
    FoodMatch *match = NULL;
    char oldStatus[20];
    char status[20];
    for (index = 0; index < g_db.foodMatchesCount; index++) {
        if (g_db.foodMatches[index].id == id) {
            match = &g_db.foodMatches[index];
            break;
        }
    }
    if (match == NULL) {
        print_error("Food match not found.");
        return;
    }
    copy_text(oldStatus, sizeof(oldStatus), match->deliveryStatus);
    printf("  Current status: %s\n", oldStatus);
    printf("  Status options: Pending, In Transit, Delivered, Cancelled\n");
    read_text("  New status: ", status, sizeof(status));
    if (text_equals_ignore_case(status, "delivered") &&
        !text_equals_ignore_case(oldStatus, "delivered")) {
        if (!change_stock(match->inventoryItemID, match->quantityKg, "Out",
                          "Food match delivered", g_session.userID)) {
            print_error("Status not changed because stock deduction failed.");
            return;
        }
    }
    copy_text(match->deliveryStatus, sizeof(match->deliveryStatus), status);
    if (db_save_food_matches()) {
        print_success("Food match delivery status updated.");
        log_activity(g_session.userID, "Hunger Relief", "Update food match",
                     "Food delivery status updated");
    } else {
        print_error("Food match update could not be saved.");
    }
}

static void match_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Donor-to-Recipient Matching (FR-24)");
        printf("  1. Create food donor match\n");
        printf("  2. View food matches\n");
        printf("  3. Update delivery status\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 3);
        switch (choice) {
            case 1: create_food_match(); pause_screen(); break;
            case 2: view_food_matches(); pause_screen(); break;
            case 3: update_food_match(); pause_screen(); break;
            default: break;
        }
    } while (choice != 0);
}

void hunger_donor_food_matches_for_user(int donorID) {
    int index;
    int found = 0;
    clear_screen();
    print_heading("My Food Donation Deliveries");
    printf("  %-4s %-22s %10s %-12s %s\n",
           "ID", "Area", "Qty (kg)", "Status", "Date");
    print_line();
    for (index = 0; index < g_db.foodMatchesCount; index++) {
        FoodMatch *match = &g_db.foodMatches[index];
        if (match->donorUserID != donorID) continue;
        printf("  %-4d %-22.22s %10.2f %-12.12s %s\n",
               match->id, match->area, match->quantityKg,
               match->deliveryStatus, match->date);
        found++;
    }
    if (!found) print_info("No food delivery matches for this donor.");
}

void hunger_staff_menu(void) {
    int choice;
    do {
        clear_screen();
        print_heading("Hunger Relief Module (FR-20 to FR-25)");
        printf("  1. Food shortage reporting\n");
        printf("  2. Area-wise demand estimation\n");
        printf("  3. Inventory & stock tracking\n");
        printf("  4. Ration package distribution\n");
        printf("  5. Donor-to-recipient food matching\n");
        printf("  6. Expiry & wastage monitoring\n");
        printf("  0. Back\n");
        choice = read_menu_choice(0, 6);
        switch (choice) {
            case 1: shortage_menu(); break;
            case 2: demand_menu(); break;
            case 3: inventory_menu(); break;
            case 4: distribution_menu(); break;
            case 5: match_menu(); break;
            case 6: expiry_menu(); break;
            default: break;
        }
    } while (choice != 0);
}
