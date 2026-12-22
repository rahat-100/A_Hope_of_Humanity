#ifndef ELDERLY_H
#define ELDERLY_H

#include "models.h"

void elderly_staff_menu(void);
void elderly_guardian_menu(void);
void elderly_beneficiary_menu(void);
void elderly_list_residents(void);
void elderly_view_resident(int elderlyID);
void view_care_summaries_for_beneficiary(int beneficiaryID);

#endif
