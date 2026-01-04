#include "byte_buffer.h"
#include <stdlib.h>
#include <string.h>
#include <string.h>

NSERVER_API byte_buffer_t* byte_buffer_create(uint64_t initial_capacity) {
    byte_buffer_t* buffer = (byte_buffer_t*)malloc(sizeof(byte_buffer_t));
    if (!buffer) return NULL;

    buffer->buffer = (uint8_t*)malloc(initial_capacity);
    if (!buffer->buffer) {
        free(buffer);
        return NULL;
    }

    buffer->capacity = initial_capacity;
    buffer->reader_index = 0;
    buffer->writer_index = 0;

    return buffer;
}

NSERVER_API byte_buffer_t* byte_buffer_from_bytes(const uint8_t* bytes, uint64_t length) {
    if (!bytes) return NULL;

    byte_buffer_t* buffer = byte_buffer_create(length);
    if (!buffer) return NULL;

    memcpy(buffer->buffer, bytes, length);
    buffer->writer_index = length;

    return buffer;
}

NSERVER_API byte_buffer_t* byte_buffer_from_string_view(const string_view_t* str) {
    if (!str) return NULL;

    return byte_buffer_from_bytes((const uint8_t*)str->data, str->length);
}

NSERVER_API void byte_buffer_destroy(byte_buffer_t* buffer) {
    if (buffer) {
        free(buffer->buffer);
        free(buffer);
    }
}

NSERVER_API uint64_t byte_buffer_capacity(const byte_buffer_t* buffer) {
    return buffer ? buffer->capacity : 0;
}

NSERVER_API uint64_t byte_buffer_readable_bytes(const byte_buffer_t* buffer) {
    return buffer ? buffer->writer_index - buffer->reader_index : 0;
}

NSERVER_API uint64_t byte_buffer_writable_bytes(const byte_buffer_t* buffer) {
    return buffer ? buffer->capacity - buffer->writer_index : 0;
}

NSERVER_API bool byte_buffer_is_readable(const byte_buffer_t* buffer, uint64_t length) {
    return buffer ? byte_buffer_readable_bytes(buffer) >= length : false;
}

NSERVER_API bool byte_buffer_is_writable(const byte_buffer_t* buffer, uint64_t length) {
    return buffer ? byte_buffer_writable_bytes(buffer) >= length : false;
}

NSERVER_API void byte_buffer_clear(byte_buffer_t* buffer) {
    if (buffer) {
        buffer->reader_index = 0;
        buffer->writer_index = 0;
    }
}

NSERVER_API void byte_buffer_reset(byte_buffer_t* buffer) {
    if (buffer) {
        byte_buffer_clear(buffer);
    }
}

NSERVER_API void byte_buffer_compact(byte_buffer_t* buffer) {
    if (!buffer) return;

    if (buffer->reader_index == 0) return;

    uint64_t readable = byte_buffer_readable_bytes(buffer);

    memmove(buffer->buffer, 
            buffer->buffer + buffer->reader_index, 
            readable);

    buffer->writer_index = readable;
    buffer->reader_index = 0;
}

static int ensure_capacity(byte_buffer_t* buffer, uint64_t required) {
    if (buffer->writer_index + required <= buffer->capacity) {
        return 0;
    }

    byte_buffer_compact(buffer);

    if (buffer->writer_index + required <= buffer->capacity) {
        return 0;
    }

    uint64_t new_capacity = buffer->capacity * 2;
    uint64_t needed = buffer->writer_index + required;
    if (new_capacity < needed) {
        new_capacity = needed;
    }

    uint8_t* new_buffer = (uint8_t*)realloc(buffer->buffer, new_capacity);
    if (!new_buffer) {
        return -1;
    }

    buffer->buffer = new_buffer;
    buffer->capacity = new_capacity;

    return 0;
}

NSERVER_API uint8_t byte_buffer_read_byte(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 1)) {
        return 0;
    }

    uint8_t value = buffer->buffer[buffer->reader_index++];
    return value;
}

