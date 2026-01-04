#include "string_builder.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

NSERVER_API string_builder_t* string_builder_create(uint64_t initial_capacity) {
    string_builder_t* builder = (string_builder_t*)malloc(sizeof(string_builder_t));
    if (!builder) return NULL;

    uint64_t capacity = (initial_capacity > 0) ? initial_capacity : 16;

    builder->buffer = (char*)malloc(capacity);
    if (!builder->buffer) {
        free(builder);
        return NULL;
    }

    builder->capacity = capacity;
    builder->length = 0;

    return builder;
}

NSERVER_API string_builder_t* string_builder_create_default(void) {
    return string_builder_create(16);
}

NSERVER_API void string_builder_destroy(string_builder_t* builder) {
    if (builder) {
        free(builder->buffer);
        free(builder);
    }
}

NSERVER_API uint64_t string_builder_length(const string_builder_t* builder) {
    return builder ? builder->length : 0;
}

NSERVER_API uint64_t string_builder_capacity(const string_builder_t* builder) {
    return builder ? builder->capacity : 0;
}

NSERVER_API bool string_builder_is_empty(const string_builder_t* builder) {
    return builder ? builder->length == 0 : true;
}

NSERVER_API void string_builder_clear(string_builder_t* builder) {
    if (builder) {
        builder->length = 0;
        if (builder->buffer) {
            builder->buffer[0] = '\0';
        }
    }
}

NSERVER_API void string_builder_shrink_to_fit(string_builder_t* builder) {
    if (!builder) return;

    if (builder->length + 1 < builder->capacity) {
        char* new_buffer = (char*)realloc(builder->buffer, builder->length + 1);
        if (new_buffer) {
            builder->buffer = new_buffer;
            builder->capacity = builder->length + 1;
        }
    }
}

