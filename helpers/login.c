#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <unistd.h>
#include <limits.h>
#include <termios.h>
#include <crypt.h>
#include <sys/stat.h>
#include "login.h"

#define HASH_LEN 128

static char credPath[PATH_MAX + 32];

static int saveAccount(const char *username, const char *password, const char *role) {
    char *salt = crypt_gensalt("$6$", 0, NULL, 0);
    char *hash = salt ? crypt(password, salt) : NULL;
    if (!hash || hash[0] != '$') {
        printf("Could not protect the password.\n");
        return 0;
    }

    FILE *f = fopen(credPath, "a");
    if (!f) {
        perror("credentials.csv");
        return 0;
    }
    fprintf(f, "%s,%s,%s\n", username, hash, role);
    fclose(f);
    return 1;
}

static int passwordMatches(const char *password, const char *storedHash) {
    char *hash = crypt(password, storedHash);
    return hash && !strcmp(hash, storedHash);
}

void initCredentials(void) {
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof(cwd))) {
        perror("getcwd");
        exit(1);
    }
    snprintf(credPath, sizeof(credPath), "%s/credentials.csv", cwd);
    if (access(credPath, F_OK) != 0) {
        FILE *f = fopen(credPath, "w");
        if (!f) {
            perror("credentials.csv");
            exit(1);
        }
        fprintf(f, "username,password_hash,role\n");
        fclose(f);
        saveAccount("admin", "admin123", "admin");
        saveAccount("driver1", "1234", "driver");
        saveAccount("passenger1", "1234", "passenger");
    }
    chmod(credPath, 0600);
}

static int validRole(const char *role) {
    return !strcmp(role, "admin") || !strcmp(role, "driver") || !strcmp(role, "passenger");
}

static int validUsername(const char *s) {
    size_t n = strlen(s);
    if (n < 2 || n > 20 || !islower((unsigned char)s[0])) return 0;
    for (; *s; s++)
        if (!islower((unsigned char)*s) && !isdigit((unsigned char)*s) && *s != '_') return 0;
    return 1;
}

static int validPassword(const char *s) {
    size_t n = strlen(s);
    if (n < 3 || n > 30) return 0;
    for (; *s; s++)
        if (*s == ',' || isspace((unsigned char)*s) || !isprint((unsigned char)*s)) return 0;
    return 1;
}

static int findUser(const char *username, char *password, char *role) {
    FILE *f = fopen(credPath, "r");
    if (!f) return 0;

    char line[256], u[64], p[HASH_LEN], r[32];
    int found = 0, firstLine = 1;
    while (!found && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (firstLine) {
            firstLine = 0;
            if (!strncmp(line, "username,", 9)) continue;
        }
        if (sscanf(line, "%63[^,],%127[^,],%31s", u, p, r) == 3 && !strcmp(u, username)) {
            if (password) strcpy(password, p);
            if (role) strcpy(role, r);
            found = 1;
        }
    }
    fclose(f);
    return found;
}

static void fillUser(User *u, const char *username, const char *role) {
    snprintf(u->username, sizeof(u->username), "%s", username);
    snprintf(u->role, sizeof(u->role), "%s", role);
    snprintf(u->linuxUser, sizeof(u->linuxUser), LINUX_PREFIX "%s", username);
    if (!strcmp(role, "admin"))
        snprintf(u->home, sizeof(u->home), ADMIN_DIR);
    else if (!strcmp(role, "driver"))
        snprintf(u->home, sizeof(u->home), DRIVERS_DIR "/%s", username);
    else
        snprintf(u->home, sizeof(u->home), PASSENGERS_DIR "/%s", username);
}

static void readPassword(const char *prompt, char *buf, size_t size) {
    struct termios oldt, newt;
    int tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0;
    void (*oldInt)(int) = signal(SIGINT, SIG_IGN);

    if (tty) {
        newt = oldt;
        newt.c_lflag &= ~ECHO;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    printf("%s", prompt);
    fflush(stdout);
    char *ok = fgets(buf, size, stdin);
    if (tty) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        printf("\n");
    }
    signal(SIGINT, oldInt);

    if (!ok) {
        printf("\nInput closed. Goodbye!\n");
        exit(0);
    }
    if (!strchr(buf, '\n') && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

int loginUser(User *u) {
    char username[INPUT_LEN], password[INPUT_LEN], stored[HASH_LEN], role[32];
    readNonEmpty("Username: ", username, sizeof(username));
    readPassword("Password: ", password, sizeof(password));

    if (!validUsername(username) || !findUser(username, stored, role) ||
        !passwordMatches(password, stored) || !validRole(role)) {
        printf("Login failed: invalid username or password.\n");
        return 0;
    }
    fillUser(u, username, role);
    printf("Login successful. Welcome %s (%s)!\n", username, role);
    return 1;
}

int registerUser(User *u) {
    char username[INPUT_LEN], password[INPUT_LEN], confirm[INPUT_LEN];

    readNonEmpty("Choose a username (2-20 chars: lowercase letters, digits, _): ", username, sizeof(username));
    if (!validUsername(username)) {
        printf("Invalid username. It must start with a lowercase letter and use only a-z, 0-9 or _.\n");
        return 0;
    }
    if (findUser(username, NULL, NULL)) {
        printf("Username '%s' already exists. Please choose another one.\n", username);
        return 0;
    }

    readPassword("Choose a password (3-30 chars, no spaces or commas): ", password, sizeof(password));
    if (!validPassword(password)) {
        printf("Invalid password. Use 3-30 characters without spaces or commas.\n");
        return 0;
    }
    readPassword("Confirm password: ", confirm, sizeof(confirm));
    if (strcmp(password, confirm)) {
        printf("Passwords do not match.\n");
        return 0;
    }

    printf("Choose your role:\n  1. Driver\n  2. Passenger\n");
    const char *role = readInt("Enter your choice: ", 1, 2) == 1 ? "driver" : "passenger";

    if (!saveAccount(username, password, role)) return 0;

    fillUser(u, username, role);
    printf("Registration successful. Welcome %s (%s)!\n", username, role);
    return 1;
}
