CC      ?= cc
CFLAGS  ?= -g -O1
WARN     = -std=gnu11 -Wall -Wextra -Werror
BUILD    = build
EXEC     = code_correcteur.out
LIB_SRCS = vecteurs.c mots.c codage.c controle.c bruitage.c correction_decodage.c
DEPS     = code_correcteur.h
TEST_SRC = tests/test_code_correcteur.c
SAN      = -fsanitize=address,undefined -fno-sanitize-recover=all

COVERAGE_MIN ?= 90

# clang-tidy installed with pip does not know where the macOS SDK is
ifeq ($(shell uname -s),Darwin)
TIDY_FLAGS = -isysroot $(shell xcrun --show-sdk-path)
endif

all: $(EXEC)

# Demo program
$(EXEC): main.c $(LIB_SRCS) $(DEPS)
	$(CC) $(WARN) $(CFLAGS) main.c $(LIB_SRCS) -o $@

run: $(EXEC)
	./$(EXEC)

$(BUILD):
	mkdir -p $@

test: | $(BUILD)
	$(CC) $(WARN) $(CFLAGS) $(TEST_SRC) $(LIB_SRCS) -o $(BUILD)/tests
	./$(BUILD)/tests

# Same tests, plus the demo, under AddressSanitizer and UBSan
sanitize: | $(BUILD)
	$(CC) $(WARN) $(CFLAGS) $(SAN) $(TEST_SRC) $(LIB_SRCS) -o $(BUILD)/tests-san
	./$(BUILD)/tests-san
	$(CC) $(WARN) $(CFLAGS) $(SAN) main.c $(LIB_SRCS) -o $(BUILD)/demo-san
	./$(BUILD)/demo-san > /dev/null

# Needs gcovr (pip install gcovr)
coverage: | $(BUILD)
	rm -f $(BUILD)/*.gcda $(BUILD)/*.gcno
	$(CC) $(WARN) -g -O0 --coverage $(TEST_SRC) $(LIB_SRCS) -o $(BUILD)/tests-cov
	./$(BUILD)/tests-cov
	gcovr --root . --exclude tests --print-summary --txt \
		--fail-under-line $(COVERAGE_MIN) $(BUILD)

lint:
	clang-tidy --quiet main.c $(LIB_SRCS) -- -std=gnu11 $(TIDY_FLAGS)

clean:
	rm -rf $(BUILD) $(EXEC) *.o

.PHONY: all run test sanitize coverage lint clean
