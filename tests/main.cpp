#include <gmock/gmock.h>

int main(int argc, char** argv) {
    // обрабатываем параметры gtest и gmock
    ::testing::InitGoogleMock(&argc, argv);
    // запускаем все выбранные тесты
    return RUN_ALL_TESTS();
}
