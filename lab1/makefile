CC = gcc
TARGET = lab1
SRCS = lab1.c message.c
OBJS = lab1.o message.o
all: $(TARGET)
%.o: %.c
	$(CC) -c $< -o $@
$(TARGET): $(OBJS)
	$(CC) -o $(TARGET) $(OBJS)
clean:
	rm -f $(OBJS) $(TARGET)