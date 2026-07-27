#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t *buffer;   /* 呼び出し側が確保したバッファ領域へのポインタ */
    size_t   capacity; /* バッファの総容量（バイト数） */
    size_t   head;     /* 次に読み出す位置（0 <= head < capacity） */
    size_t   tail;     /* 次に書き込む位置（0 <= tail < capacity） */
    size_t   count;    /* 現在格納されている要素数（0 <= count <= capacity） */
} ring_buffer_t;

/* 初期化 */
int rb_init(ring_buffer_t *rb, uint8_t *buffer, size_t capacity);

/* 1バイト書き込み（末尾追加） */
int rb_push(ring_buffer_t *rb, uint8_t data);

/* 1バイト読み出し（先頭取り出し） */
int rb_pop(ring_buffer_t *rb, uint8_t *data);

/* 1バイト参照（先頭を取り出さずに見る） */
int rb_peek(const ring_buffer_t *rb, uint8_t *data);

/* 中身を空にする */
void rb_clear(ring_buffer_t *rb);

/* 空かどうか判定 */
bool rb_is_empty(const ring_buffer_t *rb);

/* 満杯かどうか判定 */
bool rb_is_full(const ring_buffer_t *rb);

/* 現在の格納要素数を取得 */
size_t rb_count(const ring_buffer_t *rb);

/* バッファ容量を取得 */
size_t rb_capacity(const ring_buffer_t *rb);

/* 空き容量を取得 */
size_t rb_free_space(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
