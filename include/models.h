#ifndef HOSPITAL_INCLUDE_MODELS_H
#define HOSPITAL_INCLUDE_MODELS_H
#include <stdbool.h>
#include "constants.h"
typedef enum
{
    OUTPATIENT,
    ADMITTED,
    DISCHARGED
} PatientStatus;
typedef enum
{
    SCHEDULED,
    CANCELLED,
    COMPLETED
} AppointmentStatus;
typedef struct
{
    char id[TEXT], name[TEXT], dob[11], gender[TEXT], phone[TEXT];
    char address[LONG_TEXT], blood[TEXT], allergies[LONG_TEXT], emergency[TEXT];
    int insurance, status, removed;
} Patient;
typedef struct
{
    char id[TEXT], name[TEXT];
    int specialization;
    double fee;
    unsigned days;
    int removed;
} Doctor;
typedef struct
{
    char id[TEXT], patient[TEXT], doctor[TEXT], date[11];
    int hour, status;
    double fee;
    int billed;
} Appointment;
typedef struct
{
    char id[TEXT], appointment[TEXT], patient[TEXT], symptoms[LONG_TEXT], diagnosis[TEXT];
    char prescriptions[LONG_TEXT], followup[11];
} Medical;
typedef struct
{
    char id[TEXT], patient[TEXT], admitted[11], discharged[11];
    int ward, bed, days, billed;
} Admission;
typedef struct
{
    char id[TEXT], patient[TEXT];
    double consultation, bed, medicine, laboratory;
    double coverage, discount;
    int insurance, paid;
    char reason[TEXT];
} Bill;
typedef struct
{
    char timestamp[20], patient[TEXT], doctor[TEXT], operation[LONG_TEXT];
} History;
/* Fixed arrays keep file formats and ownership easy to explain. Counts never reuse IDs. */
typedef struct
{
    unsigned np, nd, na, nm, ni, nb, nh;
    Patient patients[MAX_RECORDS];
    Doctor doctors[MAX_RECORDS];
    Appointment appointments[MAX_RECORDS];
    Medical medical[MAX_RECORDS];
    Admission admissions[MAX_RECORDS];
    Bill bills[MAX_RECORDS];
    History history[MAX_HISTORY];
} Store;
#endif
