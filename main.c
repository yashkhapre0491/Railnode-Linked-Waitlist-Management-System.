#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// PHYSICAL SEAT TRACKING
#define TOTAL_SEATS 2
int availableSeats = TOTAL_SEATS;
int confirmedSeats[TOTAL_SEATS] = {0};

// 1. HASH TABLE (For instant PNR Status Lookup)
#define HASH_SIZE 10

struct HashNode {
    int pnr;
    char name[50];
    char status[20];
    struct HashNode* next;
};
struct HashNode* hashTable[HASH_SIZE] = {NULL};

int hashFunction(int pnr) { return pnr % HASH_SIZE; }

void insertHash(int pnr, char name[], char status[]) {
    int index = hashFunction(pnr);
    struct HashNode* newNode = (struct HashNode*)malloc(sizeof(struct
HashNode));
    newNode->pnr = pnr;
    strcpy(newNode->name, name);
    strcpy(newNode->status, status);
    newNode->next = hashTable[index];
    hashTable[index] = newNode;
}

void updateHashStatus(int pnr, char newStatus[]) {
    int index = hashFunction(pnr);
    struct HashNode* temp = hashTable[index];
    while (temp != NULL) {
        if (temp->pnr == pnr) {
            strcpy(temp->status, newStatus);
            return;
        }
        temp = temp->next;
    }
}

