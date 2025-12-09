BUILD_DIR = build
EXECUTABLE = $(BUILD_DIR)/u8_test

.PHONY: clean build run

# clean directory
clean:
	rm -rf $(BUILD_DIR)

# build project with any additional arg provided in command line
build: clean
	cmake -S . -B $(BUILD_DIR) $(ARGS)
	cmake --build $(BUILD_DIR)

# run project if test is built
run:
	@if [ -f "$(EXECUTABLE)" ]; then \
		echo "🚀 Running tests..."; \
		./$(EXECUTABLE); \
	else \
		echo "❌ Error: Can't find '$(EXECUTABLE)'"; \
		echo "💡 Tip: Try running: make build ARGS=\"-DU8ILITY_BUILD_EXAMPLES=ON\""; \
		exit 1; \
	fi