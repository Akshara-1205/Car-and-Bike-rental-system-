#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_VEHICLES 100
#define NAME_LEN 60
#define FILE_NAME "vehicles.txt"
#define FINE_PER_DAY 50.0

typedef struct {
    int id;
    char name[NAME_LEN];
    double ratePerDay;
    int rented;
    char renter[NAME_LEN];
    int dueDay, dueMonth, dueYear;
    double deposit;
} Vehicle;

Vehicle vehicles[MAX_VEHICLES];
int vehicleCount = 0;

/* Convert a Gregorian date to a day number for date comparisons. */
long dateNumber(int day, int month, int year) {
    int a = (14 - month) / 12;
    int y = year + 4800 - a;
    int m = month + 12 * a - 3;

    return day + (153 * m + 2) / 5 + 365L * y
           + y / 4 - y / 100 + y / 400 - 32045;
}

int validDate(int day, int month, int year) {
    if (year < 1 || month < 1 || month > 12 || day < 1)
        return 0;

    int monthDays[] = {31, 28, 31, 30, 31, 30,
                       31, 31, 30, 31, 30, 31};

    int leap = (year % 400 == 0) ||
               (year % 4 == 0 && year % 100 != 0);

    if (leap)
        monthDays[1] = 29;

    return day <= monthDays[month - 1];
}

void loadVehicles(void) {
    FILE *file = fopen(FILE_NAME, "r");
    if (file == NULL)
        return;

    while (vehicleCount < MAX_VEHICLES &&
           fscanf(file, "%d|%59[^|]|%lf|%d|%59[^|]|%d|%d|%d|%lf\n",
                  &vehicles[vehicleCount].id,
                  vehicles[vehicleCount].name,
                  &vehicles[vehicleCount].ratePerDay,
                  &vehicles[vehicleCount].rented,
                  vehicles[vehicleCount].renter,
                  &vehicles[vehicleCount].dueDay,
                  &vehicles[vehicleCount].dueMonth,
                  &vehicles[vehicleCount].dueYear,
                  &vehicles[vehicleCount].deposit) == 9) {
        vehicleCount++;
    }

    fclose(file);
}

void saveVehicles(void) {
    FILE *file = fopen(FILE_NAME, "w");
    if (file == NULL) {
        printf("Error: could not save data to %s.\n", FILE_NAME);
        return;
    }

    for (int i = 0; i < vehicleCount; i++) {
        fprintf(file, "%d|%s|%.2f|%d|%s|%d|%d|%d|%.2f\n",
                vehicles[i].id,
                vehicles[i].name,
                vehicles[i].ratePerDay,
                vehicles[i].rented,
                vehicles[i].renter,
                vehicles[i].dueDay,
                vehicles[i].dueMonth,
                vehicles[i].dueYear,
                vehicles[i].deposit);
    }

    fclose(file);
}

int findVehicle(int id) {
    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].id == id)
            return i;
    }
    return -1;
}

void addVehicle(void) {
    if (vehicleCount >= MAX_VEHICLES) {
        printf("Vehicle storage is full.\n");
        return;
    }

    Vehicle v = {0};

    printf("Enter vehicle ID: ");
    if (scanf("%d", &v.id) != 1) {
        printf("Invalid ID.\n");
        return;
    }

    if (findVehicle(v.id) != -1) {
        printf("That ID is already in use.\n");
        return;
    }

    printf("Enter vehicle name (no | character): ");
    scanf(" %59[^\n]", v.name);

    printf("Enter rental rate per day: ");
    if (scanf("%lf", &v.ratePerDay) != 1 || v.ratePerDay < 0) {
        printf("Invalid rental rate.\n");
        return;
    }

    strcpy(v.renter, "-");
    vehicles[vehicleCount++] = v;
    saveVehicles();

    printf("Vehicle added.\n");
}

void listVehicles(void) {
    if (vehicleCount == 0) {
        printf("No vehicles are stored yet.\n");
        return;
    }

    printf("\n%-6s %-24s %-12s %-12s\n",
           "ID", "Vehicle", "Rate/day", "Status");
    printf("----------------------------------------------------------\n");

    for (int i = 0; i < vehicleCount; i++) {
        printf("%-6d %-24s $%-11.2f %s",
               vehicles[i].id,
               vehicles[i].name,
               vehicles[i].ratePerDay,
               vehicles[i].rented ? "RENTED" : "Available");

        if (vehicles[i].rented) {
            printf(" (due %02d-%02d-%04d; renter: %s)",
                   vehicles[i].dueDay,
                   vehicles[i].dueMonth,
                   vehicles[i].dueYear,
                   vehicles[i].renter);
        }
        printf("\n");
    }
}

