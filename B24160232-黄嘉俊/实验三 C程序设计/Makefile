CC = gcc
CFLAGS = -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -O2
PROGRAMS = show_file list_files change_dir
.PHONY: all clean clean-objects
all: $(PROGRAMS)
%: %.o
	$(CC) $(CFLAGS) $< -o $@
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
clean-objects:
	rm -f *.o
clean: clean-objects
	rm -f $(PROGRAMS)
.SECONDARY: $(addsuffix .o,$(PROGRAMS))
