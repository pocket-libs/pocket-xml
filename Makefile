CC      ?= cc
CFLAGS  ?= -O2 -g -std=c99 -Wall -Wextra
SAN      = -fsanitize=address,undefined -fno-omit-frame-pointer
ROUNDS  ?= 100000
BUILD    = build

.PHONY: all header test bench clean

all: test

# pocketxml.h is made from pocketxml.h.in & the generated entity table
header: pocketxml.h
pocketxml.h: pocketxml.h.in tools/build.py tools/gen_entities.py
	python3 tools/build.py

$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/api: tests/api.c pocketxml.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/fuzz: tests/fuzz.c pocketxml.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/cxx: tests/api.c pocketxml.h | $(BUILD)
	c++ -O1 -x c++ -std=c++11 -Wall $< -o $@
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
