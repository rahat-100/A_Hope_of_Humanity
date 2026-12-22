#ifndef NGO_H
#define NGO_H

#include "models.h"

void ngo_admin_menu(void);
void ngo_self_profile_menu(void);
void ngo_list_all(void);
void ngo_view_record(const NGO *ngo);
int ngo_create_record(int leaderUserID, int actorUserID);
void ngo_collaboration_menu(int ownNgoID);
int ngo_current_id(void);

#endif
