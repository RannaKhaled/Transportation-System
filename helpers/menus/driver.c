#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../commands.h"
#include "driver.h"

int showDriverMenu(void) {
    printHeader("Driver");
    printf("   1. Show my files\n");
    printf("   2. Preview my schedule or routes\n");
    printf("   3. Create or delete route and schedule folders\n");
    printf("   4. Reorganize my route schedules (move or rename)\n");
    printf("   5. Shortcuts for frequent tasks\n");
    printf("   6. Save text or a command result to a file\n");
    printf("\n   0. Log out\n");

    switch (readInt("What would you like to do? ", 0, 6)) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 2: viewFileContentPrompt(); break;
        case 3: createOrDeletePrompt(); break;
        case 4: moveFileOrDirectoryPrompt(); break;
        case 5: setAndUseAliases(); break;
        case 6: useRedirectionPrompt(); break;
    }
    pressEnter();
    return 1;
}
