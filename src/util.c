#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

void
die(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);

	if (fmt[0] && fmt[strlen(fmt)-1] == ':') {
		fputc(' ', stderr);
		perror(NULL);
	} else {
		fputc('\n', stderr);
	}

	exit(1);
}

void *
ecalloc(int nmemb, int size)
{
    void *p;
    p = calloc(nmemb, size);
    if (!p) die("calloc:");
    return p;
}

void *
erealloc(void *ptr, int size)
{
    void *p;
    p = realloc(ptr, size);
    if (!p) die("realloc:");
    return p;
}

char *
util_load_file(const char *path)
{
    int ret, size;
    FILE *fp;
    char *data;
    size_t len;

    fp = fopen(path, "r");
    if (fp == NULL) die("fopen:");

    ret = fseek(fp, 0, SEEK_END);
    if (ret != 0) {
        fclose(fp);
        die("fseek:");
    }

    size = ftell(fp);
    if (size == -1) {
        fclose(fp);
        die("ftell:");
    }

    data = ecalloc(size + 1, sizeof(*data));

    ret = fseek(fp, 0, SEEK_SET);
    if (ret != 0) {
        free(data);
        fclose(fp);
        die("fseek:");
    }

    len = fread(data, sizeof(*data), size, fp);
    if (ferror(fp) != 0) {
        free(data);
        fclose(fp);
        die("fread:");
    }

    data[len] = '\0';

    return data;
}
