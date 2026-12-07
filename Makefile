CC = gcc
CFLAGS = -Wall -Wextra -std=c11
SRCS = src/graph.c src/storage.c src/main.c
OBJS = $(SRCS:.c=.o)
TARGET = pincer

.PHONY: all run demo clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	@mkdir -p docs
	./$(TARGET) < tests/demo_input.txt > docs/sample_run.txt
	@echo "Demo complete. Output saved to docs/sample_run.txt"

clean:
	rm -f $(OBJS) $(TARGET)
