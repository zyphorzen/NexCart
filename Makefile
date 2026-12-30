BUILD_DIR ?= build
BUILD_TYPE ?= Debug
PORT ?= 8080

.PHONY: configure build test run clean

configure:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: configure
	cmake --build $(BUILD_DIR)

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

run: build
	NEXCART_PORT=$(PORT) $(BUILD_DIR)/bin/nexcart_backend

clean:
	rm -rf $(BUILD_DIR)
