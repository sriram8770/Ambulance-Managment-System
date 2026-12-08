/*
 * Ambulance Management System
 * Project Code: C-055 | Domain: Transport & Safety
 *
 * Compile: gcc ambulance_system.c -o ambulance_system
 * Run:     ./ambulance_system
 *
 * The system uses Manhattan distance for a square grid:
 * distance = |x1 - x2| + |y1 - y2|
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_AMBULANCES 50
#define TRIP_FILE "trip_log.txt"

typedef struct {
    int id;
    int x;
    int y;
    int available;       /* 1 = available, 0 = busy */
    int tripStartX;
    int tripStartY;
    int emergencyX;
    int emergencyY;
    int responseDistance;
} Ambulance;

Ambulance ambulances[MAX_AMBULANCES];
int ambulanceCount = 0;

/* Read and validate an integer from the keyboard. */
int readInteger(const char *message, int minimum, int maximum) {
    char input[100];
    char *endPointer;
    long value;

    while (1) {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            exit(0);
        }

        value = strtol(input, &endPointer, 10);

        if (endPointer == input) {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        while (*endPointer == ' ' || *endPointer == '\t' ||
               *endPointer == '\n' || *endPointer == '\r') {
            endPointer++;
        }

        if (*endPointer != '\0' || value < minimum || value > maximum) {
            printf("Enter a value between %d and %d.\n", minimum, maximum);
            continue;
        }

        return (int)value;
    }
}

/* Calculate distance between two points on a grid. */
int calculateDistance(int x1, int y1, int x2, int y2) {
    int xDifference = x1 - x2;
    int yDifference = y1 - y2;

    if (xDifference < 0) {
        xDifference = -xDifference;
    }

    if (yDifference < 0) {
        yDifference = -yDifference;
    }

    return xDifference + yDifference;
}

/* Add a few sample ambulances for the first demonstration. */
void loadSampleAmbulances(void) {
    ambulances[0] = (Ambulance){101, 0, 0, 1, 0, 0, 0, 0, 0};
    ambulances[1] = (Ambulance){102, 5, 5, 1, 0, 0, 0, 0, 0};
    ambulances[2] = (Ambulance){103, 2, 8, 1, 0, 0, 0, 0, 0};
    ambulanceCount = 3;
}

/* Find an ambulance using its ID. */
int findAmbulanceIndex(int id) {
    int i;

    for (i = 0; i < ambulanceCount; i++) {
        if (ambulances[i].id == id) {
            return i;
        }
    }

    return -1;
}

/* Display all registered ambulances and their status. */
void displayAmbulances(void) {
    int i;

    if (ambulanceCount == 0) {
        printf("\nNo ambulances are registered.\n");
        return;
    }

    printf("\n---------------- AMBULANCE LIST ----------------\n");
    printf("%-12s %-12s %-12s %-12s\n",
           "Ambulance ID", "X Location", "Y Location", "Status");
    printf("------------------------------------------------\n");

    for (i = 0; i < ambulanceCount; i++) {
        printf("%-12d %-12d %-12d %-12s\n",
               ambulances[i].id,
               ambulances[i].x,
               ambulances[i].y,
               ambulances[i].available ? "Available" : "Busy");
    }
}

/* Register a new ambulance. */
void addAmbulance(void) {
    int id;
    int x;
    int y;

    if (ambulanceCount >= MAX_AMBULANCES) {
        printf("\nThe ambulance list is full.\n");
        return;
    }

    printf("\n------------- ADD NEW AMBULANCE -------------\n");
    id = readInteger("Enter ambulance ID (1-99999): ", 1, 99999);

    if (findAmbulanceIndex(id) != -1) {
        printf("This ambulance ID already exists.\n");
        return;
    }

    x = readInteger("Enter starting X coordinate (0-1000): ", 0, 1000);
    y = readInteger("Enter starting Y coordinate (0-1000): ", 0, 1000);

    ambulances[ambulanceCount] =
        (Ambulance){id, x, y, 1, 0, 0, 0, 0, 0};

    ambulanceCount++;
    printf("Ambulance %d added successfully.\n", id);
}

/* Find and assign the nearest available ambulance to an emergency. */
void requestEmergency(void) {
    int emergencyX;
    int emergencyY;
    int nearestIndex = -1;
    int shortestDistance = 0;
    int distance;
    int i;

    if (ambulanceCount == 0) {
        printf("\nNo ambulances are registered.\n");
        return;
    }

    printf("\n------------- EMERGENCY REQUEST -------------\n");
    emergencyX = readInteger("Enter emergency X coordinate (0-1000): ", 0, 1000);
    emergencyY = readInteger("Enter emergency Y coordinate (0-1000): ", 0, 1000);

    for (i = 0; i < ambulanceCount; i++) {
        if (ambulances[i].available == 1) {
            distance = calculateDistance(
                ambulances[i].x, ambulances[i].y,
                emergencyX, emergencyY
            );

            if (nearestIndex == -1 || distance < shortestDistance) {
                shortestDistance = distance;
                nearestIndex = i;
            }
        }
    }

    if (nearestIndex == -1) {
        printf("\nSorry, all ambulances are currently busy.\n");
        return;
    }

    ambulances[nearestIndex].available = 0;
    ambulances[nearestIndex].tripStartX = ambulances[nearestIndex].x;
    ambulances[nearestIndex].tripStartY = ambulances[nearestIndex].y;
    ambulances[nearestIndex].emergencyX = emergencyX;
    ambulances[nearestIndex].emergencyY = emergencyY;
    ambulances[nearestIndex].responseDistance = shortestDistance;

    printf("\nEmergency accepted successfully!\n");
    printf("Assigned ambulance : %d\n", ambulances[nearestIndex].id);
    printf("Ambulance location : (%d, %d)\n",
           ambulances[nearestIndex].x, ambulances[nearestIndex].y);
    printf("Emergency location : (%d, %d)\n", emergencyX, emergencyY);
    printf("Response distance  : %d grid units\n", shortestDistance);
    printf("Ambulance status   : BUSY / DISPATCHED\n");
}

