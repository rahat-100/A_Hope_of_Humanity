# A Hope of Humanity

**Unified NGO Management System — Standard C11 Console Application**

A Hope of Humanity is a console-based social-welfare management platform for Bangladesh. It connects NGOs, donors, volunteers, guardians, and beneficiaries and covers five care areas:

1. Street Children Care (Pothoshishu)
2. Elderly Residential Care (Biddhashrom)
3. Hunger Relief
4. Orphans Care (Etim)
5. Unified NGO, donor, volunteer, guardian, and beneficiary management

The program is written entirely in **standard C11** using structures, functions, pointers, arrays, strings, enums, file handling, and modular `.c` / `.h` files. No C++, STL, classes, `iostream`, external database, or paid library is used.

---

## 1. Quick Start

### Windows (MinGW / GCC)

```bat
cd A_Hope_of_Humanity
gcc -std=c11 -Wall -Wextra -I. *.c -o A_Hope_of_Humanity.exe
A_Hope_of_Humanity.exe
```

### Linux

```bash
cd A_Hope_of_Humanity
gcc -std=c11 -Wall -Wextra -I. *.c -o A_Hope_of_Humanity
./A_Hope_of_Humanity
```

The build is warning-free with `-Wall -Wextra` on GCC.

### First run

If `data/users.dat` does not exist or contains no users, the program creates one bootstrap administrator:

| Username | Password | Role |
|---|---|---|
| `admin` | `admin123` | Administrator |

Change this password after the first login (`Admin Dashboard → 17. Change my password`).

### Demo credentials

The included `data/` folder already contains a coherent demonstration dataset with **19 pre-seeded users**.

