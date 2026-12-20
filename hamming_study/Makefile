CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
PYTHON   ?= python3

BUILD_DIR   := build
RESULTS_DIR := results

BIN_01 := $(BUILD_DIR)/01_hamming_bsc_simulation
BIN_02 := $(BUILD_DIR)/02_verify_10_problems

.PHONY: all build run checksums clean

all: build run checksums

build: $(BIN_01) $(BIN_02)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(RESULTS_DIR):
	mkdir -p $(RESULTS_DIR)

$(BIN_01): src/01_hamming_bsc_simulation.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN_02): src/02_verify_10_problems.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

run: build | $(RESULTS_DIR)
	./$(BIN_01) $(RESULTS_DIR)/ber_simulation_results.csv > $(RESULTS_DIR)/log_01_hamming_simulation.txt
	./$(BIN_02) > $(RESULTS_DIR)/log_02_verify_10_problems.txt
	$(PYTHON) src/03_independent_math_check.py > $(RESULTS_DIR)/log_03_independent_python_check.txt

checksums: | $(RESULTS_DIR)
	$(PYTHON) -c "import hashlib, pathlib; files = ['ber_simulation_results.csv', 'log_01_hamming_simulation.txt', 'log_02_verify_10_problems.txt', 'log_03_independent_python_check.txt']; p = pathlib.Path('$(RESULTS_DIR)'); lines = [f'{hashlib.sha256((p / f).read_bytes()).hexdigest()}  {f}' for f in files]; (p / 'verification_checksums.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')"

clean:
	rm -rf $(BUILD_DIR)
