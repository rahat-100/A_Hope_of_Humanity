#include "common.h"
#include "database.h"
#include "auth.h"
#include "dashboards.h"
#include "ai.h"

static void show_about(void) {
    print_heading("About A Hope of Humanity");
    printf("  A Hope of Humanity is a unified console-based NGO management\n");
    printf("  platform for Bangladesh. It connects independent NGOs, donors,\n");
    printf("  volunteers, guardians, and beneficiaries.\n\n");
    printf("  Care areas:\n");
    printf("    * Street Children Care (Pothoshishu)\n");
    printf("    * Elderly Residential Care (Biddhashrom)\n");
    printf("    * Hunger Relief\n");
    printf("    * Orphans Care (Etim)\n");
    printf("    * Unified NGO, donor, volunteer, and guardian services\n\n");
    printf("  Implementation: Standard C11, binary data files, console UI.\n");
    printf("  Version: %s\n", APP_VERSION);
    printf("  No external database or paid library is used.\n");
}

static void show_services(void) {
    print_heading("Our Services");
    printf("  A Hope of Humanity provides the following care services:\n\n");
    printf("  1. Street Children Care (Pothoshishu)\n");
    printf("     Identification, shelter, addiction counseling, and protection\n");
    printf("     for children living on the streets.\n\n");
    printf("  2. Elderly Residential Care (Biddhashrom)\n");
    printf("     Residential care, monthly fees, family visits, and health\n");
    printf("     monitoring for senior citizens.\n\n");
    printf("  3. Hunger Relief\n");
    printf("     Food inventory, ration distribution, shortage reporting, and\n");
    printf("     donor-to-recipient food matching.\n\n");
    printf("  4. Orphans Care (Etim)\n");
    printf("     Orphan registration, sponsorship, scholarships, stipends,\n");
    printf("     and personal needs support.\n\n");
    printf("  5. Unified Community Services\n");
    printf("     NGO networking, volunteer management, donations, health,\n");
    printf("     education, family support, and emergency alerts.\n");
}

static void show_donation_info(void) {
    print_heading("Donation Information");
    printf("  Your support helps us provide care to those in need.\n\n");
    printf("  Ways to donate:\n");
    printf("    * Monetary donations (BDT) to support NGO operations\n");
    printf("    * Campaign donations to specific fundraising campaigns\n");
    printf("    * Food donations added to community inventory\n");
    printf("    * Orphan sponsorship (monthly support for an orphan)\n\n");
    printf("  Donation process:\n");
    printf("    1. Register as a Donor or log in to your account.\n");
    printf("    2. Choose the type of donation you want to make.\n");
    printf("    3. Specify amount, items, or target beneficiary.\n");
    printf("    4. Receive confirmation and donation receipt.\n\n");
    printf("  All donations are recorded and can be viewed in your\n");
    printf("  donation history after login.\n");
}

static void show_contact_info(void) {
    print_heading("Contact Information");
    printf("  A Hope of Humanity — NGO Management System\n\n");
    printf("  Head Office: Dhaka, Bangladesh\n");
    printf("  Email: info@hopeofhumanity.local\n");
    printf("  Phone: +880-XXX-XXXXXXX\n\n");
    printf("  For support, please log in and submit a help ticket\n");
    printf("  from your dashboard.\n\n");
    printf("  Office hours: Saturday–Thursday, 9:00 AM – 5:00 PM\n");
}

static void ai_assistant_menu(void) {
    /* ai_run_public() owns the whole loop: it checks model files,
       reads each question, builds the prompt, runs Qwen and prints
       the cleaned reply. Duplicating that loop here (as before) is
       what made the menu hang/error — it printed a never-filled
       ai_state.response and never passed the typed question in. */
    if (!ai_run_public()) {
        printf("\nAI is unavailable. Make sure ai\\models\\qwen2.5-0.5b-instruct-q4_k_m.gguf "
               "and ai\\llama.cpp\\build\\bin\\Release\\llama-cli.exe exist next to the exe.\n");
    }
}

static void press_enter_to_start(void) {
    printf("\n  Press Enter to open the main menu...");
    fflush(stdout);
    {
        char line[8];
        if (fgets(line, sizeof(line), stdin) == NULL) {
            g_inputEOF = 1;
        }
    }
}

int main(void) {
    int running = 1;
    srand((unsigned int)time(NULL));

    if (!ensure_data_directories()) {
        print_error("Could not create the data directory.");
        return 1;
    }
    db_load_all();
    db_create_default_admin_if_needed();

    clear_screen();
    print_banner();
    db_show_storage_warnings();
    press_enter_to_start();

    while (running && !g_inputEOF) {
        int choice;
        clear_screen();
        print_banner();
        printf("  MAIN MENU\n");
        printf("  1. AI Assistant\n");
        printf("  2. About HOH\n");
        printf("  3. Our Services\n");
        printf("  4. Donation Information\n");
        printf("  5. Contact Information\n");
        printf("  6. Login\n");
        printf("  7. Register\n");
        printf("  0. Exit\n");
        choice = read_menu_choice(0, 7);
        switch (choice) {
            case 1:
                clear_screen();
                print_banner();
                ai_assistant_menu();
                pause_screen();
                break;
            case 2:
                clear_screen();
                print_banner();
                show_about();
                pause_screen();
                break;
            case 3:
                clear_screen();
                print_banner();
                show_services();
                pause_screen();
                break;
            case 4:
                clear_screen();
                print_banner();
                show_donation_info();
                pause_screen();
                break;
            case 5:
                clear_screen();
                print_banner();
                show_contact_info();
                pause_screen();
                break;
            case 6:
                clear_screen();
                print_banner();
                if (auth_login()) {
                    clear_screen();
                    dashboard_for_current_user();
                } else {
                    pause_screen();
                }
                break;
            case 7:
                clear_screen();
                print_banner();
                auth_register_public();
                pause_screen();
                break;
            case 0:
                running = 0;
                break;
            default:
                break;
        }
    }
    db_save_all();
    printf("\n  Data saved. Thank you for supporting A Hope of Humanity.\n");
    return 0;
}
