#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ring_buffer.h"

/* テスト結果を出力するヘルパー関数 */
static void print_test_result(const char *test_name, int passed) {
    if (passed) {
        printf("[PASS] %s\n", test_name);
    } else {
        printf("[FAIL] %s\n", test_name);
    }
}

/* rb_initのテスト */
static int test_rb_init_normal(void) {
    uint8_t buffer[10];
    ring_buffer_t rb;
    
    int result = rb_init(&rb, buffer, sizeof(buffer));
    if (result != 0) {
        return 0;
    }
    
    if (rb.buffer != buffer) return 0;
    if (rb.capacity != sizeof(buffer)) return 0;
    if (rb.head != 0) return 0;
    if (rb.tail != 0) return 0;
    if (rb.count != 0) return 0;
    
    return 1;
}

static int test_rb_init_null_rb(void) {
    uint8_t buffer[10];
    int result = rb_init(NULL, buffer, sizeof(buffer));
    return (result == -1);
}

static int test_rb_init_null_buffer(void) {
    ring_buffer_t rb;
    int result = rb_init(&rb, NULL, 10);
    return (result == -1);
}

static int test_rb_init_zero_capacity(void) {
    uint8_t buffer[10];
    ring_buffer_t rb;
    int result = rb_init(&rb, buffer, 0);
    return (result == -1);
}

/* rb_pushのテスト */
static int test_rb_push_normal(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    int result = rb_push(&rb, 0x42);
    if (result != 0) return 0;
    
    if (rb.count != 1) return 0;
    if (rb.tail != 1) return 0;
    if (rb.head != 0) return 0;
    if (rb.buffer[0] != 0x42) return 0;
    
    return 1;
}

static int test_rb_push_full(void) {
    uint8_t buffer[2];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    // 最初の2つをプッシュして満杯にする
    rb_push(&rb, 0x01);
    rb_push(&rb, 0x02);
    
    // 満杯状態でのプッシュは失敗すべき
    int result = rb_push(&rb, 0x03);
    if (result != -1) return 0;
    
    // 状態が変わっていないことを確認
    if (rb.count != 2) return 0;
    if (rb.head != 0) return 0;
    if (rb.tail != 0) return 0; // 2つプッシュした後、tailは0に戻る（ラップアラウンド）
    
    return 1;
}

static int test_rb_push_null_rb(void) {
    int result = rb_push(NULL, 0x42);
    return (result == -1);
}

/* rb_popのテスト */
static int test_rb_pop_normal(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    // データをプッシュ
    rb_push(&rb, 0x42);
    rb_push(&rb, 0x24);
    
    // データをポップ
    uint8_t data;
    int result = rb_pop(&rb, &data);
    if (result != 0) return 0;
    
    if (data != 0x42) return 0; // 最初にプッシュしたデータ
    if (rb.count != 1) return 0;
    if (rb.head != 1) return 0;
    if (rb.tail != 2) return 0;
    
    return 1;
}

static int test_rb_pop_empty(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    uint8_t data = 0xFF; // 変更されるかチェックするために初期値を設定
    int result = rb_pop(&rb, &data);
    if (result != -1) return 0;
    
    // 空の状態ではdataの内容は保証されないが、少なくともクラッシュしないこと
    return 1;
}

static int test_rb_pop_null_rb(void) {
    uint8_t data;
    int result = rb_pop(NULL, &data);
    return (result == -1);
}

static int test_rb_pop_null_data(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    rb_push(&rb, 0x42);
    
    int result = rb_pop(&rb, NULL);
    return (result == -1);
}

/* rb_peekのテスト */
static int test_rb_peek_normal(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    rb_push(&rb, 0x42);
    rb_push(&rb, 0x24);
    
    uint8_t data;
    int result = rb_peek(&rb, &data);
    if (result != 0) return 0;
    
    if (data != 0x42) return 0; // 最初にプッシュしたデータ
    if (rb.count != 2) return 0; // 状態は変わらない
    if (rb.head != 0) return 0;
    if (rb.tail != 2) return 0;
    
    return 1;
}

