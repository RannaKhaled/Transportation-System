CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99
TARGET = transport_system

SOURCES = main.c helpers/utils.c helpers/login.c helpers/setup.c helpers/directory.c \
          helpers/permissions.c helpers/commands.c helpers/booking.c \
          helpers/menus/admin.c helpers/menus/driver.c helpers/menus/passenger.c

all: $(TARGET)

$(TARGET): $(SOURCES) helpers/*.h helpers/menus/*.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) -lcrypt

run: $(TARGET)
	sudo ./$(TARGET)

clean:
	rm -f $(TARGET)

reset:
	sudo bash -c 'for u in $$(getent passwd | cut -d: -f1 | grep "^tr_"); do userdel $$u; done; \
	for g in tr_admins tr_drivers tr_passengers; do groupdel $$g 2>/dev/null; done; rm -rf /transportation'
	@echo "System reset. Accounts in credentials.csv are recreated on their next login."

.PHONY: all run clean reset
