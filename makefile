# Компилятор MinGW
CXX = g++

# Флаги компилятора
# -mconsole : Явно указываем, что это консольное приложение (исправляет ошибку wWinMain)
# -std=c++11: Нужен для std::thread и mutex
# -O2       : Оптимизация
CXXFLAGS = -std=c++11 -Wall -O2 -mconsole

# Библиотеки
# -lws2_32  : Сокеты Windows
# -lmingw32 : Библиотека MinGW (должна идти ПЕРВОЙ в списке библиотек)
LDFLAGS = -lmingw32 -lws2_32

# Целевые файлы
TARGET_SERVER = server.exe
TARGET_CLIENT = client.exe

# Исходные файлы
SRC_SERVER = server.cpp
SRC_CLIENT = client.cpp

# Цель по умолчанию
all: $(TARGET_SERVER) $(TARGET_CLIENT)

# Сборка сервера
$(TARGET_SERVER): $(SRC_SERVER)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

# Сборка клиента
$(TARGET_CLIENT): $(SRC_CLIENT)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

# Очистка
clean:
	del /Q $(TARGET_SERVER) $(TARGET_CLIENT) 2>nul
	@echo Очистка завершена.

# Запуск сервера
run-server: $(TARGET_SERVER)
	./$(TARGET_SERVER)

# Запуск клиента
run-client: $(TARGET_CLIENT)
	./$(TARGET_CLIENT)

# Псевдо-цели
.PHONY: all clean run-server run-client