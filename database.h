#ifndef DATABASE_H
#define DATABASE_H

#include "models.h"

#include <stddef.h>

void db_load_all(void);
void db_save_all(void);
void db_create_default_admin_if_needed(void);
void db_show_storage_warnings(void);

/* One save function per table. Each uses a temporary file and a backup. */
int db_save_users(void);
int db_save_beneficiaries(void);
int db_save_ngos(void);
int db_save_volunteers(void);
int db_save_campaigns(void);
int db_save_tasks(void);
int db_save_collaborations(void);
int db_save_tickets(void);
int db_save_donations(void);
int db_save_health_profiles(void);
int db_save_medical_visits(void);
int db_save_families(void);
int db_save_home_visits(void);
int db_save_education(void);
int db_save_emergencies(void);
int db_save_notifications(void);
int db_save_activities(void);
int db_save_street_children(void);
int db_save_addiction(void);
int db_save_shelters(void);
int db_save_protection(void);
int db_save_elderly(void);
int db_save_care_fees(void);
int db_save_family_visits(void);
int db_save_care_summaries(void);
int db_save_food_shortages(void);
int db_save_area_demands(void);
int db_save_inventory(void);
int db_save_stock_moves(void);
int db_save_distributions(void);
int db_save_food_matches(void);
int db_save_sponsorships(void);
int db_save_financial_aid(void);
int db_save_personal_needs(void);

/* Shared lookups and integrity helpers. */
User *db_find_user(int userID);
User *db_find_username(const char *username);
int db_username_exists(const char *username, int exceptUserID);
Beneficiary *db_find_beneficiary(int beneficiaryID);
NGO *db_find_ngo(int ngoID);
Volunteer *db_find_volunteer_by_user(int userID);
Campaign *db_find_campaign(int campaignID);
int db_find_ngo_by_leader(int userID);
int db_is_guardian_of(int guardianUserID, int beneficiaryID);
int db_is_active_orphan(int beneficiaryID);
int db_active_sponsorship_for_orphan(int orphanID);
void db_user_name(int userID, char *output, size_t size);
void db_beneficiary_name(int beneficiaryID, char *output, size_t size);
void db_ngo_name(int ngoID, char *output, size_t size);
int db_count_active_users_by_role(Role role);

/* Notifications. A separate record is created for every recipient so that
   one user reading a message cannot mark it read for another user. */
void db_send_notification(int userID, const char *title, const char *message);
void db_notify_role(Role role, const char *title, const char *message);
void db_notify_admins(const char *title, const char *message);
int db_unread_notifications(int userID);

#endif
