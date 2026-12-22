#ifndef EMERGENCY_H
#define EMERGENCY_H

#include "models.h"

int emergency_create_alert(const char *quickType);
void emergency_self_menu(void);
void emergency_staff_menu(void);
void emergency_list_all(void);

#endif
