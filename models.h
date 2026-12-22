#ifndef MODELS_H
#define MODELS_H

#include "common.h"

#define MAX_USERS 500
#define MAX_BENEFICIARIES 1000
#define MAX_NGOS 200
#define MAX_VOLUNTEERS 300
#define MAX_CAMPAIGNS 200
#define MAX_TASKS 1000
#define MAX_COLLABORATIONS 200
#define MAX_TICKETS 1000
#define MAX_DONATIONS 3000
#define MAX_HEALTH_PROFILES 1000
#define MAX_MEDICAL_VISITS 3000
#define MAX_FAMILIES 1000
#define MAX_HOME_VISITS 2000
#define MAX_EDUCATION 1000
#define MAX_EMERGENCIES 1000
#define MAX_NOTIFICATIONS 4000
#define MAX_ACTIVITIES 5000
#define MAX_STREET_CHILDREN 1000
#define MAX_ADDICTION_RECORDS 3000
#define MAX_SHELTERS 1000
#define MAX_PROTECTION 1000
#define MAX_ELDERLY 1000
#define MAX_CARE_FEES 5000
#define MAX_FAMILY_VISITS 2000
#define MAX_CARE_SUMMARIES 2000
#define MAX_SHORTAGES 1000
#define MAX_AREA_DEMANDS 1000
#define MAX_INVENTORY 1000
#define MAX_STOCK_MOVES 5000
#define MAX_DISTRIBUTIONS 2000
#define MAX_FOOD_MATCHES 1000
#define MAX_SPONSORSHIPS 1000
#define MAX_FINANCIAL_AID 3000
#define MAX_PERSONAL_NEEDS 2000

typedef struct {
    int id;
    char username[50];
    char salt[17];
    char passwordHash[17];
    Role role;
    char fullName[100];
    char phone[30];
    char email[100];
    char address[150];
    int active;
    char createdAt[11];
} User;

typedef struct {
    int id;
    int userID;
    char name[100];
    int age;
    char gender[16];
    char type[40];
    int guardianUserID;
    char location[150];
    char needs[300];
    char status[30];
    char createdAt[11];
} Beneficiary;

typedef struct {
    int id;
    char name[120];
    int leaderUserID;
    char contact[30];
    char address[200];
    char focusArea[120];
    char status[20];
    char createdAt[11];
} NGO;

typedef struct {
    int id;
    int userID;
    int ngoID;
    char skills[200];
    char availability[100];
    char status[20];
    char joinedDate[11];
} Volunteer;

typedef struct {
    int id;
    char name[120];
    int ngoID;
    char description[300];
    double targetAmount;
    double raisedAmount;
    char startDate[11];
    char endDate[11];
    char status[20];
} Campaign;

typedef struct {
    int id;
    int campaignID;
    int volunteerID;
    char description[300];
    char dueDate[11];
    char status[20];
    char updatedAt[20];
} Task;

typedef struct {
    int id;
    int ngoAID;
    int ngoBID;
    char purpose[300];
    char status[20];
    char date[11];
} Collaboration;

typedef struct {
    int id;
    int userID;
    char subject[120];
    char description[600];
    char status[20];
    char response[600];
    char createdAt[20];
    char updatedAt[20];
} Ticket;

typedef struct {
    int id;
    int donorUserID;
    char kind[40];
    double amount;
    double quantity;
    char item[100];
    int targetBeneficiaryID;
    int ngoID;
    int campaignID;
    char date[11];
    char status[20];
    char note[200];
} Donation;

typedef struct {
    int id;
    int beneficiaryID;
    char bloodGroup[10];
    char conditions[250];
    char allergies[250];
    char medications[250];
    char updatedAt[20];
} HealthProfile;

typedef struct {
    int id;
    int beneficiaryID;
    char doctor[100];
    char visitDate[11];
    char scheduledTime[10];
    char diagnosis[250];
    char prescription[300];
    char nextFollowUp[11];
    char status[20];
} MedicalVisit;

