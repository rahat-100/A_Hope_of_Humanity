#ifndef BENEFICIARY_H
#define BENEFICIARY_H

#include "models.h"

int beneficiary_create_record(int linkedUserID, const char *fixedType,
                              int actorUserID);
int beneficiary_find_by_user(int userID);
void beneficiary_view_record(const Beneficiary *beneficiary);
void beneficiary_list_all(void);
// void beneficiary_search_menu(void);   // REMOVED: stale declaration — search functionality exists as search_beneficiaries() in beneficiary.c
void beneficiary_management_menu(void);
void beneficiary_self_profile_menu(void);
void beneficiary_guardian_profiles_menu(void);
int beneficiary_assign_guardian(int beneficiaryID, int guardianUserID,
                                int actorUserID);
int beneficiary_ensure_self_profile(void);

#endif