static int test_rb_peek_empty(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    uint8_t data = 0xFF;
    int result = rb_peek(&rb, &data);
    if (result != -1) return 0;
    
    return 1;
}

static int test_rb_peek_null_rb(void) {
    uint8_t data;
    int result = rb_peek(NULL, &data);
    return (result == -1);
}

static int test_rb_peek_null_data(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    rb_push(&rb, 0x42);
    
    int result = rb_peek(&rb, NULL);
    return (result == -1);
}

/* rb_clearのテスト */
static int test_rb_clear_normal(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    rb_push(&rb, 0x01);
    rb_push(&rb, 0x02);
    rb_push(&rb, 0x03);
    
    rb_clear(&rb);
    
    if (rb.count != 0) return 0;
    if (rb.head != 0) return 0;
    if (rb.tail != 0) return 0;
    // バッファの中身はクリアされないことに注意
    
    return 1;
}

static int test_rb_clear_null_rb(void) {
    rb_clear(NULL); // クラッシュしないことを確認
    return 1;
}

/* 状態問い合わせ関数のテスト */
static int test_rb_is_empty(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    if (!rb_is_empty(&rb)) return 0;
    
    rb_push(&rb, 0x42);
    if (rb_is_empty(&rb)) return 0;
    
    rb_pop(&rb, &(uint8_t){0});
    if (!rb_is_empty(&rb)) return 0;
    
    return 1;
}

static int test_rb_is_empty_null_rb(void) {
    if (!rb_is_empty(NULL)) return 0;
    return 1;
}

static int test_rb_is_full(void) {
    uint8_t buffer[3];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    if (rb_is_full(&rb)) return 0;
    
    rb_push(&rb, 0x01);
    if (rb_is_full(&rb)) return 0;
    
    rb_push(&rb, 0x02);
    if (rb_is_full(&rb)) return 0;
    
    rb_push(&rb, 0x03);
    if (!rb_is_full(&rb)) return 0;
    
    return 1;
}

static int test_rb_is_full_null_rb(void) {
    if (rb_is_full(NULL)) return 0;
    return 1;
}

static int test_rb_count(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    if (rb_count(&rb) != 0) return 0;
    
    rb_push(&rb, 0x01);
    if (rb_count(&rb) != 1) return 0;
    
    rb_push(&rb, 0x02);
    if (rb_count(&rb) != 2) return 0;
    
    rb_pop(&rb, &(uint8_t){0});
    if (rb_count(&rb) != 1) return 0;
    
    return 1;
}

static int test_rb_count_null_rb(void) {
    if (rb_count(NULL) != 0) return 0;
    return 1;
}

static int test_rb_capacity(void) {
    uint8_t buffer[10];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    if (rb_capacity(&rb) != sizeof(buffer)) return 0;
    
    return 1;
}

static int test_rb_capacity_null_rb(void) {
    if (rb_capacity(NULL) != 0) return 0;
    return 1;
}

static int test_rb_free_space(void) {
    uint8_t buffer[5];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    if (rb_free_space(&rb) != sizeof(buffer)) return 0;
    
    rb_push(&rb, 0x01);
    if (rb_free_space(&rb) != sizeof(buffer) - 1) return 0;
    
    rb_push(&rb, 0x02);
    if (rb_free_space(&rb) != sizeof(buffer) - 2) return 0;
    
    rb_pop(&rb, &(uint8_t){0});
    if (rb_free_space(&rb) != sizeof(buffer) - 1) return 0;
    
    return 1;
}

static int test_rb_free_space_null_rb(void) {
    if (rb_free_space(NULL) != 0) return 0;
    return 1;
}

