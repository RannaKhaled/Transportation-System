#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../commands.h"
#include "../booking.h"
#include "passenger.h"

int showPassengerMenu(void) {
    printHeader("Passenger");
    printf(" Trips\n");
    printf("   1. See the schedule\n");
    printf("   2. Book a ticket\n");
    printf(" My files\n");
    printf("   3. Show my files\n");
    printf("   4. Read a ticket or booking (cat / head / tail)\n");
    printf("   5. Copy a ticket\n");
    printf("   6. Add feedback to a booking (> or >>)\n");
    printf("   7. Find my tickets (find / grep)\n");
    printf("\n   0. Log out\n");

    switch (readInt("What would you like to do? ", 0, 7)) {
        case 0: return 0;
        case 1: viewSchedulesPrompt(); break;
        case 2: bookTicketPrompt(); break;
        case 3: listFilesPrompt(); break;
        case 4: viewFileContentPrompt(); break;
        case 5: copyFileOrDirectoryPrompt(); break;
        case 6: useRedirectionPrompt(); break;
        case 7: findFilesOrDirectoriesPrompt(); break;
    }
    pressEnter();
    return 1;
}
