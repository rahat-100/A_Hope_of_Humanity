#ifndef HUNGER_H
#define HUNGER_H

#include "models.h"

void hunger_staff_menu(void);
int hunger_add_inventory_item(const char *name, const char *category,
                              double quantity, const char *expiry,
                              const char *warehouse, int actorUserID);
int hunger_report_shortage_for_current(void);
void hunger_donor_food_matches_for_user(int donorID);

#endif
