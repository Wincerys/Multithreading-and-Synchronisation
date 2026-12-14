CXX      ?= g++
CXXFLAGS ?= -Wall -Wextra -Werror -std=c++17 -O2
# Every build needs pthreads. `override` keeps the flag even when CXXFLAGS is
# set on the command line (e.g. `make CXXFLAGS=-g`).
override CXXFLAGS += -pthread

MMCOPIER := Task1/mmcopier
MSCOPIER := Task2/mscopier

TSAN_FLAGS := -Wall -Wextra -Werror -std=c++17 -O1 -g -fsanitize=thread

.PHONY: all clean test tsan

all: $(MMCOPIER) $(MSCOPIER)

$(MMCOPIER): Task1/mmcopier.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

$(MSCOPIER): Task2/mscopier.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

# Build, then run both copiers against known inputs and compare the output
test: all
	./run_tests.sh

# Rebuild with ThreadSanitizer and run the tests to catch data races
tsan: clean
	$(MAKE) CXXFLAGS="$(TSAN_FLAGS)" test

clean:
	rm -f $(MMCOPIER) $(MSCOPIER) Task1/*.o Task2/*.o
	rm -rf test-out
