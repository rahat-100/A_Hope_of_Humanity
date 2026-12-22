#ifndef REPORTS_H
#define REPORTS_H

#include "models.h"

void reports_menu(void);
void system_statistics(void);
int generate_monthly_report(const char *month);
void reports_activity_summary(void);
void backup_data(void);
void global_search(void);

#endif
