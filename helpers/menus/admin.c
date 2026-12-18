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
    printf("   2. Read a file (cat / head / tail)\n");
    printf("   3. Create or delete a file or folder\n");
    printf("   4. Copy a file or folder (archive routes)\n");
    printf("   5. Move or rename a file or folder\n");
    printf("   6. Write to a file (> or >>)\n");
    printf("   7. Search for files or text (find / grep)\n");
    printf(" Management\n");
    printf("   8. Change permissions\n");
    printf("   9. Create a shortcut link (symbolic link)\n");
    printf("  10. Assign a driver to a route\n");
    printf("  11. My command shortcuts (aliases)\n");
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
