CC = /home/mfxt/Документы/c_compiler_amd/aocc-compiler-5.1.0/bin/clang
CFLAGS = -Wall -Wextra -O2 -I./source
BUILDDIR = builddir
EXECDIR = executable
TARGET = $(EXECDIR)/nocpy

SOURCES := $(shell find source -name '*.c')

OBJECTS := $(addprefix $(BUILDDIR)/, $(patsubst %.c,%.o, $(notdir $(SOURCES))))


all: $(TARGET)

$(TARGET): $(OBJECTS) | $(EXECDIR)
	$(CC) $^ -o $@

$(BUILDDIR)/%.o: source/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR):
	mkdir -p $@

$(EXECDIR):
	mkdir -p $@

clean:
	rm -rf $(BUILDDIR) $(EXECDIR)

.PHONY: all clean
