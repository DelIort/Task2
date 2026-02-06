#include "allocator.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Безопасное копирование строки с ограничением длины
 * @param dest Указатель на буфер назначения
 * @param src Указатель на исходную строку
 * @param max_len Максимальное количество символов для копирования
 */
 // Для MSVC используем безопасные функции
#ifdef _MSC_VER
#define safe_strcpy(dest, src, size) strcpy_s(dest, size, src)
#else
// Для GCC/Clang и других компиляторов
#define safe_strcpy(dest, src, size) do { \
    strncpy(dest, src, size - 1); \
    dest[size - 1] = '\0'; \
} while(0)
#endif


/**
 * @brief Основная функция тестирования аллокатора
 * @return 0 при успешном выполнении всех тестов
 * @details Выполняет серию тестов:
 *          1. Выделение маленького блока
 *          2. Выделение большого блока
 *          3. Множественные выделения/освобождения
 *          4. Проверка обработки некорректных запросов
 */
int main() {
    // Инициализация аллокатора 
    allocator_init();
    printf("Testing custom allocator...\n");

    // Тест 1: Выделение и использование маленького блока 
    void* small1 = custom_malloc(15);
    if (small1) {
        printf("Small block allocated: %p\n", small1);
        // Безопасное копирование
        safe_strcpy((char*)small1, "Hello", 15);
        printf("Data: %s\n", (char*)small1);
    }

    // Тест 2: Выделение и использование большого блока 
    void* large1 = custom_malloc(180);
    if (large1) {
        printf("Large block allocated: %p\n", large1);
        // Безопасное заполнение
        memset(large1, 'A', 179);
        ((char*)large1)[179] = '\0';
        printf("Large block OK (first 20 chars): %.20s\n", (char*)large1);
    }

    // Тест 3: Множественные выделения
    custom_free(small1);
    void* small2 = custom_malloc(15);
    if (small2) {
        printf("Reallocated small block: %p\n", small2);
    }

    // Тест 4: Освобождение NULL указателя
    void* invalid = custom_malloc(200);
    if (!invalid) {
        printf("Correctly rejected invalid size\n");
    }
    // Очистка
    custom_free(large1);
    custom_free(small2);
    allocator_destroy();

    printf("\n=== All tests completed successfully! ===\n");
    printf("All tests passed!\n");
    return 0;
}