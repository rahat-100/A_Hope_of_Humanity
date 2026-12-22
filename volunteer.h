#ifndef VOLUNTEER_H
#define VOLUNTEER_H

#include "models.h"

void volunteer_admin_menu(void);
void volunteer_ngo_menu(int ngoID);
void volunteer_self_menu(void);
void volunteer_list_all(void);
int volunteer_create_for_user(int userID, int actorUserID);
void campaign_public_list(void);
void campaign_ngo_menu(int ngoID);
int campaign_create(int ngoID, int actorUserID);
void task_volunteer_menu(void);
void volunteer_view_my_tasks(void);

#endif
