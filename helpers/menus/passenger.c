#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../commands.h"
#include "../booking.h"
#include "passenger.h"

int showPassengerMenu(void) {
    printHeader("Passenger");
    printf(" 1. List files/directories\n");
    printf(" 5. Copy files/directories (ticket files)\n");
    printf(" 7. Use redirection to add feedback to a booking (> / >>)\n");
    printf(" 9. View file content using cat, head, and tail\n");
    printf("10. Find my tickets using find or grep\n");
    printf("11. Book a ticket\n");
    printf("12. View schedules\n");
    printf(" 0. Logout\n");

    int choice = readInt("Enter your choice: ", 0, 12);
    switch (choice) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 5: copyFileOrDirectoryPrompt(); break;
        case 7: useRedirectionPrompt(); break;
        case 9: viewFileContentPrompt(); break;
        case 10: findFilesOrDirectoriesPrompt(); break;
        case 11: bookTicketPrompt(); break;
        case 12: viewSchedulesPrompt(); break;
        default: accessDenied(choice);
    }
    pressEnter();
    return 1;
}
