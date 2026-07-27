#include "ring_buffer.h"

int rb_init(ring_buffer_t *rb, uint8_t *buffer, size_t capacity) {
    if (rb == NULL || buffer == NULL || capacity == 0) {
        return -1;
    }
    
    rb->buffer = buffer;
    rb->capacity = capacity;
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    
    return 0;
}

int rb_push(ring_buffer_t *rb, uint8_t data) {
    if (rb == NULL) {
        return -1;
    }
    
    if (rb->count == rb->capacity) {
        return -1;  // 満杯
    }
    
    rb->buffer[rb->tail] = data;
    rb->tail = (rb->tail + 1) % rb->capacity;
    rb->count++;
    
    return 0;
}

int rb_pop(ring_buffer_t *rb, uint8_t *data) {
    if (rb == NULL || data == NULL) {
        return -1;
    }
    
    if (rb->count == 0) {
        return -1;  // 空
    }
    
    *data = rb->buffer[rb->head];
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count--;
    
    return 0;
}

int rb_peek(const ring_buffer_t *rb, uint8_t *data) {
    if (rb == NULL || data == NULL) {
        return -1;
    }
    
    if (rb->count == 0) {
        return -1;  // 空
    }
    
    *data = rb->buffer[rb->head];
    return 0;
}

void rb_clear(ring_buffer_t *rb) {
    if (rb == NULL) {
        return;
    }
    
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    // バッファ実体のメモリ内容はクリアしない
}

bool rb_is_empty(const ring_buffer_t *rb) {
    if (rb == NULL) {
        return true;
    }
    
    return (rb->count == 0);
}

bool rb_is_full(const ring_buffer_t *rb) {
    if (rb == NULL) {
        return false;
    }
    
    return (rb->count == rb->capacity);
}

size_t rb_count(const ring_buffer_t *rb) {
    if (rb == NULL) {
        return 0;
    }
    
    return rb->count;
}

size_t rb_capacity(const ring_buffer_t *rb) {
    if (rb == NULL) {
        return 0;
    }
    
    return rb->capacity;
}

size_t rb_free_space(const ring_buffer_t *rb) {
    if (rb == NULL) {
        return 0;
    }
    
    return (rb->capacity - rb->count);
}
