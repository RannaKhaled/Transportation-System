#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../permissions.h"
#include "../commands.h"
#include "../booking.h"
#include "admin.h"

int showAdminMenu(void) {
    printHeader("Admin");
    printf(" Files\n");
    printf("   1. Show files in a folder\n");
    printf("   2. View a file (vehicles, routes, schedules)\n");
    printf("   3. Create or delete route and schedule folders\n");
    printf("   4. Archive route files (copy)\n");
    printf("   5. Move or rename files and folders\n");
    printf("   6. Save text or a command result to a file\n");
    printf("   7. Search for route files\n");
    printf(" Management\n");
    printf("   8. Protect schedule and route data (permissions)\n");
    printf("   9. Share a common schedule or policy (link)\n");
    printf("  10. Assign a driver to a route\n");
    printf("  11. Shortcuts for frequent tasks\n");
    printf("\n   0. Log out\n");

    switch (readInt("What would you like to do? ", 0, 11)) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 2: viewFileContentPrompt(); break;
        case 3: createOrDeletePrompt(); break;
        case 4: copyFileOrDirectoryPrompt(); break;
        case 5: moveFileOrDirectoryPrompt(); break;
        case 6: useRedirectionPrompt(); break;
        case 7: findFilesOrDirectoriesPrompt(); break;
        case 8: changePermissionsPrompt(); break;
        case 9: createSymbolicLinkPrompt(); break;
        case 10: assignDriverPrompt(); break;
        case 11: setAndUseAliases(); break;
    }
    pressEnter();
    return 1;
}