typedef struct {
    int id;
    int beneficiaryID;
    char background[400];
    int guardianUserID;
    char homeAddress[200];
    char contact[30];
    char updatedAt[20];
} FamilyProfile;

typedef struct {
    int id;
    int beneficiaryID;
    char visitorName[100];
    char visitDate[11];
    char notes[400];
    char nextVisitDate[11];
} HomeVisit;

typedef struct {
    int id;
    int beneficiaryID;
    char institution[150];
    char enrollmentStatus[30];
    char grade[30];
    char year[10];
    char scholarshipInfo[200];
    char vocationalProgram[150];
    char progress[200];
    char updatedAt[20];
} EducationRecord;

typedef struct {
    int id;
    int reportedBy;
    char type[60];
    char location[150];
    char description[400];
    char severity[20];
    char status[20];
    char createdAt[20];
    char updatedAt[20];
} Emergency;

typedef struct {
    int id;
    int userID;
    char title[120];
    char message[500];
    char createdAt[20];
    int isRead;
} Notification;

typedef struct {
    int id;
    int userID;
    char module[50];
    char action[120];
    char details[300];
    char createdAt[20];
} ActivityLog;

typedef struct {
    int id;
    int beneficiaryID;
    char location[150];
    char photoPath[200];
    char identifiedDate[11];
    char riskLevel[20];
    char notes[300];
    char status[20];
} StreetChild;

typedef struct {
    int id;
    int streetChildID;
    char substance[100];
    char assessment[300];
    char counseling[300];
    char progress[40];
    char recordDate[11];
} AddictionRecord;

typedef struct {
    int id;
    int streetChildID;
    char shelterName[150];
    char admissionDate[11];
    char plan[400];
    char followUp[300];
    char status[30];
    char updatedAt[20];
} ShelterRecord;

typedef struct {
    int id;
    int streetChildID;
    char incident[400];
    char legalAid[300];
    char alertLevel[20];
    char status[30];
    char reportedDate[11];
    char updatedAt[20];
} ProtectionIncident;

typedef struct {
    int id;
    int beneficiaryID;
    char roomNo[20];
    double monthlyFee;
    char careNotes[400];
    char updatedAt[20];
} ElderlyProfile;

typedef struct {
    int id;
    int elderlyID;
    char month[8];
    double amountDue;
    double amountPaid;
    char status[20];
    char paymentDate[11];
} CareFee;

typedef struct {
    int id;
    int elderlyID;
    char visitorName[100];
    char visitorPhone[30];
    char visitDate[11];
    char status[20];
    char notes[250];
    int approvedBy;
} FamilyVisit;

typedef struct {
    int id;
    int elderlyID;
    char month[8];
    char healthUpdate[400];
    char wellbeing[400];
    int visibleToGuardian;
    char createdAt[20];
} CareSummary;

typedef struct {
    int id;
    int reportedBy;
    char area[150];
    char description[300];
    char urgency[20];
    int peopleAffected;
    double requiredKg;
    char status[20];
    char reportedDate[11];
} FoodShortage;

typedef struct {
    int id;
    char area[150];
    int population;
    double requiredKg;
    char month[8];
    char notes[200];
    char createdAt[20];
} AreaDemand;

typedef struct {
    int id;
    char name[100];
    char category[50];
    double quantityKg;
    char expiryDate[11];
    char warehouse[100];
    double wastedKg;
    char updatedAt[20];
} InventoryItem;

typedef struct {
    int id;
    int itemID;
    char type[10];
    double quantityKg;
    char date[11];
    char note[200];
} StockMove;

typedef struct {
    int id;
    char packageCode[50];
    int itemID;
    char contents[300];
    double quantityKg;
    char area[150];
    char recipientName[100];
    int beneficiaryID;
    char distributedDate[11];
    char status[20];
} RationDistribution;

