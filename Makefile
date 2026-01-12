CC = mpicc
CFLAGS = -Wall -Wextra -fopenmp -O2
LDFLAGS = -fopenmp

SRC_DIR = src
OBJ_DIR = obj
BIN = fire_sim

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(BIN) output_*.dat simulation.mp4

run: $(BIN)
	mpirun -np 4 ./$(BIN) config/default.conf

# Help rule
help:
	@echo "Available targets:"
	@echo "  all      : Build the executable"
	@echo "  clean    : Remove build files and outputs"
	@echo "  run      : Run with default config and 4 processes"
