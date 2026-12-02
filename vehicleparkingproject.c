#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BIKES 20
#define MAX_CARS 15
#define MAX_BUSES 5
#define FILE_NAME "parking_records.dat"

// Hourly rates in INR
#define RATE_BIKE 20.0
#define RATE_CAR 50.0
#define RATE_BUS 100.0

typedef struct {
    int slotId;
    int vehicleType;
    char vehicleNo[20];
    char ownerName[50];
    time_t entryTime;
    int isOccupied;
} VehicleRecord;

// Function Prototypes
void parkVehicle();
void exitVehicle();
void viewParkedVehicles();
void checkSlotAvailability();
void getVehicleCounts(int *bikes, int *cars, int *buses);
const char* getTypeName(int type);
double calculateFee(int type, time_t entry, time_t exit);

int main() {
    int choice;

    while (1) {
        printf("\n==========================================\n");
        printf(" VEHICLE PARKING MANAGEMENT SYSTEM \n");
        printf("==========================================\n");
        printf("1. Park a Vehicle (Entry)\n");
        printf("2. Remove a Vehicle (Exit & Billing)\n");
        printf("3. View All Parked Vehicles\n");
        printf("4. Check Slot Availability\n");
        printf("5. Exit Program\n");
        printf("------------------------------------------\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n' && !feof(stdin));
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                parkVehicle();
                break;

            case 2:
                exitVehicle();
                break;

            case 3:
                viewParkedVehicles();
                break;

            case 4:
                checkSlotAvailability();
                break;

            case 5:
                printf("Exiting system. Goodbye!\n");
                exit(0);

            default:
                printf("Invalid choice! Please select between 1 and 5.\n");
        }
    }

    return 0;
}

void getVehicleCounts(int *bikes, int *cars, int *buses) {
    *bikes = 0;
    *cars = 0;
    *buses = 0;

    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL)
        return;

    VehicleRecord v;

    while (fread(&v, sizeof(VehicleRecord), 1, fp)) {
        if (v.isOccupied) {
            if (v.vehicleType == 1)
                (*bikes)++;
            else if (v.vehicleType == 2)
                (*cars)++;
            else if (v.vehicleType == 3)
                (*buses)++;
        }
    }

    fclose(fp);
}

const char* getTypeName(int type) {
    switch (type) {
        case 1: return "Two-Wheeler";
        case 2: return "Car";
        case 3: return "Bus/Truck";
        default: return "Unknown";
    }
}

double calculateFee(int type, time_t entry, time_t exit) {
    double seconds = difftime(exit, entry);

    int hours = (int)(seconds / 3600);

    if ((int)seconds % 3600 > 0 || hours == 0) {
        hours++;
    }

    double rate = (type == 1) ? RATE_BIKE :
                  (type == 2) ? RATE_CAR : RATE_BUS;

    return hours * rate;
}

void parkVehicle() {
    int bikes, cars, buses;

    getVehicleCounts(&bikes, &cars, &buses);

    VehicleRecord v;

    printf("\n--- Vehicle Entry ---\n");
    printf("Select Vehicle Type (1: Bike, 2: Car, 3: Bus/Truck): ");

    if (scanf("%d", &v.vehicleType) != 1 ||
        v.vehicleType < 1 || v.vehicleType > 3) {

        while (getchar() != '\n' && !feof(stdin));

        printf("Invalid vehicle type selected.\n");
        return;
    }

    if ((v.vehicleType == 1 && bikes >= MAX_BIKES) ||
        (v.vehicleType == 2 && cars >= MAX_CARS) ||
        (v.vehicleType == 3 && buses >= MAX_BUSES)) {

        printf("Sorry! Parking is FULL for %s.\n",
               getTypeName(v.vehicleType));
        return;
    }

    printf("Enter Vehicle Number (e.g., TN01AB1234): ");
    if (scanf("%19s", v.vehicleNo) != 1)
        return;

    // Check if vehicle is already parked
    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp != NULL) {
        VehicleRecord temp;

        while (fread(&temp, sizeof(VehicleRecord), 1, fp)) {
            if (temp.isOccupied &&
                strcmp(temp.vehicleNo, v.vehicleNo) == 0) {

                printf("Error: Vehicle %s is already parked!\n",
                       v.vehicleNo);

                fclose(fp);
                return;
            }
        }

        fclose(fp);
    }

    printf("Enter Owner Name: ");

    while (getchar() != '\n' && !feof(stdin));

    if (fgets(v.ownerName, sizeof(v.ownerName), stdin) == NULL)
        return;

    v.ownerName[strcspn(v.ownerName, "\n")] = '\0';

    v.entryTime = time(NULL);
    v.isOccupied = 1;

    v.slotId = (v.vehicleType * 100) +
               (bikes + cars + buses + 1);

    fp = fopen(FILE_NAME, "ab");

    if (fp == NULL) {
        printf("Error opening file for saving!\n");
        return;
    }

    fwrite(&v, sizeof(VehicleRecord), 1, fp);
    fclose(fp);

    printf("\n[SUCCESS] Vehicle Parked\n");
    printf("Assigned Slot ID: %d | Entry Time: %s",
           v.slotId, ctime(&v.entryTime));
}

