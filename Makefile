CC      ?= cc
CXX     ?= c++
CFLAGS  ?= -O2 -g -std=c99 -Wall -Wextra
SAN      = -fsanitize=address,undefined -fno-omit-frame-pointer
ROUNDS  ?= 100000
BUILD    = build

.PHONY: all tables test bench clean

all: test

# the generated tables in the header (entities): generated again
tables:
	python3 tools/gen_tables.py

$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/api: tests/api.c pocketxml.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/fuzz: tests/fuzz.c pocketxml.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/cxx: tests/api.c pocketxml.h | $(BUILD)
	$(CXX) -O1 -x c++ -std=c++11 -Wall $< -o $@
$(BUILD)/dump: tests/dump.c pocketxml.h | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@
$(BUILD)/bench: tests/bench.c pocketxml.h | $(BUILD)
	$(CC) -O3 -std=c99 $< -o $@

test: $(BUILD)/api $(BUILD)/cxx $(BUILD)/fuzz $(BUILD)/dump
	$(BUILD)/api
	$(BUILD)/cxx
	$(BUILD)/fuzz $(ROUNDS)

# bench FILES="a.xml b.html"  (.html: read as HTML)
bench: $(BUILD)/bench
	$(BUILD)/bench $(FILES)

clean:
	rm -rf $(BUILD)
