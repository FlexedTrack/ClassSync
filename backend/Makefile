CXX      := g++
CXXFLAGS := -std=c++20 -O1 -Wall -Wextra -MMD -MP
CPPFLAGS := -DASIO_STANDALONE -Isrc -isystem third_party -isystem third_party/asio

ifeq ($(OS),Windows_NT)
  SHELL    := cmd.exe
  EXE      := .exe
  CPPFLAGS += -D_WIN32_WINNT=0x0A00
  LDFLAGS  := -static
  LDLIBS   := -lsqlite3 -lcrypto -lws2_32 -lmswsock -lcrypt32
  MAKE_DIR  = if not exist build mkdir build
  CLEAN     = if exist build rmdir /S /Q build
  RUN      := build\\
else
  LDLIBS   := -lsqlite3 -lcrypto -lpthread
  MAKE_DIR  = mkdir -p build
  CLEAN     = rm -rf build
  RUN      := ./build/
endif

SHARED := build/auth.o build/database.o build/routes.o build/schedule.o

.PHONY: all run test clean

all: build/server$(EXE)

run: build/server$(EXE)
	$(RUN)server$(EXE)

test: build/tests$(EXE)
	$(RUN)tests$(EXE)

build/server$(EXE): build/main.o $(SHARED)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

build/tests$(EXE): build/tests.o $(SHARED)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build/%.o: tests/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build:
	$(MAKE_DIR)

clean:
	$(CLEAN)

-include $(wildcard build/*.d)
