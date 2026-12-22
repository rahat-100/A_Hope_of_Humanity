#ifndef DONATION_H
#define DONATION_H

#include "models.h"

int donation_add_record(int donorUserID, const char *kind, double amount,
                        double quantity, const char *item,
                        int targetBeneficiaryID, int ngoID, int campaignID,
                        const char *status, const char *note);
void donation_donor_menu(void);
void donation_admin_menu(void);
void donation_list_all(void);
void donation_history_for_user(int userID);
void donation_summary(void);
int donation_sponsor_orphan(int donorUserID);
void donation_view_sponsorships(int donorUserID, int allDonors);

#endif