NSERVER_API uint64_t byte_buffer_read_bytes(byte_buffer_t* buffer, uint8_t* out, uint64_t length) {
    if (!buffer || !out) {
        return 0;
    }

    if (!byte_buffer_is_readable(buffer, length)) {
        return 0;
    }

    memcpy(out, buffer->buffer + buffer->reader_index, length);
    buffer->reader_index += length;

    return length;
}

NSERVER_API int16_t byte_buffer_read_int16(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 2)) {
        return 0;
    }

    int16_t value = (int16_t)buffer->buffer[buffer->reader_index++] |
                    (int16_t)buffer->buffer[buffer->reader_index++] << 8;

    return value;
}

NSERVER_API uint16_t byte_buffer_read_uint16(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 2)) {
        return 0;
    }

    uint16_t value = (uint16_t)buffer->buffer[buffer->reader_index++] |
                     (uint16_t)buffer->buffer[buffer->reader_index++] << 8;

    return value;
}

NSERVER_API int32_t byte_buffer_read_int32(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 4)) {
        return 0;
    }

    int32_t value = (int32_t)buffer->buffer[buffer->reader_index++] |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 8 |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 16 |
                    (int32_t)buffer->buffer[buffer->reader_index++] << 24;

    return value;
}

NSERVER_API uint32_t byte_buffer_read_uint32(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 4)) {
        return 0;
    }

    uint32_t value = (uint32_t)buffer->buffer[buffer->reader_index++] |
                     (uint32_t)buffer->buffer[buffer->reader_index++] << 8 |
                     (uint32_t)buffer->buffer[buffer->reader_index++] << 16 |
                     (uint32_t)buffer->buffer[buffer->reader_index++] << 24;

    return value;
}

NSERVER_API int64_t byte_buffer_read_int64(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 8)) {
        return 0;
    }

    int64_t value = (int64_t)buffer->buffer[buffer->reader_index++] |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 8 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 16 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 24 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 32 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 40 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 48 |
                    (int64_t)buffer->buffer[buffer->reader_index++] << 56;

    return value;
}

NSERVER_API uint64_t byte_buffer_read_uint64(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 8)) {
        return 0;
    }

    uint64_t value = (uint64_t)buffer->buffer[buffer->reader_index++] |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 8 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 16 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 24 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 32 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 40 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 48 |
                     (uint64_t)buffer->buffer[buffer->reader_index++] << 56;

    return value;
}

NSERVER_API float byte_buffer_read_float(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 4)) {
        return 0.0f;
    }

    uint32_t value = byte_buffer_read_uint32(buffer);
    return *(float*)&value;
}

NSERVER_API double byte_buffer_read_double(byte_buffer_t* buffer) {
    if (!buffer || !byte_buffer_is_readable(buffer, 8)) {
        return 0.0;
    }

    uint64_t value = byte_buffer_read_uint64(buffer);
    return *(double*)&value;
}

NSERVER_API string_view_t byte_buffer_read_string_view(byte_buffer_t* buffer) {
    string_view_t view = {NULL, 0};

    if (!buffer || !byte_buffer_is_readable(buffer, 4)) {
        return view;
    }

    uint32_t length = byte_buffer_read_uint32(buffer);
    if (length == 0xFFFFFFFF) {
        return view;
    }

    if (!byte_buffer_is_readable(buffer, length)) {
        return view;
    }

    view.data = (const char*)buffer->buffer + buffer->reader_index;
    view.length = length;
    buffer->reader_index += length;

    return view;
}

NSERVER_API void byte_buffer_skip_bytes(byte_buffer_t* buffer, uint64_t length) {
    if (!buffer) return;

    if (!byte_buffer_is_readable(buffer, length)) {
        return;
    }

    buffer->reader_index += length;
}

NSERVER_API void byte_buffer_rewind_bytes(byte_buffer_t* buffer, uint64_t length) {
    if (!buffer) return;

    if (buffer->reader_index < length) {
        buffer->reader_index = 0;
        return;
    }

    buffer->reader_index -= length;
}

