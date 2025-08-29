CC = gcc
CFLAGS = -Wall -Wextra -O2 -g -std=c99 -D_GNU_SOURCE
LDFLAGS = -lpthread -lm

# 源文件目录
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

# 源文件
SERVER_SRCS = $(SRC_DIR)/main.c \
              $(SRC_DIR)/server.c \
              $(SRC_DIR)/epoll_handler.c \
              $(SRC_DIR)/thread_pool.c \
              $(SRC_DIR)/http_parser.c \
              $(SRC_DIR)/http_handler.c \
              $(SRC_DIR)/static_handler.c \
              $(SRC_DIR)/utils.c

# 目标文件
SERVER_OBJS = $(SERVER_SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# 可执行文件
SERVER_BIN = $(BIN_DIR)/server

# 默认目标
all: $(SERVER_BIN)

# 创建目录
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# 编译服务器
$(SERVER_BIN): $(SERVER_OBJS) | $(BIN_DIR)
	$(CC) $(SERVER_OBJS) -o $@ $(LDFLAGS)

# 编译目标文件
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

# 安装
install: $(SERVER_BIN)
	cp $(SERVER_BIN) /usr/local/bin/

# 运行
run: $(SERVER_BIN)
	./$(SERVER_BIN)

# 调试
debug: CFLAGS += -DDEBUG -g3
debug: $(SERVER_BIN)

.PHONY: all clean install run debug