void exitVehicle() {
    char searchNo[20];

    printf("\n--- Vehicle Exit & Billing ---\n");
    printf("Enter Vehicle Number to exit: ");

    if (scanf("%19s", searchNo) != 1)
        return;

    FILE *fp = fopen(FILE_NAME, "rb+");

    if (fp == NULL) {
        printf("No parking records found.\n");
        return;
    }

    VehicleRecord v;
    int found = 0;

    while (fread(&v, sizeof(VehicleRecord), 1, fp)) {
        if (v.isOccupied &&
            strcmp(v.vehicleNo, searchNo) == 0) {

            found = 1;

            time_t exitTime = time(NULL);

            double fee = calculateFee(
                v.vehicleType, v.entryTime, exitTime
            );

            printf("\n========== PARKING RECEIPT ==========\n");
            printf("Slot ID      : %d\n", v.slotId);
            printf("Vehicle No   : %s (%s)\n",
                   v.vehicleNo, getTypeName(v.vehicleType));
            printf("Owner Name   : %s\n", v.ownerName);
            printf("Entry Time   : %s", ctime(&v.entryTime));
            printf("Exit Time    : %s", ctime(&exitTime));
            printf("Total Charge : %.2f\n", fee);
            printf("=====================================\n");

            v.isOccupied = 0;

            fseek(fp, -(long)sizeof(VehicleRecord), SEEK_CUR);
            fwrite(&v, sizeof(VehicleRecord), 1, fp);

            break;
        }
    }

    fclose(fp);

    if (!found) {
        printf("Vehicle %s not found in active parking records.\n",
               searchNo);
    }
}

void viewParkedVehicles() {
    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL) {
        printf("\nNo vehicles currently parked.\n");
        return;
    }

    VehicleRecord v;
    int count = 0;

    printf("\n-------------------------------------------------------------------------------------\n");
    printf("%-8s %-15s %-15s %-20s %-25s\n",
           "Slot", "Vehicle No", "Type", "Owner", "Entry Time");
    printf("-------------------------------------------------------------------------------------\n");

    while (fread(&v, sizeof(VehicleRecord), 1, fp)) {
        if (v.isOccupied) {
            char timeStr[30];

            strcpy(timeStr, ctime(&v.entryTime));
            timeStr[strcspn(timeStr, "\n")] = '\0';

            printf("%-8d %-15s %-15s %-20s %-25s\n",
                   v.slotId, v.vehicleNo,
                   getTypeName(v.vehicleType),
                   v.ownerName, timeStr);

            count++;
        }
    }

    fclose(fp);

    if (count == 0) {
        printf("Parking lot is currently empty.\n");
    }

    printf("-------------------------------------------------------------------------------------\n");
}

void checkSlotAvailability() {
    int bikes, cars, buses;

    getVehicleCounts(&bikes, &cars, &buses);

    printf("\n--- Current Slot Availability ---\n");

    printf("Two-Wheelers: %d / %d available\n",
           MAX_BIKES - bikes, MAX_BIKES);

    printf("Cars: %d / %d available\n",
           MAX_CARS - cars, MAX_CARS);

    printf("Buses/Trucks: %d / %d available\n",
           MAX_BUSES - buses, MAX_BUSES);
}