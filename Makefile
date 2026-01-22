# Compiler
CXX = g++
CXXFLAGS = -Wall -Werror

# Directories
TASK1_DIR = Task1
TASK2_DIR = Task2

# Executable names
MMCOPIER = mmcopier
MSCOPIER = mscopier

# All build
all: $(TASK1_DIR)/$(MMCOPIER) $(TASK2_DIR)/$(MSCOPIER)

# Task1: Build mmcopier
$(TASK1_DIR)/$(MMCOPIER): $(TASK1_DIR)/$(MMCOPIER).o
	$(CXX) $(CXXFLAGS) -o $@ $^

$(TASK1_DIR)/$(MMCOPIER).o: $(TASK1_DIR)/$(MMCOPIER).cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Task2: Build mscopier
$(TASK2_DIR)/$(MSCOPIER): $(TASK2_DIR)/$(MSCOPIER).o
	$(CXX) $(CXXFLAGS) -o $@ $^

$(TASK2_DIR)/$(MSCOPIER).o: $(TASK2_DIR)/$(MSCOPIER).cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Clean build artifacts
clean:
	rm -f $(TASK1_DIR)/*.o $(TASK1_DIR)/$(MMCOPIER)
	rm -f $(TASK2_DIR)/*.o $(TASK2_DIR)/$(MSCOPIER)
