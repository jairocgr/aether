# aether Makefile

VGRIND    = valgrind --leak-check=full

ifeq ($(VALGRIND), 1)
DBGFLAG   = -g
RUNNER    = $(VGRIND)
else
DBGFLAG=
RUNNER=
endif


SRC_DIR   = src
TEST_DIR  = test
BUILD_DIR = src
BINDIR    = bin

ifndef $(BIND_ADDR)
	BIND_ADDR = 127.0.0.1
endif

CC        = gcc
CFLAGS    = $(DBGFLAG) -std=gnu17 -Wall -I$(SRC_DIR) -I$(TEST_DIR)
LIBFLAGS  = -lm

SOURCES   := $(wildcard $(SRC_DIR)/*.c)
TESTS     := $(wildcard $(TEST_DIR)/*.c)
OBJECTS   := $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
TEST_OBJS := $(TESTS:$(TEST_DIR)/%.c=$(TEST_DIR)/%.o)
TEST_DEPS := $(TEST_DIR)/test_utils.o $(shell echo $(OBJECTS) | sed 's/$(SRC_DIR)\/main.o//g')

all: bin/aetherd

.PHONY: clean
clean:
	rm -rf $(OBJECTS) $(TEST_OBJS)
	rm -rf $(BINDIR)/test_*
	rm -rf $(BINDIR)/aetherd

$(OBJECTS): $(BUILD_DIR)/%.o : $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_OBJS): $(TEST_DIR)/%.o : $(TEST_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BINDIR):
	@mkdir -p $(BINDIR)

bin/test_%: $(BINDIR) $(OBJECTS) $(TEST_OBJS) $(BINDIR)
	$(CC) $(CFLAGS) $(TEST_DIR)/test_$*.o $(TEST_DEPS) $(LIBFLAGS) -o $@

bin/aetherd: $(BINDIR) $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) $(LIBFLAGS) -o $@

.PHONY: test
test: bin/test_$(UNIT)
	$(RUNNER) ./bin/test_$(UNIT)

.PHONY: run
run: clean bin/aetherd
	$(RUNNER) ./bin/aetherd -b $(BIND_ADDR)