void rentVehicle(void) {
    int id, days, depositDays;
    char renter[NAME_LEN];
    int day, month, year;

    printf("Enter vehicle ID to rent: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        return;
    }

    int index = findVehicle(id);
    if (index == -1) {
        printf("Vehicle not found.\n");
        return;
    }
    if (vehicles[index].rented) {
        printf("That vehicle is already rented.\n");
        return;
    }

    printf("Enter renter name: ");
    scanf(" %59[^\n]", renter);

    printf("Enter rental duration in days: ");
    if (scanf("%d", &days) != 1 || days <= 0) {
        printf("Duration must be a positive number of days.\n");
        return;
    }

    printf("Enter today's date (DD MM YYYY): ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 ||
        !validDate(day, month, year)) {
        printf("Invalid date.\n");
        return;
    }

    printf("Enter deposit amount: ");
    if (scanf("%d", &depositDays) != 1 || depositDays < 0) {
        printf("Invalid deposit.\n");
        return;
    }

    /* Deposit is entered in whole currency units. */
    vehicles[index].deposit = depositDays;

    long due = dateNumber(day, month, year) + days;
    int dueYear = 1;
    int dueMonth = 1;
    int dueDay = 1;

    /* Find the calendar date matching the due day number. */
    while (dateNumber(1, 1, dueYear + 1) <= due)
        dueYear++;

    while (dueMonth < 12 &&
           dateNumber(1, dueMonth + 1, dueYear) <= due)
        dueMonth++;

    dueDay = (int)(due - dateNumber(1, dueMonth, dueYear)) + 1;

    vehicles[index].rented = 1;
    strcpy(vehicles[index].renter, renter);
    vehicles[index].dueDay = dueDay;
    vehicles[index].dueMonth = dueMonth;
    vehicles[index].dueYear = dueYear;

    saveVehicles();

    printf("Rental recorded. Due date: %02d-%02d-%04d\n",
           dueDay, dueMonth, dueYear);
    printf("Rental cost: %.2f\n", vehicles[index].ratePerDay * days);
}

void returnVehicle(void) {
    int id, day, month, year;

    printf("Enter vehicle ID being returned: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        return;
    }

    int index = findVehicle(id);
    if (index == -1) {
        printf("Vehicle not found.\n");
        return;
    }
    if (!vehicles[index].rented) {
        printf("That vehicle is not currently rented.\n");
        return;
    }

    printf("Enter return date (DD MM YYYY): ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 ||
        !validDate(day, month, year)) {
        printf("Invalid date.\n");
        return;
    }

    long returned = dateNumber(day, month, year);
    long due = dateNumber(vehicles[index].dueDay,
                          vehicles[index].dueMonth,
                          vehicles[index].dueYear);

    int lateDays = returned > due ? (int)(returned - due) : 0;
    double fine = lateDays * FINE_PER_DAY;
    double amountDue = fine - vehicles[index].deposit;

    printf("\nLate days: %d\n", lateDays);
    printf("Fine ($%.2f per late day): $%.2f\n", FINE_PER_DAY, fine);
    printf("Deposit held: $%.2f\n", vehicles[index].deposit);

    if (amountDue > 0)
        printf("Additional amount to collect: $%.2f\n", amountDue);
    else
        printf("Deposit to refund: $%.2f\n", -amountDue);

    vehicles[index].rented = 0;
    strcpy(vehicles[index].renter, "-");
    vehicles[index].dueDay = 0;
    vehicles[index].dueMonth = 0;
    vehicles[index].dueYear = 0;
    vehicles[index].deposit = 0;

    saveVehicles();
    printf("Return recorded.\n");
}

void showReports(void) {
    int rentedCount = 0;

    printf("\nVehicles rented now:\n");
    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].rented) {
            printf("ID %d: %s, renter %s, due %02d-%02d-%04d\n",
                   vehicles[i].id,
                   vehicles[i].name,
                   vehicles[i].renter,
                   vehicles[i].dueDay,
                   vehicles[i].dueMonth,
                   vehicles[i].dueYear);
            rentedCount++;
        }
    }

    if (rentedCount == 0)
        printf("None.\n");

    int day, month, year;
    printf("\nEnter today's date to check vehicles due today (DD MM YYYY): ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 ||
        !validDate(day, month, year)) {
        printf("Invalid date; skipping due-today report.\n");
        return;
    }

    printf("Vehicles due today:\n");
    int dueCount = 0;

    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].rented &&
            vehicles[i].dueDay == day &&
            vehicles[i].dueMonth == month &&
            vehicles[i].dueYear == year) {
            printf("ID %d: %s (renter: %s)\n",
                   vehicles[i].id,
                   vehicles[i].name,
                   vehicles[i].renter);
            dueCount++;
        }
    }

    if (dueCount == 0)
        printf("None.\n");
}

int main(void) {
    int choice;
    loadVehicles();

    do {
        printf("\n=== Vehicle Rental System ===\n");
        printf("1. Add vehicle\n");
        printf("2. List vehicles\n");
        printf("3. Rent vehicle\n");
        printf("4. Return vehicle\n");
        printf("5. Show rental and due-today reports\n");
        printf("0. Exit\n");
        printf("Choose an option: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Exiting.\n");
            break;
        }

        switch (choice) {
            case 1: addVehicle(); break;
            case 2: listVehicles(); break;
            case 3: rentVehicle(); break;
            case 4: returnVehicle(); break;
            case 5: showReports(); break;
            case 0: saveVehicles(); printf("Goodbye.\n"); break;
            default: printf("Choose one of the listed options.\n");
        }
    } while (choice != 0);

    return 0;
}