typedef struct {
    int id;
    int donorUserID;
    int inventoryItemID;
    char area[150];
    double quantityKg;
    char deliveryStatus[20];
    char date[11];
    char note[200];
} FoodMatch;

typedef struct {
    int id;
    int donorUserID;
    int orphanID;
    double monthlyAmount;
    char startDate[11];
    char status[20];
} Sponsorship;

typedef struct {
    int id;
    int orphanID;
    char aidType[30];
    double amount;
    char period[20];
    char aidDate[11];
    char status[20];
    char note[200];
} FinancialAid;

typedef struct {
    int id;
    int orphanID;
    char category[50];
    char description[300];
    int quantity;
    double estimatedCost;
    char status[20];
    char requestDate[11];
    char updatedAt[20];
} PersonalNeed;

typedef struct {
    User users[MAX_USERS]; int usersCount;
    Beneficiary beneficiaries[MAX_BENEFICIARIES]; int beneficiariesCount;
    NGO ngos[MAX_NGOS]; int ngosCount;
    Volunteer volunteers[MAX_VOLUNTEERS]; int volunteersCount;
    Campaign campaigns[MAX_CAMPAIGNS]; int campaignsCount;
    Task tasks[MAX_TASKS]; int tasksCount;
    Collaboration collaborations[MAX_COLLABORATIONS]; int collaborationsCount;
    Ticket tickets[MAX_TICKETS]; int ticketsCount;
    Donation donations[MAX_DONATIONS]; int donationsCount;
    HealthProfile healthProfiles[MAX_HEALTH_PROFILES]; int healthProfilesCount;
    MedicalVisit medicalVisits[MAX_MEDICAL_VISITS]; int medicalVisitsCount;
    FamilyProfile families[MAX_FAMILIES]; int familiesCount;
    HomeVisit homeVisits[MAX_HOME_VISITS]; int homeVisitsCount;
    EducationRecord educationRecords[MAX_EDUCATION]; int educationRecordsCount;
    Emergency emergencies[MAX_EMERGENCIES]; int emergenciesCount;
    Notification notifications[MAX_NOTIFICATIONS]; int notificationsCount;
    ActivityLog activities[MAX_ACTIVITIES]; int activitiesCount;
    StreetChild streetChildren[MAX_STREET_CHILDREN]; int streetChildrenCount;
    AddictionRecord addictionRecords[MAX_ADDICTION_RECORDS]; int addictionRecordsCount;
    ShelterRecord shelters[MAX_SHELTERS]; int sheltersCount;
    ProtectionIncident protectionIncidents[MAX_PROTECTION]; int protectionIncidentsCount;
    ElderlyProfile elderlyProfiles[MAX_ELDERLY]; int elderlyProfilesCount;
    CareFee careFees[MAX_CARE_FEES]; int careFeesCount;
    FamilyVisit familyVisits[MAX_FAMILY_VISITS]; int familyVisitsCount;
    CareSummary careSummaries[MAX_CARE_SUMMARIES]; int careSummariesCount;
    FoodShortage foodShortages[MAX_SHORTAGES]; int foodShortagesCount;
    AreaDemand areaDemands[MAX_AREA_DEMANDS]; int areaDemandsCount;
    InventoryItem inventory[MAX_INVENTORY]; int inventoryCount;
    StockMove stockMoves[MAX_STOCK_MOVES]; int stockMovesCount;
    RationDistribution distributions[MAX_DISTRIBUTIONS]; int distributionsCount;
    FoodMatch foodMatches[MAX_FOOD_MATCHES]; int foodMatchesCount;
    Sponsorship sponsorships[MAX_SPONSORSHIPS]; int sponsorshipsCount;
    FinancialAid financialAid[MAX_FINANCIAL_AID]; int financialAidCount;
    PersonalNeed personalNeeds[MAX_PERSONAL_NEEDS]; int personalNeedsCount;
} Database;

extern Database g_db;

#endif
