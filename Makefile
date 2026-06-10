CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
TARGET   = build/budget
SRC      = src
BUILD    = build

SRCS = $(SRC)/main.cpp \
       $(SRC)/date.cpp \
       $(SRC)/transaction.cpp \
       $(SRC)/account.cpp \
       $(SRC)/budget_manager.cpp \
       $(SRC)/transaction_manager.cpp \
       $(SRC)/recurring.cpp \
       $(SRC)/savings_goal.cpp \
       $(SRC)/report_generator.cpp \
       $(SRC)/auth.cpp \
       $(SRC)/app.cpp \
       $(SRC)/tests.cpp

OBJS = $(patsubst $(SRC)/%.cpp,$(BUILD)/%.o,$(SRCS))

all: $(BUILD) $(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/%.o: $(SRC)/%.cpp
	$(CXX) $(CXXFLAGS) -I$(SRC) -c -o $@ $<

test: all
	./$(TARGET) --run-tests

clean:
	rm -f $(BUILD)/*.o $(TARGET)

.PHONY: all test clean
