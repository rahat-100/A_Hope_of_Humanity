#ifndef COMMUNICATIONS_H
#define COMMUNICATIONS_H

#include "models.h"

int ticket_submit(int userID, const char *category);
void ticket_view_my(int userID);
void ticket_admin_menu(void);
void notification_view_menu(void);
void notification_admin_menu(void);
void support_menu_for_user(void);

#endif
