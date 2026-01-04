#include "array_list.h"
#include <stdlib.h>
#include <string.h>

#define DEFAULT_CAPACITY 16
#define GROWTH_FACTOR 2

array_list_t* array_list_create(size_t element_size, size_t initial_capacity) {
    if (element_size == 0) return NULL;
    
    array_list_t* list = (array_list_t*)malloc(sizeof(array_list_t));
    if (!list) return NULL;
    
    list->capacity = (initial_capacity > 0) ? initial_capacity : DEFAULT_CAPACITY;
    list->size = 0;
    list->element_size = element_size;
    list->data = (void**)malloc(list->capacity * element_size);
    
    if (!list->data) {
        free(list);
        return NULL;
    }
    
    return list;
}

void array_list_destroy(array_list_t* list) {
    if (list) {
        free(list->data);
        free(list);
    }
}

static NServerError array_list_ensure_capacity(array_list_t* list, size_t required) {
    if (list->capacity >= required) return NSERVER_OK;
    
    size_t new_capacity = list->capacity;
    while (new_capacity < required) {
        new_capacity *= GROWTH_FACTOR;
    }
    
    void* new_data = realloc(list->data, new_capacity * list->element_size);
    if (!new_data) return NSERVER_ERROR_OUT_OF_MEMORY;
    
    list->data = (void**)new_data;
    list->capacity = new_capacity;
    return NSERVER_OK;
}

NServerError array_list_push(array_list_t* list, void* element) {
    if (!list || !element) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    NServerError err = array_list_ensure_capacity(list, list->size + 1);
    if (err != NSERVER_OK) return err;
    
    char* dest = (char*)list->data + list->size * list->element_size;
    memcpy(dest, element, list->element_size);
    list->size++;
    
    return NSERVER_OK;
}

NServerError array_list_pop(array_list_t* list, void* element) {
    return array_list_remove_last(list, element);
}

NServerError array_list_get(const array_list_t* list, size_t index, void* element) {
    if (!list || !element) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (index >= list->size) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    const char* src = (const char*)list->data + index * list->element_size;
    memcpy(element, src, list->element_size);
    
    return NSERVER_OK;
}

NServerError array_list_set(array_list_t* list, size_t index, void* element) {
    if (!list || !element) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (index >= list->size) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    char* dest = (char*)list->data + index * list->element_size;
    memcpy(dest, element, list->element_size);
    
    return NSERVER_OK;
}

NServerError array_list_insert(array_list_t* list, size_t index, void* element) {
    if (!list || !element) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (index > list->size) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    NServerError err = array_list_ensure_capacity(list, list->size + 1);
    if (err != NSERVER_OK) return err;
    
    char* data = (char*)list->data;
    if (index < list->size) {
        memmove(data + (index + 1) * list->element_size,
                data + index * list->element_size,
                (list->size - index) * list->element_size);
    }
    
    memcpy(data + index * list->element_size, element, list->element_size);
    list->size++;
    
    return NSERVER_OK;
}

NServerError array_list_remove(array_list_t* list, size_t index, void* element) {
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (index >= list->size) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    if (element) {
        array_list_get(list, index, element);
    }
    
    if (index < list->size - 1) {
        char* data = (char*)list->data;
        memmove(data + index * list->element_size,
                data + (index + 1) * list->element_size,
                (list->size - index - 1) * list->element_size);
    }
    
    list->size--;
    return NSERVER_OK;
}

NServerError array_list_remove_last(array_list_t* list, void* element) {
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (list->size == 0) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    list->size--;
    
    if (element) {
        const char* src = (const char*)list->data + list->size * list->element_size;
        memcpy(element, src, list->element_size);
    }
    
    return NSERVER_OK;
}

void array_list_clear(array_list_t* list) {
    if (list) {
        list->size = 0;
    }
}

size_t array_list_size(const array_list_t* list) {
    return list ? list->size : 0;
}

size_t array_list_capacity(const array_list_t* list) {
    return list ? list->capacity : 0;
}

bool array_list_empty(const array_list_t* list) {
    return list ? list->size == 0 : true;
}

NServerError array_list_reserve(array_list_t* list, size_t new_capacity) {
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (new_capacity <= list->capacity) return NSERVER_OK;
    
    void* new_data = realloc(list->data, new_capacity * list->element_size);
    if (!new_data) return NSERVER_ERROR_OUT_OF_MEMORY;
    
    list->data = (void**)new_data;
    list->capacity = new_capacity;
    return NSERVER_OK;
}

NServerError array_list_resize(array_list_t* list, size_t new_size) {
    if (!list) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    NServerError err = array_list_ensure_capacity(list, new_size);
    if (err != NSERVER_OK) return err;
    
    if (new_size > list->size) {
        char* data = (char*)list->data;
        memset(data + list->size * list->element_size, 0,
               (new_size - list->size) * list->element_size);
    }
    
    list->size = new_size;
    return NSERVER_OK;
}

array_list_iterator_t array_list_begin(array_list_t* list) {
    array_list_iterator_t it;
    it.list = list;
    it.index = 0;
    it.current = list ? ((char*)list->data) : NULL;
    return it;
}

bool array_list_has_next(array_list_iterator_t* it) {
    if (!it || !it->list) return false;
    return it->index < it->list->size;
}

NServerError array_list_next(array_list_iterator_t* it, void* element) {
    if (!it || !it->list || !element) return NSERVER_ERROR_INVALID_ARGUMENT;
    if (it->index >= it->list->size) return NSERVER_ERROR_INVALID_ARGUMENT;
    
    const char* src = (const char*)it->list->data + it->index * it->list->element_size;
    memcpy(element, src, it->list->element_size);
    
    it->index++;
    return NSERVER_OK;
}

/* 预定义类型的数组列表实现 */

ARRAY_LIST_DEFINE(int, int_list)
ARRAY_LIST_DEFINE(int64_t, int64_list)
ARRAY_LIST_DEFINE(double, double_list)
ARRAY_LIST_DEFINE(void*, ptr_list)
