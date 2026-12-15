CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -O2
SOURCES := $(wildcard src/*.cpp)
HEADERS := $(wildcard src/*.hpp)

.PHONY: all clean test test-sanitize
all: build/fatfs
build/fatfs: $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@
test: build/fatfs
	python3 tests/integration.py ./build/fatfs
build/fatfs-sanitize: $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer $(SOURCES) -o $@
test-sanitize: build/fatfs-sanitize
	python3 tests/integration.py ./build/fatfs-sanitize
clean:
	rm -rf build
