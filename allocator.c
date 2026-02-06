/* @brief Реализация кастомного аллокатора памяти
 * @details Аллокатор с фиксированными размерами блоков (15 и 180 байт)
 *          для 8/16/32-битных архитектур
 */
#include "allocator.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Размеры блоков по тз(байт) */
#define SMALL_BLOCK_SIZE 15
#define LARGE_BLOCK_SIZE 180

/* Константы для маркировки состояния блоков */
#define BLOCK_FREE 0xFF //свободный
#define BLOCK_USED 0xAA //занятый

/**
 * @struct BlockHeader
 * @brief Заголовок блока памяти
 * @details Содержит метаданные для управления блоками в пуле
 */
typedef struct BlockHeader {
    uint8_t marker;       // Маркер состояния (FREE/USED)
    uint8_t block_size;   // Размер блока (SMALL/LARGE)
    struct BlockHeader* next; // Для свободного списка
} BlockHeader;

/**
 * @brief Пул памяти для маленьких блоков
 * @details Статический массив, содержащий блоки по 15 байт + заголовок
 */
#define SMALL_POOL_SIZE 1024  // Количество маленьких блоков
static uint8_t small_pool[SMALL_POOL_SIZE * (SMALL_BLOCK_SIZE + sizeof(BlockHeader))];
static BlockHeader* small_free_list = NULL;

/**
 * @brief Пул памяти для больших блоков
 * @details Статический массив, содержащий блоки по 180 байт + заголовок
 */
#define LARGE_POOL_SIZE 128   // Количество больших блоков
static uint8_t large_pool[LARGE_POOL_SIZE * (LARGE_BLOCK_SIZE + sizeof(BlockHeader))];

/** @brief Указатель на начало списка свободных маленьких блоков */
static BlockHeader* large_free_list = NULL;

/** @brief Счетчик выделенных маленьких блоков */
static size_t small_allocated = 0;
/** @brief Счетчик выделенных больших блоков */
static size_t large_allocated = 0;

/**
 * @brief Инициализирует пул памяти
 * @param pool Указатель на начало пула памяти
 * @param block_count Количество блоков в пуле
 * @param block_size Размер данных одного блока (без заголовка)
 * @param[out] free_list Указатель на указатель головы списка свободных блоков
 * @details Создает связный список свободных блоков в указанном пуле
 */
static void init_pool(void* pool, size_t block_count, size_t block_size, BlockHeader** free_list) {
    *free_list = NULL;
    for (size_t i = 0; i < block_count; i++) {
        /* Вычисляем адрес заголовка текущего блока */
        BlockHeader* header = (BlockHeader*)((uint8_t*)pool + i * (block_size + sizeof(BlockHeader)));
        /* Инициализируем поля заголовка */
        header->marker = BLOCK_FREE;
        header->block_size = (block_size == SMALL_BLOCK_SIZE) ? SMALL_BLOCK_SIZE : LARGE_BLOCK_SIZE;
        /* Добавляем блок в начало списка свободных */
        header->next = *free_list;
        *free_list = header;
    }
}

void allocator_init(void) {
    /* Инициализируем пулы */
    init_pool(small_pool, SMALL_POOL_SIZE, SMALL_BLOCK_SIZE, &small_free_list);
    init_pool(large_pool, LARGE_POOL_SIZE, LARGE_BLOCK_SIZE, &large_free_list);
    /* Сбрасываем счетчики выделенной памяти */
    small_allocated = 0;
    large_allocated = 0;
}

void* custom_malloc(size_t size) {
    BlockHeader* header = NULL;
    /* Выделяем блок в зависимости от запрошенного размера */
    if (size <= SMALL_BLOCK_SIZE) {
        /* Проверяем наличие свободных маленьких блоков */
        if (small_free_list == NULL) {
            return NULL; // Пул исчерпан
        }
        /* Извлекаем блок из списка свободных */
        header = small_free_list;
        small_free_list = small_free_list->next;
        small_allocated++;
    }
    else if (size <= LARGE_BLOCK_SIZE) {
        /* Проверяем наличие свободных больших блоков */
        if (large_free_list == NULL) {
            return NULL; // Пул исчерпан
        }
        /* Извлекаем блок из списка свободных */
        header = large_free_list;
        large_free_list = large_free_list->next;
        large_allocated++;
    }
    else {
        /* Неподдерживаемый размер */
        return NULL;
    }
    /* Помечаем блок как используемый */
    header->marker = BLOCK_USED;
    /* Возвращаем указатель на область данных (после заголовка) */
    return (void*)((uint8_t*)header + sizeof(BlockHeader));
}

void custom_free(void* ptr) {
    /* Обработка NULL указателя (совместимо со стандартным free) */
    if (ptr == NULL) {
        return;
    }
    /* Получаем заголовок блока из указателя на данные */
    BlockHeader* header = (BlockHeader*)((uint8_t*)ptr - sizeof(BlockHeader));
    /* Проверяем валидность блока (защита от двойного освобождения) */
    if (header->marker != BLOCK_USED) {
        /* Возможно двойное освобождение или повреждение памяти */
        return;
    }
    /* Помечаем блок как свободный */
    header->marker = BLOCK_FREE;
    /* Добавляем блок обратно в соответствующий список свободных */
    if (header->block_size == SMALL_BLOCK_SIZE) {
        header->next = small_free_list;
        small_free_list = header;
        small_allocated--;
    }
    else if (header->block_size == LARGE_BLOCK_SIZE) {
        header->next = large_free_list;
        large_free_list = header;
        large_allocated--;
    }
}

void allocator_destroy(void) {
    /* Сбрасываем указатели списков свободных блоков */
    small_free_list = NULL;
    large_free_list = NULL;
    /* Сбрасываем счетчики */
    small_allocated = 0;
    large_allocated = 0;
    /* Очищаем память пулов */
    memset(small_pool, 0, sizeof(small_pool));
    memset(large_pool, 0, sizeof(large_pool));
}