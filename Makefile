CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -O2
TEST_CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -O0 -fprofile-arcs -ftest-coverage
LDFLAGS = -fprofile-arcs -ftest-coverage

TARGET = libring_buffer.a
TEST_TARGET = test_ring_buffer
BUILD_DIR = build
TEST_DIR = tests

SRC = ring_buffer.c
OBJ = $(SRC:.c=.o)
TEST_SRC = test_ring_buffer.c
TEST_OBJ = $(TEST_SRC:.c=.o)

.PHONY: all test clean coverage

all: $(TARGET)

$(TARGET): $(OBJ)
	ar rcs $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	@mkdir -p $(TEST_DIR)/results
	@./$(TEST_TARGET) 2>&1 | tee $(TEST_DIR)/results/$$(date +%Y-%m-%d_%H-%M)_unit.md
	@echo "テスト実行結果を $(TEST_DIR)/results/$$(date +%Y-%m-%d_%H-%M)_unit.md に保存しました"

$(TEST_TARGET): $(TEST_OBJ) $(TARGET)
	$(CC) $(TEST_CFLAGS) $(TEST_OBJ) -L. -lring_buffer -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(TEST_CFLAGS) -c $< -o $@

coverage: test
	@mkdir -p $(TEST_DIR)/coverage
	@lcov --capture --directory . --output-file $(TEST_DIR)/coverage/coverage.info
	@lcov --remove $(TEST_DIR)/coverage/coverage.info '/usr/*' --output-file $(TEST_DIR)/coverage/coverage.filtered.info
	@genhtml $(TEST_DIR)/coverage/coverage.filtered.info --output-dir $(TEST_DIR)/coverage
	@echo "カバレッジレポートを生成しました: $(TEST_DIR)/coverage/index.html"

clean:
	rm -f $(OBJ) $(TARGET) $(TEST_OBJ) $(TEST_TARGET) *.gcda *.gcno *.gcov
	rm -rf $(BUILD_DIR) $(TEST_DIR)/coverage
	rm -rf $(TEST_DIR)/results