#include "nstring.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

NSERVER_API nstring_t* nstring_create(void) {
    nstring_t* str = (nstring_t*)malloc(sizeof(nstring_t));
    if (!str) return NULL;

    str->data = (char*)malloc(1);
    if (!str->data) {
        free(str);
        return NULL;
    }
    str->data[0] = '\0';

    str->length = 0;
    str->capacity = 1;
    atomic_int_init(&str->ref_count, 1);

    return str;
}

NSERVER_API nstring_t* nstring_from_cstr(const char* cstr) {
    if (!cstr) return NULL;

    return nstring_from_bytes(cstr, strlen(cstr));
}

NSERVER_API nstring_t* nstring_from_bytes(const char* bytes, uint64_t length) {
    if (!bytes) return NULL;

    nstring_t* str = (nstring_t*)malloc(sizeof(nstring_t));
    if (!str) return NULL;

    str->length = length;
    str->capacity = length + 1;
    str->data = (char*)malloc(str->capacity);
    if (!str->data) {
        free(str);
        return NULL;
    }

    memcpy(str->data, bytes, length);
    str->data[length] = '\0';

    atomic_int_init(&str->ref_count, 1);

    return str;
}

NSERVER_API nstring_t* nstring_format(const char* format, ...) {
    va_list args;
    va_start(args, format);
    int len = vsnprintf(NULL, 0, format, args);
    va_end(args);

    nstring_t* str = (nstring_t*)malloc(sizeof(nstring_t));
    if (!str) return NULL;

    str->length = len;
    str->capacity = len + 1;
    str->data = (char*)malloc(str->capacity);
    if (!str->data) {
        free(str);
        return NULL;
    }

    va_start(args, format);
    vsnprintf(str->data, str->capacity, format, args);
    va_end(args);

    atomic_int_init(&str->ref_count, 1);

    return str;
}

NSERVER_API nstring_t* nstring_copy(const nstring_t* str) {
    if (!str) return NULL;

    return nstring_from_bytes(str->data, str->length);
}

NSERVER_API void nstring_destroy(nstring_t* str) {
    if (!str) return;

    if (atomic_int_dec(&str->ref_count) == 1) {
        free(str->data);
        free(str);
    }
}

NSERVER_API uint64_t nstring_length(const nstring_t* str) {
    return str ? str->length : 0;
}

NSERVER_API const char* nstring_cstr(const nstring_t* str) {
    return str ? str->data : "";
}

NSERVER_API bool nstring_is_empty(const nstring_t* str) {
    return str ? str->length == 0 : true;
}

NSERVER_API int nstring_compare(const nstring_t* str1, const nstring_t* str2) {
    if (!str1) return -1;
    if (!str2) return 1;

    if (str1->length != str2->length) {
        return str1->length < str2->length ? -1 : 1;
    }

    return memcmp(str1->data, str2->data, str1->length);
}

NSERVER_API bool nstring_equals(const nstring_t* str1, const nstring_t* str2) {
    return nstring_compare(str1, str2) == 0;
}

NSERVER_API NServerError nstring_append_cstr(nstring_t* str, const char* cstr) {
    if (!str || !cstr) return NSERVER_ERROR_INVALID_ARGUMENT;

    uint64_t cstr_len = strlen(cstr);
    if (cstr_len == 0) {
        return NSERVER_OK;
    }

    uint64_t required = str->length + cstr_len;
    if (str->capacity < required + 1) {
        uint64_t new_capacity = str->capacity * 2;
        if (new_capacity < required + 1) {
            new_capacity = required + 1;
        }

        char* new_data = realloc(str->data, new_capacity);
        if (!new_data) {
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }

        str->data = new_data;
        str->capacity = new_capacity;
    }

    memcpy(str->data + str->length, cstr, cstr_len);
    str->length = required;
    str->data[str->length] = '\0';

    return NSERVER_OK;
}

NSERVER_API NServerError nstring_append_string(nstring_t* str, const nstring_t* other) {
    if (!str || !other) return NSERVER_ERROR_INVALID_ARGUMENT;
    return nstring_append_cstr(str, other->data);
}

NSERVER_API NServerError nstring_append_char(nstring_t* str, char c) {
    if (!str) return NSERVER_ERROR_INVALID_ARGUMENT;

    uint64_t required = str->length + 1;
    if (str->capacity < required + 1) {
        uint64_t new_capacity = str->capacity * 2;
        if (new_capacity < required + 1) {
            new_capacity = required + 1;
        }

        char* new_data = realloc(str->data, new_capacity);
        if (!new_data) {
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }

        str->data = new_data;
        str->capacity = new_capacity;
    }

    str->data[str->length++] = c;
    str->data[str->length] = '\0';

    return NSERVER_OK;
}

