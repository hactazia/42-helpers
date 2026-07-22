CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
OUTDIR = out
SRCDIR = src
OBJDIR = obj
MAKER_SRCS = $(SRCDIR)/main.c $(SRCDIR)/config.c $(SRCDIR)/process.c $(SRCDIR)/build.c $(SRCDIR)/strip.c
ECC_SRCS = $(SRCDIR)/brun.c
ATEST_SRCS = $(SRCDIR)/acom.c
MAKER_OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(MAKER_SRCS))
ECC_OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(ECC_SRCS))
ATEST_OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(ATEST_SRCS))
DEPS = $(SRCDIR)/maker.h

.PHONY: all clean

all: $(OUTDIR)/maker $(OUTDIR)/brun $(OUTDIR)/acom

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OUTDIR):
	mkdir -p $(OUTDIR)

$(OBJDIR)/%.o: $(SRCDIR)/%.c $(DEPS) | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUTDIR)/maker: $(MAKER_OBJS) | $(OUTDIR)
	$(CC) $(CFLAGS) -o $@ $^

$(OUTDIR)/brun: $(ECC_OBJS) $(OBJDIR)/config.o $(OBJDIR)/strip.o | $(OUTDIR)
	$(CC) $(CFLAGS) -o $@ $^

$(OUTDIR)/acom: $(ATEST_OBJS) $(OBJDIR)/config.o $(OBJDIR)/strip.o | $(OUTDIR)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -rf $(OBJDIR) $(OUTDIR)
