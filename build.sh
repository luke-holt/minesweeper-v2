#!/usr/bin/env sh

gcc \
    -o minesweeper \
    src/glad.c src/util.c src/render.c main.c \
    -Isrc \
    -lSDL3 -lGL -lm \
    -g -Wall