| Username | Password | Role | Linked profile |
|---|---|---|---|
| `admin` | `admin123` | Administrator | System administrator |
| `ngo1` | `ngo123` | NGO Partner | Helping Hands Foundation (NGO #1) |
| `ngo2` | `ngo2123` | NGO Partner | Community Care Bangladesh (NGO #2) |
| `donor1` | `donor123` | Donor | Donor One |
| `donor2` | `donor123` | Donor | Donor Two |
| `donor3` | `donor123` | Donor | Donor Three |
| `vol1` | `vol123` | Volunteer | Volunteer #1 |
| `vol2` | `vol123` | Volunteer | Volunteer #2 |
| `vol3` | `vol123` | Volunteer | Volunteer #3 |
| `guard1` | `guard123` | Guardian | Guardian of beneficiaries #2, #3, #4 |
| `guard2` | `guard123` | Guardian | Guardian of beneficiary #5 |
| `guard3` | `guard123` | Guardian | Guardian of beneficiary #1 |
| `ben1` | `ben123` | Beneficiary | Rahim Uddin (General) |
| `ben2` | `ben123` | Beneficiary | Street Child A |
| `ben3` | `ben123` | Beneficiary | Elderly A |
| `ben4` | `ben123` | Beneficiary | Orphan A |
| `ben5` | `ben123` | Beneficiary | Orphan B |
| `hunger1` | `hunger123` | Volunteer | Hunger Relief Volunteer #1 |
| `hunger2` | `hunger123` | Volunteer | Hunger Relief Volunteer #2 |

To start from a completely empty system, stop the program and delete the contents of `data/` (keep the folder). On the next start the bootstrap administrator is recreated.

---

## 2. Project Architecture

The system uses a layered, procedural architecture.

```
Presentation layer
  main.c            main menu, startup, shutdown
  dashboards.c/.h   role-based dashboards and menu routing
  common.c/.h       input, validation, dates, hashing, UI helpers

Domain modules
  auth.c/.h             FR-01, FR-02, password change/reset
  users.c/.h            admin user management
  beneficiary.c/.h      FR-03
  ngo.c/.h              FR-04 NGO profiles and collaboration
  volunteer.c/.h        FR-04, FR-07 volunteers, campaigns, tasks
  donation.c/.h         FR-06, FR-26 donations and sponsorships
  health.c/.h           FR-08
  family.c/.h           FR-09
  education.c/.h        FR-10
  emergency.c/.h        FR-11
  communications.c/.h   FR-05 tickets, FR-12 notifications
  street_children.c/.h  FR-13 to FR-16
  elderly.c/.h          FR-17 to FR-19
  hunger.c/.h           FR-20 to FR-25
  orphan.c/.h           FR-26 to FR-28
  reports.c/.h          FR-12 statistics, monthly reports, activity

Persistence layer
  database.c/.h     binary table load/save, backup, lookups, notifications
  models.h          all structures, constants, in-memory Database

Runtime data
  data/*.dat        persistent binary tables (34 tables)
  data/reports/     generated monthly text reports
```

### In-memory model

One global `Database g_db` holds every table. All tables are loaded once at startup. Domain modules modify the in-memory records and then call the corresponding `db_save_*()` function. This avoids reopening every file for each field and keeps the code simple.

A single global `Session g_session` stores the logged-in user ID, role, username, and full name. Passwords are never stored in the session.

### Persistence design

Every table is a fixed-size binary array:

- `data/users.dat`, `data/beneficiaries.dat`, `data/ngos.dat`, and **31 more files** (34 total).
- `db_save_*()` writes to a temporary file, flushes and closes it, keeps the previous file as `.bak`, then atomically renames the temporary file into place.
- Missing files are treated as an empty table (first run).
- Truncated final records and over-capacity files produce warnings instead of crashing.
- Saves happen immediately after every successful add/update operation.

A multi-file operation is **not** a real database transaction. If a later related save fails, the program prints a warning; this is documented in the limitations.

---

## 3. Folder Structure

```
A_Hope_of_Humanity/
├── main.c
├── common.c              common.h
├── models.h
├── database.c            database.h
├── auth.c                auth.h
├── users.c               users.h
├── dashboards.c          dashboards.h
├── beneficiary.c         beneficiary.h
├── ngo.c                 ngo.h
├── volunteer.c           volunteer.h
├── donation.c            donation.h
├── health.c              health.h
├── family.c              family.h
├── education.c           education.h
├── emergency.c           emergency.h
├── communications.c      communications.h
├── street_children.c     street_children.h
├── elderly.c             elderly.h
├── hunger.c              hunger.h
├── orphan.c              orphan.h
├── reports.c             reports.h
├── A_Hope_of_Humanity.exe  (Windows build)
├── README.md
└── data/
    ├── users.dat
    ├── beneficiaries.dat
    ├── ngos.dat
    ├── volunteers.dat
    ├── campaigns.dat
    ├── tasks.dat
    ├── collaborations.dat
    ├── tickets.dat
    ├── donations.dat
    ├── health_profiles.dat
    ├── medical_visits.dat
    ├── families.dat
    ├── home_visits.dat
    ├── education.dat
    ├── emergencies.dat
    ├── notifications.dat
    ├── activities.dat
    ├── street_children.dat
    ├── addiction.dat
    ├── shelters.dat
    ├── protection.dat
    ├── elderly.dat
    ├── care_fees.dat
    ├── family_visits.dat
    ├── care_summaries.dat
    ├── food_shortages.dat
    ├── area_demand.dat
    ├── food_inventory.dat
    ├── stock_moves.dat
    ├── distributions.dat
    ├── food_matches.dat
    ├── sponsorships.dat
    ├── financial_aid.dat
    ├── personal_needs.dat
    └── reports/
        └── monthly_YYYY-MM_YYYYMMDD_HHMMSS.txt
```

The suggested file names were adapted where a clearer module split was useful (`users.c`, `communications.c`, `hunger.c`, `elderly.c`, `orphan.c`). Modularity and one-topic-per-file are preserved.

---

## 4. Role Dashboards

### Administrator
Users, NGOs and collaborations, beneficiaries, volunteers/campaigns/tasks, donations/sponsorships, health, family/guardian records, education, emergency alerts, support tickets, street children, elderly care, hunger relief, orphans, reports/statistics, notifications, password change.

### NGO Partner / Community Leader
Own NGO profile, collaboration records, volunteers and field tasks, campaigns, beneficiaries, health, education, family records, hunger relief coordination, food-shortage reporting, emergency alerts, resource/support requests, notifications, password change.

### Donor
Money donation, campaign donation, food donation, orphan sponsorship, donation history, sponsorship list, food-delivery matches, campaigns, notifications, support tickets, password change.

### Volunteer
Own profile and skills, assigned tasks, task-status updates, campaigns, beneficiary registration, emergency SOS, food-shortage reporting, notifications, support tickets, password change.

### Guardian
Assigned beneficiary profiles, health information, education progress, family/home-visit records, elderly visits/fees/monthly summaries, orphan sponsorship/aid/personal needs, notifications, support tickets, password change.

### Beneficiary (4 per-type dashboards)
The beneficiary role routes to one of four specialized dashboards based on the beneficiary's `kind` field:

- **Generic Beneficiary** — Food aid requests, personal needs, general assistance history, health, education, care updates, emergency SOS, help requests, notifications, password change.
- **Elderly Beneficiary** — Care summaries, monthly fee bills and payment status, room/bed information, family visit schedule, health information, education progress, emergency SOS, help requests, notifications, password change.
- **Orphan Beneficiary** — Sponsorship details, financial aid (scholarship/stipend/tuition), personal needs requisitions, education progress, guardian information, health information, emergency SOS, help requests, notifications, password change.
- **Street Child Beneficiary** — Shelter admission and reintegration plan, addiction assessment and recovery progress, protection incidents, location mapping, health information, education progress, emergency SOS, help requests, notifications, password change.

Every menu option is connected to a real function. There are no decorative or empty menu items.

---

## 5. Functional Requirement Traceability

| FR | Requirement | Main implementation (file → functions) | Verified test evidence |
|---|---|---|---|
| FR-01 | Login & authentication | `auth.c`: `auth_login`, `auth_change_password`, `auth_require_admin`; `common.c`: `choose_role`, `hash_password` | Admin, NGO, donor, volunteer, guardian, beneficiary logins succeeded; wrong-role/wrong-password path prints generic failure; password changed twice and restored to `admin123` |
| FR-02 | Registration / unique IDs | `auth.c`: `create_user_account`, `auth_register_public`, `auth_add_user_by_admin`; `database.c`: `db_username_exists`, `next_id_from_records` | 18 public accounts + 1 admin-created NGO account; IDs 1–19 unique; duplicate username rejected by loop |
| FR-03 | Beneficiary profiles | `beneficiary.c`: `beneficiary_create_record`, `update_beneficiary`, `search_beneficiaries`, `beneficiary_list_all`, `beneficiary_view_record` | Created beneficiaries #1–#5; searched `Street`; updated needs of #2; guardian assigned |
| FR-04 | NGO & volunteer networking | `ngo.c`: `ngo_create_record`, `ngo_admin_menu`, `collaboration_add`, `ngo_collaboration_menu`; `volunteer.c`: `volunteer_create_for_user`, `volunteer_ngo_menu` | NGO #1 and #2 created; collaboration #1 (NGO 1 ↔ NGO 2); volunteer #1 linked to NGO #2; task shared |
| FR-05 | Help & support tickets | `communications.c`: `ticket_submit`, `ticket_view_my`, `ticket_admin_menu`, `ticket_update` | Ticket #1 submitted by beneficiary, resolved by admin with response; user notified |
| FR-06 | Donation & payment tracking | `donation.c`: `donation_add_record`, `donate_money`, `donate_to_campaign`, `donation_summary`, `donation_history_for_user`; `elderly.c`: `record_fee_payment` | Money, campaign, food, care-fee and sponsorship donations recorded; summary shows 12,500 BDT completed |
| FR-07 | Volunteers & campaigns | `volunteer.c`: `volunteer_create_for_user`, `campaign_create`, `assign_task`, `task_volunteer_menu`, `update_task_status`, `campaign_ngo_menu` | Campaigns #1–#2; tasks #1–#2 assigned; volunteer updated task #1 to In Progress; NGO created campaign #2 and task #2 |
| FR-08 | Health management | `health.c`: `create_or_update_health_profile`, `schedule_appointment`, `complete_appointment`, `health_view_beneficiary`, `print_visits` | Health profile #1, appointment #1 completed with prescription and follow-up; guardian access verified |
| FR-09 | Family & guardian management | `family.c`: `create_or_update_family`, `record_home_visit`, `send_guardian_notification`; `beneficiary.c`: `beneficiary_assign_guardian` | Family profile for #2 and #4; home visit #1; guardian #5 assigned and notified |
| FR-10 | Education & skills | `education.c`: `create_or_update_education`, `education_view_for_beneficiary`, `list_education` | Education record #1 for #2: Mirpur Primary School, Class 4, scholarship, computer training |
| FR-11 | Emergency SOS | `emergency.c`: `emergency_create_alert`, `emergency_self_menu`, `emergency_list_all`, `update_emergency` | Emergency #1 created by beneficiary; admins and NGOs notified; status changed to Responding |
| FR-12 | Notifications & reporting | `communications.c`: `notification_view_menu`, `notification_admin_menu`; `reports.c`: `system_statistics`, `generate_monthly_report`, `reports_activity_summary` | 31 notifications, 111 audit entries (107 at report time); monthly report generated at `data/reports/monthly_2026-11_20261110_203804.txt` |
| FR-13 | Street-child identification/mapping | `street_children.c`: `street_children_register`, `street_children_list`, `search_street_children`, `update_street_child` | Street child record #1 for beneficiary #2, location, photo path, date, risk level |
| FR-14 | Addiction & recovery | `street_children.c`: `addiction_assessment`, `view_addiction_records` | Addiction record #1: glue sniffing, assessment, counselling, In Progress |
| FR-15 | Shelter & reintegration | `street_children.c`: `shelter_admission`, `update_shelter_plan`, `view_shelter_records` | Shelter #1 Safe Home Mirpur; plan and follow-up updated; child status In Shelter |
| FR-16 | Child protection | `street_children.c`: `report_protection_incident`, `protection_menu` | Incident #1 High alert; admins/NGOs notified; legal aid updated, Under Review |
| FR-17 | Elderly care fees | `elderly.c`: `create_care_fee`, `record_fee_payment`, `view_dues`, `billing_menu`, `elderly_view_resident` | Bill #1 for 2026-11, 5,000 due, 3,000 paid → Partial; outstanding-dues view works |
| FR-18 | Family visit scheduling | `elderly.c`: `schedule_family_visit`, `approve_family_visit`, `view_family_visits` | Guardian requested visit #2; admin approved; visit #1 approved automatically |
| FR-19 | Monthly care summaries | `elderly.c`: `record_care_summary`, `view_care_summaries`, `view_care_summaries_for_beneficiary` | Summary #1 visible to guardian; health and well-being text recorded |
| FR-20 | Food shortage reporting | `hunger.c`: `hunger_report_shortage_for_current`, `shortage_menu`, `update_shortage` | Shortage #1 Mirpur Slum, 200 people, 120 kg, Critical → Fulfilled |
| FR-21 | Area-wise demand estimation | `hunger.c`: `estimate_area_demand`, `view_area_demands` | Demand #1 Mirpur, population 5,000, formula 0.5 kg/person → 2,500 kg |
| FR-22 | Ration distribution | `hunger.c`: `create_distribution`, `update_distribution_status`, `view_distributions` | Package PKG-001, 15 kg, recipient Rahim Uddin; stock deducted once; status Distributed |
| FR-23 | Expiry & wastage | `hunger.c`: `view_expiry_alerts`, `expiry_menu`, `change_stock` (`Waste`) | Expired item #3 detected; 2 kg recorded as wasted; alert reported 39 days expired |
| FR-24 | Donor-to-recipient matching | `hunger.c`: `create_food_match`, `update_food_match`, `view_food_matches`, `hunger_donor_food_matches_for_user` | Match #1 donor #3 → Mirpur Relief Camp, 10 kg, Delivered; donor can view it |
| FR-25 | Inventory & stock | `hunger.c`: `hunger_add_inventory_item`, `list_inventory`, `stock_in_out`, `change_stock`, `view_stock_moves` | Inventory #1–#3; stock in 20 kg; over-issue of 1,000 kg rejected with "Negative stock is not allowed" |
| FR-26 | Sponsor & guardian assignment | `donation.c`: `donation_sponsor_orphan`, `donation_view_sponsorships`; `orphan.c`: `assign_sponsor`; `beneficiary.c`: `beneficiary_assign_guardian` | Sponsorship #1 (admin) for orphan #4; sponsorship #2 (donor) for orphan #5; guardian #5 assigned to orphan #4 |
| FR-27 | Scholarship & stipend | `orphan.c`: `financial_aid_menu` (scholarship / stipend / tuition, payment status) | Financial aid #1: scholarship 1,500 BDT for orphan #4, Paid |
| FR-28 | Personal needs requisition | `orphan.c`: `personal_needs_menu` | Need #1: books, quantity 3, 900 BDT, status Fulfilled; guardian can view |

All 28 FRs have working code and were exercised through the real console menus. No FR is represented by pseudocode or an empty function.

---

## 6. Non-Functional Requirement Traceability

| NFR | Requirement | Implementation |
|---|---|---|
| NFR-01 | Usability | Consistent numbered menus, headings, `[OK]` / `[ERROR]` / `[WARNING]` messages, input retry prompts, separators and pause screens in `common.c` and `dashboards.c` |
| NFR-02 | Portability | Standard C11 only; Windows/Linux guards in `common.c` for `_mkdir`/`mkdir` and `cls`/`clear`; compiled with GCC on Windows and portable to Linux GCC |
| NFR-03 | Reliability | Binary load/save with temporary file + backup replacement, partial-record detection, storage warnings, immediate saves, `data/` auto-creation in `database.c` |
| NFR-04 | Maintainability | 20 source modules (19 domain/persistence modules with matching `.h` files plus `main.c`), `models.h` for all entities, static helpers, consistent naming, comments on non-obvious logic |
| NFR-05 | Data integrity | Unique IDs via `next_id_from_records`; duplicate username checks; `read_int`/`read_double` ranges; negative stock rejection; guarded role assignments; active-account checks |
| NFR-06 | Performance | Tables loaded once into memory; linear scans over in-memory arrays; per-table saves rather than rewriting everything on every action |

---

## 7. Test Cases (FR-01 to FR-28)

The following tests were executed against the real executable with scripted console input. "Actual" describes the observed result in the included dataset.

| # | Test steps | Expected result | Actual result |
|---|---|---|---|
| T01 | Start with empty `data/`; log in as `admin/admin123`; log out | Bootstrap admin works; dashboard opens | Passed |
| T02 | Register NGO, donor, volunteer, guardian, beneficiary; try duplicate username | Unique IDs; duplicate rejected | Passed (IDs 2–19) |
| T03 | Admin → Beneficiaries → Add / Search / Update | Record created, searched and updated | Passed (beneficiaries 1–5, search "Street", needs updated) |
| T04 | Admin → NGOs → create NGO #2; collaboration #1; NGO2 links volunteer and creates campaign/task | Collaboration and shared task work | Passed |
| T05 | Beneficiary → Submit help request; Admin → Tickets → resolve | Ticket status and response visible to user | Passed (ticket #1 Resolved) |
| T06 | Donor → money, campaign, food; admin → elderly fee payment | Donations recorded; summary correct | Passed (5 donations, 12,500 BDT) |
| T07 | Admin → campaign/task; Volunteer → update task | Campaign and task status updated | Passed (campaigns 1–2, tasks 1–2, task #1 In Progress) |
| T08 | Admin → Health → profile, appointment, complete visit | Profile, prescription and history stored | Passed (health #1, visit #1) |
| T09 | Admin → Family → profile + home visit; assign guardian | Family record and notification created | Passed (families #1–2, visit #1) |
| T10 | Admin → Education → create record | Enrollment, grades, scholarship, training stored | Passed (education #1) |
| T11 | Beneficiary → Emergency SOS; Admin → update status | Admins/NGOs notified; history kept | Passed (emergency #1 Responding) |
| T12 | Admin → Statistics / monthly report / activity | Report file generated with real totals | Passed (report file, 31 notifications, 111 activities) |
| T13 | Admin → Street Children → register, search, update | Identification record with photo path | Passed (record #1) |
| T14 | Admin → addiction assessment + history | Assessment, counselling, progress stored | Passed (record #1, In Progress) |
| T15 | Admin → shelter admission + follow-up | Shelter and reintegration plan stored | Passed (shelter #1) |
| T16 | Admin → protection incident + update | Alert sent; legal aid/status stored | Passed (incident #1) |
| T17 | Admin → elderly bill, payment, dues | Paid/partial status and due list correct | Passed (bill #1 Partial) |
| T18 | Guardian → request visit; Admin → approve | Pending then Approved | Passed (visit #2 Approved) |
| T19 | Admin → monthly care summary; Guardian → view | Guardian sees visible summary | Passed (summary #1) |
| T20 | Admin → report shortage; update to Fulfilled | Alert + history stored | Passed (shortage #1) |
| T21 | Admin → area demand estimation | Formula computes required kg | Passed (2,500 kg for 5,000 people) |
| T22 | Admin → create distribution (Distributed) | Stock deducted; status stored | Passed (PKG-001, 15 kg) |
| T23 | Admin → add expired item; view alerts; record wastage | Expired alert and wastage tracked | Passed (39 days expired, 2 kg waste) |
| T24 | Admin/Donor → food match Delivered | Match stored; stock deducted; donor sees match | Passed (match #1) |
| T25 | Admin → stock in; try over-issue | Stock increases; negative stock rejected | Passed (`Insufficient stock. Negative stock is not allowed.`) |
| T26 | Admin → assign sponsor; Donor → sponsor orphan; view sponsorships | Two sponsorship relationships with guardian links | Passed (sponsorships #1–#2) |
| T27 | Admin → financial aid (scholarship/stipend/tuition) | Aid and payment status stored | Passed (aid #1 Paid) |
| T28 | Admin → personal needs; update to Fulfilled | Category, quantity, cost, status stored | Passed (need #1 Fulfilled) |

Additional checks:

- Wrong password and wrong role produce the same generic message and do not log in.
- Deactivated accounts cannot log in.
- The last active administrator cannot be demoted or deactivated.
- A username with spaces or fewer than 3 characters is rejected.
- Password must be at least 6 characters and confirmed.
- Dates must be real calendar dates (`YYYY-MM-DD`); months must be `YYYY-MM`.
- Donation and inventory amounts cannot be negative.
- A distribution or food match cannot exceed available stock.
- A second active sponsorship for the same orphan is rejected.
- Duplicate package codes are rejected.
- Duplicate monthly care fee or monthly care summary for the same resident/month is rejected.
- A non-guardian cannot view or schedule visits for an unassigned resident through the guardian menu.

---

## 8. Sample Console Output

### Main menu

```
================================================================
                 A HOPE OF HUMANITY
       Unified NGO Management System (C11 Console)
     Pothoshishu | Biddhashrom | Hunger | Etim | Community
================================================================
  MAIN MENU
  1. Login
  2. Register
  3. About Project
  4. Help
  5. Exit
```

### Administrator dashboard

```
================================================================
  ADMINISTRATOR DASHBOARD
================================================================
  User: System Administrator | Role: Administrator | User ID: 1
  Unread notifications: 15
   1. Manage users
   2. Manage NGOs & collaborations
   3. Manage beneficiary profiles
   4. Manage volunteers, campaigns & tasks
   5. Manage donations & sponsorships
   6. Centralized health management
   7. Family & guardian management
   8. Education & skill training
   9. Emergency alerts
  10. Support tickets
  11. Street children care module
  12. Elderly care module
  13. Hunger relief module
  14. Orphans care module
  15. Reports, statistics & analytics
  16. Notifications hub
  17. Change my password
   0. Logout
```

### Beneficiary list

```
================================================================
  All Beneficiaries
================================================================
  ID    Name                      Age   Type             Status           Location
  ------------------------------------------------------------
  1     Rahim Uddin               11    General          Active           Mirpur, Dhaka
  2     Street Child A            9     Street Child     Active           Mirpur Bus Stand, Dhaka
  3     Elderly A                 78    Elderly          Active           Old Dhaka
  4     Orphan A                  9     Orphan           Active           Gazipur
  5     Orphan B                  7     Orphan           Active           Cumilla
```

### Stock protection

```
  Quantity (kg): 1000
  Note / reason: Test over-issue
  [ERROR] Insufficient stock. Negative stock is not allowed.
```

### Monthly report (actual generated file)

```
A HOPE OF HUMANITY
Monthly Progress Report: 2026-11
Generated: 20261110_203804
==================================================

COMMUNITY & USERS
  New user accounts: 19
  New beneficiary profiles: 5
  Total registered users: 19
  Total beneficiary profiles: 5
  NGOs: 2 | Volunteers: 5 | Campaigns: 2

DONATIONS
  Completed donations this month: 5
  Monetary value this month: 12500.00 BDT
  Food/other quantity this month: 40.00
  Active sponsorship relationships: 2

RELIEF & CARE
  Ration distributions: 1 (15.00 kg)
  Food stock remaining: 138.00 kg
  Elderly monthly care summaries: 1
  Orphan financial-aid payments: 1 (1500.00 BDT)
  Personal needs fulfilled: 1

SAFETY & SUPPORT
  New emergency alerts: 1
  Total emergency records: 1
  Support tickets: 1
  Street children records: 1
  Child protection incidents: 1

SYSTEM ACTIVITY
  Audit/activity entries this month: 107
  Total stored notifications: 31

END OF REPORT
```

---

## 9. Important Functions Explained in Bangla

**সাধারণ নির্দেশনা:** নিচের ব্যাখ্যায় কোডের নাম, ফাইলনাম ও টেকনিক্যাল টার্ম ইংরেজিতেই রাখা হয়েছে।

### `main()` — `main.c`

প্রোগ্রামের শুরুতে `data/` ফোল্ডার তৈরি করে, সব ডেটা ফাইল load করে, প্রয়োজনে প্রথম `admin` অ্যাকাউন্ট তৈরি করে, তারপর main menu চালায়। `5` চাপলে loop শেষ হয় এবং `db_save_all()` দিয়ে সব ডেটা সংরক্ষণ করে।

### `db_load_all()` / `db_save_all()` — `database.c`

`db_load_all()` প্রতিটি `.dat` ফাইল থেকে fixed-size record পড়ে memory-তে রাখে। ফাইল না থাকলে সেটাকে empty table ধরে। `db_save_all()` প্রতিটি table আলাদাভাবে সংরক্ষণ করে। প্রতিটি save প্রথমে temporary file-এ লেখে, আগের ফাইলের backup রাখে, তারপর নতুন ফাইল সক্রিয় করে—তাই লেখার মাঝপথে সমস্যা হলে পুরোনো ডেটা নষ্ট হওয়ার ঝুঁকি কমে।

### `hash_password()` — `common.c`

Username + salt + password মিলিয়ে salted FNV-1a hash তৈরি করে। Password কখনো plain text-এ সংরক্ষণ করা হয় না। শুধু standard C ব্যবহার করা হয়েছে বলে এটি production-grade cryptography নয়—এটি শেখার প্রকল্পের জন্য যথেষ্ট, বাস্তব সিস্টেমে bcrypt/Argon2 ব্যবহার করা উচিত।

### `auth_login()` — `auth.c`

Role, username ও password যাচাই করে। Username না থাকলে, hash না মিললে, role না মিললে একই generic error দেয়—যাতে কোনটি ভুল হয়েছে তা attacker বুঝতে না পারে। সফল হলে `g_session` সেট করে এবং dashboard খোলে। তিনবার ব্যর্থ হলে main menu-তে ফিরে যায়।

### `create_user_account()` — `auth.c`

নতুন user তৈরি করে: username duplicate check, password length/match check, unique ID তৈরি, salt+hash সংরক্ষণ, তারপর role অনুযায়ী NGO / volunteer / beneficiary profile তৈরি করে। Admin role শুধু admin তৈরি করতে পারে; public registration-এ admin role বন্ধ।

### `beneficiary_create_record()` — `beneficiary.c`

Beneficiary-এর নাম, বয়স, লিঙ্গ, ধরন, ঠিকানা, প্রয়োজন ও guardian সংরক্ষণ করে। Guardian ID দিলে যাচাই করে যে এটি সক্রিয় Guardian role; সফল হলে guardian-কে notification পাঠায়। ID তৈরি হয় `next_id_from_records()` দিয়ে, তাই duplicate ID হয় না।

### `beneficiary_assign_guardian()` — `beneficiary.c`

Beneficiary-এর সাথে guardian user যুক্ত করে, family profile তৈরি/আপডেট করে, guardian-কে in-system notification দেয় এবং activity log লেখে। Guardian role ও active status যাচাই করা হয়।

### `campaign_create()` / `assign_task()` — `volunteer.c`

NGO বা admin fundraising campaign তৈরি করতে পারে। `assign_task()` campaign ও volunteer যাচাই করে, task তৈরি করে, volunteer-কে notification পাঠায়। NGO হলে নিজের campaign ছাড়া অন্য campaign-এ task দিতে পারে না।

### `health_staff_menu()` — `health.c`

Health profile, doctor appointment, prescription ও follow-up একজায়গায় রাখে। Appointment সম্পন্ন হলে diagnosis, prescription ও next follow-up সংরক্ষণ হয় এবং guardian-কে notification যায়।

### `emergency_create_alert()` — `emergency.c`

Emergency/SOS রেকর্ড তৈরি করে, সব admin এবং সব সক্রিয় NGO-কে in-system alert পাঠায়, এবং activity log লেখে। Admin পরে status `Open → Responding → Resolved/Closed` করতে পারে।

### `ticket_submit()` / `ticket_update()` — `communications.c`

User support ticket জমা করে; admin ticket দেখে status ও response দেয়; response user-এর notification-এ যায়। Ticket history সংরক্ষিত থাকে।

### `generate_monthly_report()` — `reports.c`

নির্দিষ্ট মাসের নতুন user, beneficiary, donation, distribution, elderly summary, orphan aid, emergency, ticket ও activity গণনা করে `data/reports/`-এ text report লেখে। Report তৈরির আগে `valid_month()` দিয়ে মাস যাচাই করে।

### `street_children_register()` — `street_children.c`

প্রথমে beneficiary profile তৈরি করে, তারপর street-child mapping (location, photo path, identification date, risk level) সংরক্ষণ করে। Photo শুধু file path হিসেবে রাখা হয়; console-এ ছবি দেখানো হয় না।

### `addiction_assessment()` / `shelter_admission()` / `report_protection_incident()`

FR-14-এ substance, assessment, counselling ও recovery progress রাখে। FR-15-এ shelter, admission date, reintegration plan ও follow-up রাখে। FR-16-এ incident, legal aid ও alert level রাখে এবং admin/NGO-কে safety alert পাঠায়।

### `create_care_fee()` / `record_fee_payment()` — `elderly.c`

মাসিক residential fee bill তৈরি করে। Payment দিলে due/paid হিসাব আপডেট হয়; সম্পূর্ণ হলে `Paid`, আংশিক হলে `Partial`। Payment একটি donation record হিসেবেও সংরক্ষিত হয়। একই resident-এর একই মাসে duplicate bill তৈরি হতে দেয় না।

### `schedule_family_visit()` / `approve_family_visit()` — `elderly.c`

Guardian visit request করলে status `Pending` থাকে; admin approve/reject করে। Admin নিজে schedule করলে সরাসরি `Approved` হয়। Visit history সংরক্ষিত থাকে।

### `hunger_report_shortage_for_current()` — `hunger.c`

Area, description, urgency, affected people ও required kg সংরক্ষণ করে; admin ও NGO-কে alert পাঠায়। FR-21-এ জনসংখ্যা × 0.5 kg formula দিয়ে চাহিদা হিসাব করা যায়, অথবা নিজের value দেওয়া যায়।

### `change_stock()` — `hunger.c`

Stock in/out/waste সামলায়। Stock out করার আগে available quantity যাচাই করে; বেশি quantity দিলে `Negative stock is not allowed` error দেয়। সফল হলে stock movement log লেখে। FR-22 distribution এবং FR-24 delivery-ও এই function দিয়েই stock কমায়।

### `create_distribution()` / `create_food_match()`

Ration package তৈরি করে beneficiary/area-তে assign করে; status `Distributed` হলে stock কমে। Food donor-কে relief camp/area-এর সাথে match করে; status `Delivered` হলে stock কমে। একই distribution দুইবার stock কমায় না—শুধু status transition-এ একবার।

### `donation_sponsor_orphan()` / `assign_sponsor()` — `donation.c`, `orphan.c`

Donor বা admin একজন orphan-এর sponsor assign করে। এক orphan-এর একটির বেশি active sponsorship হতে দেয় না। প্রথম মাসের payment donation history-তে যায় এবং guardian/admin notification পায়।

### `financial_aid_menu()` / `personal_needs_menu()` — `orphan.c`

Scholarship, stipend ও tuition payment আলাদা type হিসেবে রাখে, paid/pending status সহ। Personal needs-এ clothing, books, personal care ও other category, quantity, estimated cost এবং fulfillment status রাখে।

### `notification_view_menu()` — `communications.c`

প্রতিটি user শুধু নিজের notification দেখে। "Mark all as read" শুধু নিজের record-এ কাজ করে, কারণ প্রতিটি recipient-এর জন্য আলাদা notification row তৈরি হয়।

---

## 10. Data Integrity Rules

- Record IDs are generated from the current maximum ID, so they are unique within a table.
- Usernames are case-insensitively unique.
- Only active Guardian accounts can be assigned as guardians.
- Only active Donor accounts can be assigned as sponsors in the admin flow.
- A beneficiary user can have only one beneficiary profile.
- A user can have only one NGO or volunteer profile.
- One orphan can have only one active sponsorship.
- One elderly resident can have only one fee bill and one care summary per month.
- Package codes are unique.
- Amounts and quantities reject negative values at input and again at record creation.
- Stock cannot go below zero.
- The last active administrator cannot be demoted or deactivated.
- Dates are validated as real calendar dates, including leap years.
- Files are written through a temporary file and backup replacement.

---

## 11. Practical Limitations

These are honest implementation limits, not hidden failures.

1. **Offline payments only.** There is no payment gateway, card processing, mobile banking API, or online transaction verification. Donations and fees are manually recorded.
2. **Password security is educational.** Salted FNV-1a is used because only standard C libraries are allowed. It is not suitable for production; use a vetted password-hashing library in a real deployment.
3. **Photos are paths only.** The system stores a photo file path string; it does not display or validate image content.
4. **Single-process, single-user console.** There is no client/server mode, network synchronization, locking, or concurrent multi-user access. SQLite or a server database would be needed for that.
5. **No real transactions across files.** A logical operation may touch multiple tables. Each table save is atomic, but a failure between two saves can leave a partial operation; the program prints a warning.
6. **Fixed capacities and linear search.** Each table has a compile-time maximum in `models.h`; searching is linear over the in-memory array. This is appropriate for a university project but not for millions of rows.
7. **No GPS/geospatial matching.** FR-24 matches a donor to a manually chosen area/relief camp, not by automatic distance calculation.
8. **No email/SMS.** Notifications are in-system only. No external messaging provider is integrated.
9. **Status-based lifecycle instead of hard deletes.** Most records are closed/cancelled rather than physically deleted, which preserves history. User accounts can be deactivated.
10. **Bootstrap password.** The first-run `admin/admin123` must be changed immediately. The program cannot force a password change on first login without adding a separate policy flag.
11. **Single currency.** Amounts are treated as BDT; no multi-currency conversion.
12. **Report format.** Monthly reports are plain text; there is no PDF/Excel export.

---

## 12. Resetting the Demo Data

Stop the program first.

Windows:

```bat
Remove-Item data\* -Recurse -Force
```

Linux:

```bash
rm -rf data/*
```

Then run the executable again. It recreates `data/` tables and the bootstrap administrator.

If you only want to keep the current demo dataset, do not delete anything. The included data was created through the actual menus and contains:

- 19 users, 2 NGOs, 5 volunteers
- 5 beneficiaries (General, Street Child, Elderly, 2 Orphans)
- 2 campaigns, 2 tasks, 1 collaboration
- 5 donations, 2 sponsorships
- 3 inventory items, 1 distribution, 1 food match, 1 shortage, 1 area demand
- 1 street-child record, 1 addiction record, 1 shelter, 1 protection incident
- 1 elderly profile, 1 care fee, 2 family visits, 1 care summary
- 1 health profile, 1 medical visit, 1 education record, 2 family profiles, 1 home visit
- 1 ticket, 1 emergency, 31 notifications, 111 audit entries
- 1 monthly report file

---

## 13. Build Verification

The final source compiles cleanly with:

```bash
gcc -std=c11 -Wall -Wextra -I. *.c -o A_Hope_of_Humanity
```

No warnings, no errors, no C++ features, no external dependencies.

---

## 14. AI Model Setup (Optional)

The project includes `ai/llama.cpp` as a **git submodule** for local LLM inference. The model weights are **not** committed (they are ~469 MB and excluded by `.gitignore`).

### Initialize the submodule

After cloning the repository:

```bash
git submodule update --init
```

This downloads the llama.cpp source (~1.7 GB when built) into `ai/llama.cpp/`.

### Download a model

You need a GGUF-format model file. Recommended options:

| Model | Size | Download |
|-------|------|----------|
| **Llama 3.2 3B Instruct (Q4_K_M)** | ~2 GB | `huggingface.co/bartowski/Llama-3.2-3B-Instruct-GGUF/resolve/main/Llama-3.2-3B-Instruct-Q4_K_M.gguf` |
| **Llama 3.2 1B Instruct (Q4_K_M)** | ~800 MB | `huggingface.co/bartowski/Llama-3.2-1B-Instruct-GGUF/resolve/main/Llama-3.2-1B-Instruct-Q4_K_M.gguf` |
| **Gemma 2 2B Instruct (Q4_K_M)** | ~1.4 GB | `huggingface.co/bartowski/gemma-2-2b-it-GGUF/resolve/main/gemma-2-2b-it-Q4_K_M.gguf` |

Place the downloaded `.gguf` file in:

```
ai/models/
```

Create the folder if it doesn't exist:

```bash
mkdir -p ai/models
# then copy/move your .gguf file there
```

### Build llama.cpp (Windows)

```bash
cd ai/llama.cpp
mkdir build
cd build
cmake .. -DGGML_BACKEND=CPU
cmake --build . --config Release
```

The main executable will be at `ai/llama.cpp/build/bin/Release/llama-cli.exe` (or `llama-cli` on Linux).

### Build llama.cpp (Linux)

```bash
cd ai/llama.cpp
mkdir build && cd build
cmake .. -DGGML_BACKEND=CPU
cmake --build . -j
```

### Run inference

```bash
# From project root
./ai/llama.cpp/build/bin/llama-cli -m ai/models/YOUR_MODEL.gguf -p "Your prompt here"
```

> **Note:** The AI integration is optional and not required for the core NGO management system. The C application runs completely independently.

---

*Project: A Hope of Humanity — Unified NGO Management System. Standard C11 console application.*