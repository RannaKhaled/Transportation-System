#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../commands.h"
#include "driver.h"

int showDriverMenu(void) {
    printHeader("Driver");
    printf("   1. Show my files\n");
    printf("   2. Read my schedule or a route (cat / head / tail)\n");
    printf("   3. Create or delete a file or folder\n");
    printf("   4. Move or rename a file or folder\n");
    printf("   5. My command shortcuts (aliases)\n");
    printf("\n   0. Log out\n");

    switch (readInt("What would you like to do? ", 0, 5)) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 2: viewFileContentPrompt(); break;
        case 3: createOrDeletePrompt(); break;
        case 4: moveFileOrDirectoryPrompt(); break;
        case 5: setAndUseAliases(); break;
    }
    pressEnter();
    return 1;
}
