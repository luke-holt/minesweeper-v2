#!/usr/bin/env sh

gcc \
    -o minesweeper \
    src/glad/src/gl.c src/util.c src/render.c main.c \
    -Isrc -Isrc/glad/include \
    -lSDL3 -lGL -lm \
    -g -Wall

