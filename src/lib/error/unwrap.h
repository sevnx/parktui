#pragma once

#include <stddef.h>

void* unwrap_ptr(void* ptr, const char* expr);

#define UNWRAP_PTR(ptr) unwrap_ptr((ptr), #ptr)

int unwrap_result(int result, const char* expr);

#define UNWRAP_RESULT(result) unwrap_result((result), #result)
