CC ?= cc
CFLAGS ?= -O2
WARN = -std=c11 -pedantic -Wall -Wextra -Werror
BUILD = build-host
.PHONY: test test-sanitize clean
test: $(BUILD)/test_library $(BUILD)/test_scan $(BUILD)/test_library_config
	./$(BUILD)/test_library
	./$(BUILD)/test_scan
	./$(BUILD)/test_library_config
$(BUILD)/test_library: src/core/library.c src/core/library.h tests/test_library.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core src/core/library.c tests/test_library.c -o $@
$(BUILD)/test_scan: src/core/library.c src/core/library.h src/discovery/scan.c src/discovery/scan.h tests/test_scan.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery src/core/library.c src/discovery/scan.c tests/test_scan.c -o $@
$(BUILD)/test_library_config: src/core/library.c src/core/library.h tests/test_library_config.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core src/core/library.c tests/test_library_config.c -o $@
test-sanitize:
	mkdir -p $(BUILD)
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core src/core/library.c tests/test_library.c -o $(BUILD)/test_library_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_library_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery src/core/library.c src/discovery/scan.c tests/test_scan.c -o $(BUILD)/test_scan_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_scan_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core src/core/library.c tests/test_library_config.c -o $(BUILD)/test_library_config_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_library_config_sanitize
clean:
	rm -rf $(BUILD)
