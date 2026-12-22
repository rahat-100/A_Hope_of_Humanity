#ifndef HEALTH_H
#define HEALTH_H

#include "models.h"

void health_staff_menu(void);
void health_guardian_menu(void);
void health_beneficiary_menu(void);
void health_view_beneficiary(int beneficiaryID, int includePrivateNotes);
void health_show_profile(int beneficiaryID);

#endif