void searchPNR(int pnr) {
    int index = hashFunction(pnr);
    struct HashNode* temp = hashTable[index];
    while (temp != NULL) {
        if (temp->pnr == pnr) {
            printf("\n>>> STATUS [PNR: %d] | %s | Current Status: %s
<<<\n", temp->pnr, temp->name, temp->status);
            return;
        }
        temp = temp->next;
    }
    printf("\n>>> Error: PNR %d not found in the system. <<<\n", pnr);
}


// 2. CIRCULAR QUEUE (For Recent Cancellations Log)
#define LOG_SIZE 5
int cancelLog[LOG_SIZE];
int logFront = -1, logRear = -1;

void addCancelLog(int pnr) {
    if ((logRear + 1) % LOG_SIZE == logFront) {
        logFront = (logFront + 1) % LOG_SIZE;
    }
    if (logFront == -1) logFront = 0;
    logRear = (logRear + 1) % LOG_SIZE;
    cancelLog[logRear] = pnr;
}

void displayCancelLogs() {
    if (logFront == -1) {
        printf("\nNo recent cancellations to display.\n");
        return;
    }
    printf("\n--- Last 5 Cancelled PNRs ---\n");
    int i = logFront;
    while (1) {
        printf("[ PNR: %d ] ", cancelLog[i]);
        if (i == logRear) break;
        i = (i + 1) % LOG_SIZE;
    }
    printf("\n-----------------------------\n");
}


// 3. WAITLIST STRUCTURES (Priority & Standard Linked List)

struct Passenger {
    int pnr;
    char name[50];
    int priority;
    struct Passenger* next;
};

struct Passenger* frontPQ = NULL;
struct Passenger* frontTQ = NULL;
struct Passenger* rearTQ  = NULL;

void enqueuePriority(int pnr, char name[], int priority) {
    struct Passenger* newNode = (struct
Passenger*)malloc(sizeof(struct Passenger));
    newNode->pnr = pnr;
    strcpy(newNode->name, name);
    newNode->priority = priority;
    newNode->next = NULL;

    if (frontPQ == NULL || priority < frontPQ->priority) {
        newNode->next = frontPQ;
        frontPQ = newNode;
    } else {
        struct Passenger* temp = frontPQ;
        while (temp->next != NULL && temp->next->priority <= priority) {
            temp = temp->next;
        }
        newNode->next = temp->next;
        temp->next = newNode;
    }
    printf("\nAdded %s to Priority Quota Waitlist.\n", name);
}

void enqueueTatkal(int pnr, char name[]) {
    struct Passenger* newNode = (struct
Passenger*)malloc(sizeof(struct Passenger));
    newNode->pnr = pnr;
    strcpy(newNode->name, name);
    newNode->priority = 3;
    newNode->next = NULL;

    if (rearTQ == NULL) {
        frontTQ = rearTQ = newNode;
    } else {
        rearTQ->next = newNode;
        rearTQ = newNode;
    }
    printf("\nAdded %s to General Tatkal Waitlist.\n", name);
}

void removeFromWaitlist(int pnr) {
    struct Passenger *temp, *prev = NULL;

    temp = frontPQ;
    while (temp != NULL) {
        if (temp->pnr == pnr) {
            if (prev == NULL) frontPQ = temp->next;
            else prev->next = temp->next;
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }

    temp = frontTQ; prev = NULL;
    while (temp != NULL) {
        if (temp->pnr == pnr) {
            if (prev == NULL) {
                frontTQ = temp->next;
                if (frontTQ == NULL) rearTQ = NULL;
            } else {
                prev->next = temp->next;
                if (temp->next == NULL) rearTQ = prev;
            }
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}

void confirmNextSeat() {
    struct Passenger* temp;
    if (frontPQ != NULL) {
        temp = frontPQ;
        frontPQ = frontPQ->next;
    }
    else if (frontTQ != NULL) {
        temp = frontTQ;
        frontTQ = frontTQ->next;
        if (frontTQ == NULL) rearTQ = NULL;
    }
    else {
        return;
    }

    availableSeats--;

    int assignedSeat = -1;
    for(int i = 0; i < TOTAL_SEATS; i++) {
        if(confirmedSeats[i] == 0) {
            confirmedSeats[i] = temp->pnr;
            assignedSeat = i + 1;
            break;
        }
    }

    printf("\n--> SEAT %d FREED! Waitlisted Passenger '%s' (PNR: %d)
is now Confirmed!\n", assignedSeat, temp->name, temp->pnr);
    updateHashStatus(temp->pnr, "Confirmed");
    free(temp);
}


// CORE LOGIC FUNCTIONS
void bookTicket(int pnr, char name[], int priority) {
    if (availableSeats > 0) {
        availableSeats--;
        insertHash(pnr, name, "Confirmed");

        for(int i = 0; i < TOTAL_SEATS; i++) {
            if(confirmedSeats[i] == 0) {
                confirmedSeats[i] = pnr;
                printf("\nSuccess! Seat %d Allocated. Passenger %s is
CONFIRMED.\n", i + 1, name);
                break;
            }
        }
    } else {
        insertHash(pnr, name, "Waitlisted");
        if (priority == 1 || priority == 2) {
            enqueuePriority(pnr, name, priority);
        } else {
            enqueueTatkal(pnr, name);
        }
    }
}

void cancelTicket(int pnr) {
    int index = hashFunction(pnr);
    struct HashNode* temp = hashTable[index];
    char currentStatus[20] = "";

    while (temp != NULL) {
        if (temp->pnr == pnr) {
            strcpy(currentStatus, temp->status);
            break;
        }
        temp = temp->next;
    }

    if (strcmp(currentStatus, "") == 0) {
        printf("\nError: PNR %d not found in system.\n", pnr);
        return;
    }
    if (strcmp(currentStatus, "Cancelled") == 0) {
        printf("\nTicket %d is already cancelled.\n", pnr);
        return;
    }

    updateHashStatus(pnr, "Cancelled");
    addCancelLog(pnr);

    if (strcmp(currentStatus, "Waitlisted") == 0) {
        removeFromWaitlist(pnr);
        printf("\nWaitlisted ticket %d cancelled successfully.\n", pnr);
    }
    else if (strcmp(currentStatus, "Confirmed") == 0) {
        availableSeats++;

        for(int i = 0; i < TOTAL_SEATS; i++) {
            if(confirmedSeats[i] == pnr) {
                confirmedSeats[i] = 0;
                break;
            }
        }

        printf("\nConfirmed ticket %d cancelled successfully.\n", pnr);
        confirmNextSeat();
    }
}


// DISPLAY FUNCTIONS

void displayWaitlist() {
    if (frontPQ == NULL && frontTQ == NULL) {
        printf("\nThe waitlist is currently empty.\n");
        return;
    }

    printf("\n--- CURRENT WAITLIST ORDER ---\n");

    struct Passenger* temp;
    temp = frontPQ;
    while (temp != NULL) {
        printf("%s (%d) -> ", temp->name, temp->pnr);
        temp = temp->next;
    }
    temp = frontTQ;
    while (temp != NULL) {
        printf("%s (%d) -> ", temp->name, temp->pnr);
        temp = temp->next;
    }
    printf("NULL\n------------------------------\n");
}

void displayAllocatedSeats() {
    printf("\n--- CURRENT SEAT ALLOCATION ---\n");
    for(int i = 0; i < TOTAL_SEATS; i++) {
        if(confirmedSeats[i] == 0) {
            printf("Seat %d: [ EMPTY ]\n", i + 1);
        } else {
            int pnr = confirmedSeats[i];
            int index = hashFunction(pnr);
            struct HashNode* temp = hashTable[index];
            char passName[50] = "Unknown";
            while (temp != NULL) {
                if (temp->pnr == pnr) {
                    strcpy(passName, temp->name);
                    break;
                }
                temp = temp->next;
            }
            printf("Seat %d: %s (PNR: %d)\n", i + 1, passName, pnr);
        }
    }
    printf("-------------------------------\n");
}


// MAIN FUNCTION

int main() {
    int choice, pnr, priority;
    char name[50];

    // --- SYSTEM INITIALIZATION BANNER ---
    printf("====================================================\n");
    printf("    WELCOME TO THE TATKAL SYNC RESERVATION SYSTEM   \n");
    printf("====================================================\n");
    printf("[i] SYSTEM CONFIGURATION:\n");
    printf("    -> Total Physical Seats Configured: %d\n", TOTAL_SEATS);
    printf("    -> Quota 1 (Defence)   : High Priority Queue\n");
    printf("    -> Quota 2 (Senior)    : Med Priority Queue\n");
    printf("    -> Quota 3 (General)   : Standard FIFO Waitlist\n");
    printf("    -> PNR Lookup Engine   : Active (Hash Table)\n");
    printf("====================================================\n");

    while (1) {
        printf("\n=== TATKAL RESERVATION MENU ===\n");
        printf("1. Book Ticket\n");
        printf("2. Cancel Ticket\n");
        printf("3. Check PNR Status\n");
        printf("4. View Cancel Logs\n");
        printf("5. View Current Waitlist\n");
        printf("6. View Allocated Seats\n");
        printf("7. Exit\n");
        printf("===============================\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                printf("Enter PNR: ");
                scanf("%d", &pnr);
                printf("Enter Name: ");
                scanf(" %[^\n]", name);
                printf("Select Quota (1 = Defence, 2 = Senior, 3 = General Tatkal): ");
                scanf("%d", &priority);
                bookTicket(pnr, name, priority);
                break;
            case 2:
                printf("Enter PNR to cancel: ");
                scanf("%d", &pnr);
                cancelTicket(pnr);
                break;
            case 3:
                printf("Enter PNR to search: ");
                scanf("%d", &pnr);
                searchPNR(pnr);
                break;
            case 4:
                displayCancelLogs();
                break;
            case 5:
                displayWaitlist();
                break;
            case 6:
                displayAllocatedSeats();
                break;
            case 7:
                printf("\nExiting System. Have a great day!\n");
                return 0;
            default:
                printf("\nInvalid choice.\n");
        }
    }
    return 0;
}