/* Complete a trip, write it to the log, and release the ambulance. */
void completeTrip(void) {
    int id;
    int index;
    FILE *file;

    printf("\n------------- COMPLETE AMBULANCE TRIP -------------\n");
    id = readInteger("Enter ambulance ID: ", 1, 99999);
    index = findAmbulanceIndex(id);

    if (index == -1) {
        printf("Ambulance ID not found.\n");
        return;
    }

    if (ambulances[index].available == 1) {
        printf("This ambulance is not currently on a trip.\n");
        return;
    }

    file = fopen(TRIP_FILE, "a");

    if (file == NULL) {
        printf("Could not open the trip log file. Trip was not completed.\n");
        return;
    }

    fprintf(file, "ID: %d, Starting X location: %d, Starting y location: %d, Ending X: %d, Ending Y: %d, Distance: %d\n",
            ambulances[index].id,
            ambulances[index].tripStartX,
            ambulances[index].tripStartY,
            ambulances[index].emergencyX,
            ambulances[index].emergencyY,
            ambulances[index].responseDistance);

    fclose(file);

    /* Move the ambulance to the emergency location after the trip. */
    ambulances[index].x = ambulances[index].emergencyX;
    ambulances[index].y = ambulances[index].emergencyY;
    ambulances[index].available = 1;

    printf("Trip completed successfully.\n");
    printf("Ambulance %d is now available at (%d, %d).\n",
           id, ambulances[index].x, ambulances[index].y);
    printf("Trip details saved in %s.\n", TRIP_FILE);
}

/* Display all completed trips stored in the file. */
void displayTripHistory(void) {
    FILE *file;
    int id, startX, startY, emergencyX, emergencyY, distance;
    int tripCount = 0;

    file = fopen(TRIP_FILE, "r");

    if (file == NULL) {
        printf("\nNo completed trips are recorded yet.\n");
        return;
    }

    printf("\n---------------- TRIP HISTORY ----------------\n");
    printf("%-12s %-16s %-18s %-12s\n",
           "Ambulance", "Starting Point", "Emergency Point", "Distance");
    printf("--------------------------------------------------------------\n");

    while (fscanf(file, "%d,%d,%d,%d,%d,%d",
                  &id, &startX, &startY,
                  &emergencyX, &emergencyY, &distance) == 6) {
        printf("%-12d (%d,%d)          (%d,%d)             %d\n",
               id, startX, startY, emergencyX, emergencyY, distance);
        tripCount++;
    }

    fclose(file);

    if (tripCount == 0) {
        printf("No completed trips are recorded yet.\n");
    } else {
        printf("Total completed trips: %d\n", tripCount);
    }
}

/* Calculate average response distance from all completed trips. */
void displayAverageDistance(void) {
    FILE *file;
    int id, startX, startY, emergencyX, emergencyY, distance;
    int totalDistance = 0;
    int tripCount = 0;
    double average;

    file = fopen(TRIP_FILE, "r");

    if (file == NULL) {
        printf("\nNo completed trips available to calculate an average.\n");
        return;
    }

    while (fscanf(file, "%d,%d,%d,%d,%d,%d",
                  &id, &startX, &startY,
                  &emergencyX, &emergencyY, &distance) == 6) {
        totalDistance += distance;
        tripCount++;
    }

    fclose(file);

    if (tripCount == 0) {
        printf("\nNo completed trips available to calculate an average.\n");
        return;
    }

    average = (double)totalDistance / tripCount;

    printf("\n------------- RESPONSE DISTANCE REPORT -------------\n");
    printf("Total completed trips : %d\n", tripCount);
    printf("Total response distance: %d grid units\n", totalDistance);
    printf("Average response distance: %.2f grid units\n", average);
}

/* Main menu. */
int main(void) {
    int choice;

    loadSampleAmbulances();

    printf("=================================================\n");
    printf("       AMBULANCE MANAGEMENT SYSTEM\n");
    printf("       Project Code: C-055 | Batch: B-12\n");
    printf("=================================================\n");
    printf("Three sample ambulances have been loaded.\n");

    do {
        printf("\n================ MAIN MENU ================\n");
        printf("1. View all ambulances\n");
        printf("2. Add a new ambulance\n");
        printf("3. Request emergency / Find nearest ambulance\n");
        printf("4. Complete an ambulance trip\n");
        printf("5. View trip history\n");
        printf("6. View average response distance\n");
        printf("0. Exit\n");
        printf("===========================================\n");

        choice = readInteger("Enter your choice: ", 0, 6);

        switch (choice) {
            case 1:
                displayAmbulances();
                break;
            case 2:
                addAmbulance();
                break;
            case 3:
                requestEmergency();
                break;
            case 4:
                completeTrip();
                break;
            case 5:
                displayTripHistory();
                break;
            case 6:
                displayAverageDistance();
                break;
            case 0:
                printf("\nThank you for using the Ambulance Management System!\n");
                break;
            default:
                printf("Invalid menu choice.\n");
        }

    } while (choice != 0);

    return 0;
}