/* ラップアラウンドのテスト */
static int test_wraparound(void) {
    uint8_t buffer[4];
    ring_buffer_t rb;
    rb_init(&rb, buffer, sizeof(buffer));
    
    // 3つプッシュ (tail -> 3)
    rb_push(&rb, 0x01);
    rb_push(&rb, 0x02);
    rb_push(&rb, 0x03);
    
    // 2つポップ (head -> 2)
    uint8_t data;
    rb_pop(&rb, &data); // 0x01
    rb_pop(&rb, &data); // 0x02
    
    // 3つプッシュ (ラップアラウンドが発生)
    // 最初のプッシュ: buffer[3] = 0x04, tail -> 0
    // 2番目のプッシュ: buffer[0] = 0x05, tail -> 1
    // 3番目のプッシュ: buffer[1] = 0x06, tail -> 2
    rb_push(&rb, 0x04);
    rb_push(&rb, 0x05);
    rb_push(&rb, 0x06);
    
    // 状態確認
    if (rb.count != 4) return 0; // 3-2+3 = 4
    if (rb.head != 2) return 0;  // 2つポップしたのでheadは2
    if (rb.tail != 2) return 0;  // 3つプッシュしたのでtailは2（ラップアラウンド）
    
    // データの順序確認 (FIFO)
    // 残っているデータ: buffer[2]=0x03, buffer[3]=0x04, buffer[0]=0x05, buffer[1]=0x06
    // 取り出す順序: 0x03, 0x04, 0x05, 0x06
    
    rb_pop(&rb, &data); // 0x03
    if (data != 0x03) return 0;
    
    rb_pop(&rb, &data); // 0x04
    if (data != 0x04) return 0;
    
    rb_pop(&rb, &data); // 0x05
    if (data != 0x05) return 0;
    
    rb_pop(&rb, &data); // 0x06
    if (data != 0x06) return 0;
    
    if (!rb_is_empty(&rb)) return 0;
    
    return 1;
}

/* テストランナー */
int main(void) {
    int passed = 0;
    int total = 0;
    
    struct {
        const char *name;
        int (*test_func)(void);
    } tests[] = {
        {"rb_init_normal", test_rb_init_normal},
        {"rb_init_null_rb", test_rb_init_null_rb},
        {"rb_init_null_buffer", test_rb_init_null_buffer},
        {"rb_init_zero_capacity", test_rb_init_zero_capacity},
        {"rb_push_normal", test_rb_push_normal},
        {"rb_push_full", test_rb_push_full},
        {"rb_push_null_rb", test_rb_push_null_rb},
        {"rb_pop_normal", test_rb_pop_normal},
        {"rb_pop_empty", test_rb_pop_empty},
        {"rb_pop_null_rb", test_rb_pop_null_rb},
        {"rb_pop_null_data", test_rb_pop_null_data},
        {"rb_peek_normal", test_rb_peek_normal},
        {"rb_peek_empty", test_rb_peek_empty},
        {"rb_peek_null_rb", test_rb_peek_null_rb},
        {"rb_peek_null_data", test_rb_peek_null_data},
        {"rb_clear_normal", test_rb_clear_normal},
        {"rb_clear_null_rb", test_rb_clear_null_rb},
        {"rb_is_empty", test_rb_is_empty},
        {"rb_is_empty_null_rb", test_rb_is_empty_null_rb},
        {"rb_is_full", test_rb_is_full},
        {"rb_is_full_null_rb", test_rb_is_full_null_rb},
        {"rb_count", test_rb_count},
        {"rb_count_null_rb", test_rb_count_null_rb},
        {"rb_capacity", test_rb_capacity},
        {"rb_capacity_null_rb", test_rb_capacity_null_rb},
        {"rb_free_space", test_rb_free_space},
        {"rb_free_space_null_rb", test_rb_free_space_null_rb},
        {"wraparound", test_wraparound},
    };
    
    const int test_count = sizeof(tests) / sizeof(tests[0]);
    
    printf("リングバッファ テストを実行中...\n\n");
    
    for (int i = 0; i < test_count; i++) {
        total++;
        if (tests[i].test_func()) {
            passed++;
            print_test_result(tests[i].name, 1);
        } else {
            print_test_result(tests[i].name, 0);
        }
    }
    
    printf("\n結果: %d/%d テスト通過\n", passed, total);
    
    if (passed == total) {
        printf("すべてのテストが通過しました！\n");
        return 0;
    } else {
        printf("%d 個のテストが失敗しました。\n", total - passed);
        return 1;
    }
}