NSERVER_API string_builder_t* string_builder_append_cstr(string_builder_t* builder, const char* cstr) {
    if (!builder || !cstr) return builder;
    if (*cstr == '\0') return builder;

    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) return builder;

    if (string_builder_ensure_capacity(builder, builder->length + cstr_len) != 0) {
        return builder;
    }

    memcpy(builder->buffer + builder->length, cstr, cstr_len);
    builder->length += cstr_len;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_append_char(string_builder_t* builder, char c) {
    if (!builder) return builder;

    if (string_builder_ensure_capacity(builder, builder->length + 1) != 0) {
        return builder;
    }

    builder->buffer[builder->length++] = c;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_append_string(string_builder_t* builder, const nstring_t* str) {
    if (!builder || !str) return builder;
    return string_builder_append_cstr(builder, str->data);
}

NSERVER_API string_builder_t* string_builder_append_view(string_builder_t* builder, const string_view_t* view) {
    if (!builder || !view) return builder;
    return string_builder_append_bytes(builder, (const char*)view->data, view->length);
}

NSERVER_API string_builder_t* string_builder_append_bytes(string_builder_t* builder, const char* bytes, uint64_t length) {
    if (!builder || !bytes) return builder;
    if (length == 0) return builder;

    if (string_builder_ensure_capacity(builder, builder->length + length) != 0) {
        return builder;
    }

    memcpy(builder->buffer + builder->length, bytes, length);
    builder->length += length;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_append_int(string_builder_t* builder, int value) {
    if (!builder) return builder;

    char temp[32];
    int len = snprintf(temp, sizeof(temp), "%d", value);

    if (len <= 0) {
        return builder;
    }

    return string_builder_append_bytes(builder, temp, len);
}

NSERVER_API string_builder_t* string_builder_append_uint(string_builder_t* builder, uint64_t value) {
    if (!builder) return builder;

    char temp[32];
    int len = snprintf(temp, sizeof(temp), "%lu", (unsigned long)value);

    if (len <= 0) {
        return builder;
    }

    return string_builder_append_bytes(builder, temp, len);
}

NSERVER_API string_builder_t* string_builder_append_double(string_builder_t* builder, double value) {
    if (!builder) return builder;

    char temp[64];
    int len = snprintf(temp, sizeof(temp), "%f", value);

    if (len <= 0) {
        return builder;
    }

    return string_builder_append_bytes(builder, temp, len);
}

NSERVER_API string_builder_t* string_builder_append_bool(string_builder_t* builder, bool value) {
    return string_builder_append_cstr(builder, value ? "true" : "false");
}

NSERVER_API string_builder_t* string_builder_append_format(string_builder_t* builder, const char* format, ...) {
    if (!builder || !format) return builder;

    va_list args;
    va_start(args, format);
    string_builder_t* result = string_builder_append_format_v(builder, format, args);
    va_end(args);

    return result;
}

NSERVER_API string_builder_t* string_builder_append_format_v(string_builder_t* builder, const char* format, va_list args) {
    if (!builder || !format) return builder;

    va_list args_copy;
    va_copy(args_copy, args);
    int estimated_len = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);

    if (estimated_len < 0) {
        return builder;
    }

    if (string_builder_ensure_capacity(builder, builder->length + estimated_len) != 0) {
        return builder;
    }

    int actual_len = vsnprintf(builder->buffer + builder->length, 
                                 builder->capacity - builder->length, 
                                 format, args);
    if (actual_len < 0) {
        return builder;
    }

    builder->length += actual_len;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_insert_cstr(string_builder_t* builder, uint64_t pos, const char* cstr) {
    if (!builder || !cstr) return builder;
    if (*cstr == '\0') return builder;

    if (pos > builder->length) {
        pos = builder->length;
    }

    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) return builder;

    if (string_builder_ensure_capacity(builder, builder->length + cstr_len) != 0) {
        return builder;
    }

    char* data = builder->buffer;
    if (pos < builder->length) {
        memmove(data + pos + cstr_len, data + pos, 
                 (builder->length - pos) * sizeof(char));
    }

    memcpy(data + pos, cstr, cstr_len);
    builder->length += cstr_len;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_insert_char(string_builder_t* builder, uint64_t pos, char c) {
    if (!builder) return builder;

    if (pos > builder->length) {
        pos = builder->length;
    }

    if (string_builder_ensure_capacity(builder, builder->length + 1) != 0) {
        return builder;
    }

    char* data = builder->buffer;
    if (pos < builder->length) {
        memmove(data + pos + 1, data + pos, 
                 (builder->length - pos) * sizeof(char));
    }

    data[pos] = c;
    builder->length++;
    builder->buffer[builder->length] = '\0';

    return builder;
}

NSERVER_API string_builder_t* string_builder_remove_range(string_builder_t* builder, uint64_t start, uint64_t length) {
    (void)start;
    (void)length;
    return builder;
}

NSERVER_API string_builder_t* string_builder_remove_last(string_builder_t* builder) {
    if (!builder) return builder;
    if (builder->length == 0) return builder;
    builder->length--;
    builder->buffer[builder->length] = '\0';
    return builder;
}

NSERVER_API string_builder_t* string_builder_remove_prefix(string_builder_t* builder, const char* prefix) {
    (void)builder;
    (void)prefix;
    return builder;
}

NSERVER_API string_builder_t* string_builder_remove_suffix(string_builder_t* builder, const char* suffix) {
    (void)builder;
    (void)suffix;
    return builder;
}

NSERVER_API string_builder_t* string_builder_replace_range(string_builder_t* builder, uint64_t start, uint64_t length, const char* replacement) {
    (void)start;
    (void)length;
    (void)replacement;
    return builder;
}

NSERVER_API const char* string_builder_cstr(string_builder_t* builder) {
    return builder ? builder->buffer : "";
}

NSERVER_API nstring_t* string_builder_to_string(string_builder_t* builder) {
    if (!builder) return NULL;

    nstring_t* str = (nstring_t*)malloc(sizeof(nstring_t));
    if (!str) return NULL;

    str->data = builder->buffer;
    str->length = builder->length;
    str->capacity = builder->capacity;
    atomic_int_init(&str->ref_count, 1);

    builder->buffer = NULL;
    builder->capacity = 0;
    builder->length = 0;

    return str;
}

NSERVER_API nstring_t* string_builder_to_string_copy(const string_builder_t* builder) {
    if (!builder) return NULL;
    return nstring_from_bytes(builder->buffer, builder->length);
}

NSERVER_API int string_builder_copy_to_buffer(const string_builder_t* builder, char* buffer, uint64_t buffer_size) {
    if (!builder || !buffer || buffer_size == 0) return -1;

    uint64_t copy_len = builder->length;
    if (copy_len + 1 > buffer_size) {
        copy_len = buffer_size - 1;
    }

    memcpy(buffer, builder->buffer, copy_len);
    buffer[copy_len] = '\0';

    return 0;
}

NSERVER_API NServerError string_builder_ensure_capacity(string_builder_t* builder, uint64_t required_capacity) {
    if (builder->capacity >= required_capacity + 1) {
        return NSERVER_OK;
    }

    uint64_t new_capacity = builder->capacity * 2;
    if (new_capacity < required_capacity + 1) {
        new_capacity = required_capacity + 1;
    }

    char* new_buffer = realloc(builder->buffer, new_capacity);
    if (!new_buffer) {
        return NSERVER_ERROR_OUT_OF_MEMORY;
    }

    builder->buffer = new_buffer;
    builder->capacity = new_capacity;
    return NSERVER_OK;
}

NSERVER_API NServerError string_builder_reserve(string_builder_t* builder, uint64_t new_capacity) {
    if (!builder) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (new_capacity <= builder->capacity) return NSERVER_OK;

    char* new_buffer = realloc(builder->buffer, new_capacity);
    if (!new_buffer) {
        return NSERVER_ERROR_OUT_OF_MEMORY;
    }

    builder->buffer = new_buffer;
    builder->capacity = new_capacity;
    return NSERVER_OK;
}

NSERVER_API NServerError string_builder_shrink(string_builder_t* builder) {
    string_builder_shrink_to_fit(builder);
    return NSERVER_OK;
}