NSERVER_API NServerError nstring_append_format(nstring_t* str, const char* format, ...) {
    if (!str || !format) return NSERVER_ERROR_INVALID_ARGUMENT;

    va_list args;
    va_start(args, format);
    int estimated_len = vsnprintf(NULL, 0, format, args);
    va_end(args);

    uint64_t required = str->length + estimated_len;
    if (str->capacity < required + 1) {
        uint64_t new_capacity = str->capacity * 2;
        if (new_capacity < required + 1) {
            new_capacity = required + 1;
        }

        char* new_data = realloc(str->data, new_capacity);
        if (!new_data) {
            return NSERVER_ERROR_OUT_OF_MEMORY;
        }

        str->data = new_data;
        str->capacity = new_capacity;
    }

    va_start(args, format);
    int actual_len = vsnprintf(str->data + str->length, 
                                  str->capacity - str->length, 
                                  format, args);
    va_end(args);

    str->length += actual_len;
    str->data[str->length] = '\0';

    return NSERVER_OK;
}

NSERVER_API void nstring_clear(nstring_t* str) {
    if (str) {
        str->length = 0;
        if (str->data) {
            str->data[0] = '\0';
        }
    }
}

NSERVER_API NServerError nstring_truncate(nstring_t* str, uint64_t new_length) {
    if (!str) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (new_length > str->length) {
        return NSERVER_ERROR_INVALID_ARGUMENT;
    }

    str->length = new_length;
    str->data[str->length] = '\0';

    return NSERVER_OK;
}

NSERVER_API int64_t nstring_find(const nstring_t* str, const char* substr) {
    if (!str || !substr) return -1;
    if (!*substr) return -1;

    const char* pos = strstr(str->data, substr);
    return pos ? pos - str->data : -1;
}

NSERVER_API int64_t nstring_rfind(const nstring_t* str, const char* substr) {
    if (!str || !substr) return -1;
    if (!*substr) return -1;

    size_t substr_len = strlen(substr);
    const char* pos = NULL;
    const char* start = str->data;
    const char* p = str->data + str->length - 1;

    for (; p >= start; --p) {
        if (strncmp(p, substr, substr_len) == 0) {
            pos = p;
            break;
        }
    }

    return pos ? pos - str->data : -1;
}

NSERVER_API int64_t nstring_find_char(const nstring_t* str, char c) {
    if (!str) return -1;

    const char* pos = strchr(str->data, c);
    return pos ? pos - str->data : -1;
}

NSERVER_API bool nstring_contains(const nstring_t* str, const char* substr) {
    return nstring_find(str, substr) != -1;
}

NSERVER_API NServerError nstring_replace_first(nstring_t* str, const char* old_str, const char* new_str) {
    (void)old_str;
    (void)new_str;
    return NSERVER_ERROR_NOT_IMPLEMENTED;
}

NSERVER_API NServerError nstring_replace_all(nstring_t* str, const char* old_str, const char* new_str) {
    (void)old_str;
    (void)new_str;
    return NSERVER_ERROR_NOT_IMPLEMENTED;
}

NSERVER_API NServerError nstring_remove(nstring_t* str, const char* substr) {
    (void)substr;
    return NSERVER_ERROR_NOT_IMPLEMENTED;
}

NSERVER_API nstring_t* nstring_substring(const nstring_t* str, uint64_t start, uint64_t length) {
    if (!str) return NULL;
    if (start >= str->length) return nstring_create();

    if (start + length > str->length) {
        length = str->length - start;
    }

    return nstring_from_bytes(str->data + start, length);
}

NSERVER_API string_view_t nstring_view(const nstring_t* str, uint64_t start, uint64_t length) {
    string_view_t view = {NULL, 0};

    if (!str) return view;
    if (start >= str->length) return view;

    if (start + length > str->length) {
        length = str->length - start;
    }

    view.data = str->data + start;
    view.length = length;

    return view;
}

NSERVER_API string_view_t nstring_view_full(const nstring_t* str) {
    string_view_t view = {NULL, 0};

    if (!str) return view;

    view.data = str->data;
    view.length = str->length;

    return view;
}

NSERVER_API NServerError nstring_append_atomic(nstring_t* str, const char* cstr) {
    return nstring_append_cstr(str, cstr);
}

NSERVER_API NServerError nstring_assign_atomic(nstring_t* str, const char* cstr) {
    nstring_clear(str);
    return nstring_append_cstr(str, cstr);
}

NSERVER_API void nstring_ref(nstring_t* str) {
    if (str) {
        atomic_int_inc(&str->ref_count);
    }
}

NSERVER_API void nstring_unref(nstring_t* str) {
    if (str && atomic_int_dec(&str->ref_count) == 1) {
        free(str->data);
        free(str);
    }
}
