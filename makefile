# Smart Classroom Resource Manager - Makefile
# BCS-4D: 24K-0794, 24K-0889, 24K-0861

CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread
LDFLAGS = -lcsfml-graphics -lcsfml-window -lcsfml-system -lpthread -lrt

INCDIR  = include
SRCDIR  = src
OBJDIR  = obj
BINDIR  = bin

TARGET  = $(BINDIR)/scrm

SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SOURCES))

.PHONY: all clean run dirs

all: dirs $(TARGET)

dirs:
	@mkdir -p $(OBJDIR) $(BINDIR) data

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -I$(INCDIR) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(BINDIR) data/*.txt
	@echo "Cleaned."

run: all
	./$(TARGET)