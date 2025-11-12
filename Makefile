# ───────────────────────── Compiler ───────────────────────────────────
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -Iinclude -MMD -MP

# ───────────────────────── Library flags via pkg-config ───────────────
# curl
CURL_CFLAGS := $(shell pkg-config --cflags libcurl 2>/dev/null)
CURL_LIBS   := $(shell pkg-config --libs   libcurl 2>/dev/null)
ifeq ($(CURL_LIBS),)     # fallback if pkg-config missing
  CURL_LIBS = -lcurl
endif

# libssh2
SSH_CFLAGS  := $(shell pkg-config --cflags libssh2 2>/dev/null)
SSH_LIBS    := $(shell pkg-config --libs   libssh2 2>/dev/null)
ifeq ($(SSH_LIBS),)
  SSH_LIBS = -lssh2
endif

CXXFLAGS += $(CURL_CFLAGS) $(SSH_CFLAGS)
LDFLAGS  ?= $(CURL_LIBS) $(SSH_LIBS) -lpthread

# ───────────────────────── Directories / names ────────────────────────
SRC_DIR   := src
BUILD_DIR := build
BIN_DIR   := bin
TARGET    := $(BIN_DIR)/shell

# ───────────────────────── File discovery (recursive) ─────────────────
SOURCES := $(shell find $(SRC_DIR) -name '*.cpp')
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS    := $(OBJECTS:.o=.d)

# ───────────────────────── Default build = release ────────────────────
.PHONY: all
all: CXXFLAGS += -O2
all: $(TARGET)

# ───────────────────────── Debug build helper ─────────────────────────
.PHONY: debug
debug: CXXFLAGS += -O0 -g3 -DDEBUG
debug: rebuild

# ───────────────────────── Link step ──────────────────────────────────
$(TARGET): $(OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $^ $(LDFLAGS) -o $@

# ───────────────────────── Compile step with deps ─────────────────────
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# ───────────────────────── Auto-include generated .d files ────────────
-include $(DEPS)

# ───────────────────────── Convenience targets ────────────────────────
.PHONY: run
run: $(TARGET)
	@$(TARGET)

.PHONY: rebuild
rebuild: clean all

.PHONY: clean clear
clean clear:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