NSERVER_API int byte_buffer_write_byte(byte_buffer_t* buffer, uint8_t value) {
    if (!buffer) return -1;

    if (ensure_capacity(buffer, 1) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = value;

    return 0;
}

NSERVER_API int byte_buffer_write_bytes(byte_buffer_t* buffer, const uint8_t* bytes, uint64_t length) {
    if (!buffer || !bytes) return -1;

    if (ensure_capacity(buffer, length) != 0) {
        return -1;
    }

    memcpy(buffer->buffer + buffer->writer_index, bytes, length);
    buffer->writer_index += length;

    return 0;
}

NSERVER_API int byte_buffer_write_int16(byte_buffer_t* buffer, int16_t value) {
    if (ensure_capacity(buffer, 2) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_uint16(byte_buffer_t* buffer, uint16_t value) {
    if (ensure_capacity(buffer, 2) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_int32(byte_buffer_t* buffer, int32_t value) {
    if (ensure_capacity(buffer, 4) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 16) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 24) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_uint32(byte_buffer_t* buffer, uint32_t value) {
    if (ensure_capacity(buffer, 4) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 16) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 24) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_int64(byte_buffer_t* buffer, int64_t value) {
    if (ensure_capacity(buffer, 8) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 16) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 24) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 32) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 40) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 48) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 56) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_uint64(byte_buffer_t* buffer, uint64_t value) {
    if (ensure_capacity(buffer, 8) != 0) {
        return -1;
    }

    buffer->buffer[buffer->writer_index++] = (value >> 0) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 8) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 16) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 24) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 32) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 40) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 48) & 0xFF;
    buffer->buffer[buffer->writer_index++] = (value >> 56) & 0xFF;

    return 0;
}

NSERVER_API int byte_buffer_write_float(byte_buffer_t* buffer, float value) {
    return byte_buffer_write_uint32(buffer, *(uint32_t*)&value);
}

NSERVER_API int byte_buffer_write_double(byte_buffer_t* buffer, double value) {
    return byte_buffer_write_uint64(buffer, *(uint64_t*)&value);
}

NSERVER_API int byte_buffer_write_cstr(byte_buffer_t* buffer, const char* cstr) {
    if (!cstr) return -1;

    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) {
        return 0;
    }

    return byte_buffer_write_bytes(buffer, (const uint8_t*)cstr, cstr_len);
}

NSERVER_API int byte_buffer_write_string_view(byte_buffer_t* buffer, const string_view_t* view) {
    if (!view) {
        return byte_buffer_write_uint32(buffer, 0xFFFFFFFF);
    }

    if (view->length > 0xFFFFFFFF) {
        return -1;
    }

    if (byte_buffer_write_uint32(buffer, (uint32_t)view->length) != 0) {
        return -1;
    }

    return byte_buffer_write_bytes(buffer, (const uint8_t*)view->data, view->length);
}

NSERVER_API uint64_t byte_buffer_mark_reader_index(byte_buffer_t* buffer) {
    return buffer ? buffer->reader_index : 0;
}

NSERVER_API uint64_t byte_buffer_mark_writer_index(byte_buffer_t* buffer) {
    return buffer ? buffer->writer_index : 0;
}

NSERVER_API void byte_buffer_reset_reader_index(byte_buffer_t* buffer, uint64_t mark) {
    if (buffer) {
        buffer->reader_index = mark;
    }
}

NSERVER_API void byte_buffer_reset_writer_index(byte_buffer_t* buffer, uint64_t mark) {
    if (buffer) {
        buffer->writer_index = mark;
    }
}

NSERVER_API const uint8_t* byte_buffer_get_readable_pointer(const byte_buffer_t* buffer, uint64_t* out_length) {
    if (!buffer) return NULL;

    if (out_length) {
        *out_length = byte_buffer_readable_bytes(buffer);
    }

    return buffer->buffer + buffer->reader_index;
}

NSERVER_API uint8_t* byte_buffer_get_writable_pointer(byte_buffer_t* buffer, uint64_t* out_length) {
    if (!buffer) return NULL;

    if (out_length) {
        *out_length = byte_buffer_writable_bytes(buffer);
    }

    return buffer->buffer + buffer->writer_index;
}

NSERVER_API void byte_buffer_writer_index_advanced(byte_buffer_t* buffer, uint64_t length) {
    if (buffer) {
        buffer->writer_index += length;
        buffer->buffer[buffer->writer_index] = '\0';
    }
}
