#ifndef AUTH_H
#define AUTH_H

#include "models.h"

int auth_login(void);
int auth_register_public(void);
int auth_add_user_by_admin(void);
int auth_change_password(void);
int auth_admin_reset_password(int userID);
int auth_require_admin(void);
int auth_current_user_is_admin(void);

#endif
