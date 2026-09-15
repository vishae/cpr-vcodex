#pragma once
#include <cstdio>
#define LOG_DBG(tag, ...) do { } while (0)
#define LOG_INF(tag, ...) do { } while (0)
#define LOG_ERR(tag, ...) do { fprintf(stderr, "[ERR][%s] ", tag); fprintf(stderr, __VA_ARGS__); fprintf(stderr, "\n"); } while (0)
