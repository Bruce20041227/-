# Makefile for RSA encryption/decryption program

CC = gcc
CFLAGS = -Wall -I./openssl/include
LDFLAGS = -L./openssl -lssl -lcrypto
TARGET = RSA.exe
SOURCE = RSA.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

clean:
	del /Q $(TARGET) public_key.pem private_key.pem 2>nul

run: $(TARGET)
	.\$(TARGET)

.PHONY: all clean run
