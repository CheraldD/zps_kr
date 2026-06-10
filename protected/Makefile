CXX = g++

# Базовые флаги оптимизации и безопасности
# -O3 : Максимальная агрессивная оптимизация (раздувает ассемблер, разворачивает циклы - кошмар для Ghidra)
# -fomit-frame-pointer : Убирает регистр кадров RBP. Все переменные пляшут от изменяющегося RSP (сильно ломает декомпиляторы)
# -D_FORTIFY_SOURCE=2 -fstack-protector-all : Современная защита ОС от переполнений
CXXFLAGS = -std=c++17 -Wall -O3 -fomit-frame-pointer -D_FORTIFY_SOURCE=2 -fstack-protector-all

# Флаги для сборки динамической библиотеки .so
# -fPIC : Позиционно-независимый код (обязателен для библиотек)
# -shared : Флаг создания .so
# -fvisibility=hidden : Скрывает ВСЕ функции библиотеки в динамической таблице, кроме помеченных макросом EXPORT
SO_FLAGS = -shared -fPIC -fvisibility=hidden

# Подключение OpenSSL для HMAC
LIBS = -lcrypto -lssl

# Мы на лету меняем понятные имена функций на "машинные/системные" фейки
OBF_FLAGS = -Dis_registered=__sys_core_check_x64 -Dis_trial_valid=__hw_context_verify -Dinternal_hmac_check=vsyscall_thunk_crypto -Dis_debugged_env=__sys_kabi_verify_flags

# Имена файлов
SO_NAME = liblicense.so
APP_NAME = my_app

# Выполняется по команде `make`
all: $(SO_NAME) $(APP_NAME) protect

# 1. Сборка защищенной библиотеки
$(SO_NAME): license.cpp
	@echo "[*] Сборка скрытой библиотеки .so..."
	$(CXX) $(CXXFLAGS) $(SO_FLAGS) $(OBF_FLAGS) license.cpp -o $(SO_NAME) $(LIBS)

# 2. Сборка основного файла и линковка с библиотекой
$(APP_NAME): main.cpp encryptor.cpp
	@echo "[*] Сборка ядра программы..."
	# Линкуем через -L. -llicense.
	# RPATH=. заставляет ОС искать .so библиотеку прямо в текущей папке без sudo
	$(CXX) $(CXXFLAGS) $(OBF_FLAGS) main.cpp encryptor.cpp -o $(APP_NAME) -L. -llicense -Wl,-rpath,'.' $(LIBS)

# 3. Финальный рубеж защиты: Strip и UPX
protect: $(APP_NAME) $(SO_NAME)
	@echo "[*] Удаление символьной таблицы (Strip)..."
	strip --strip-all $(APP_NAME)
	strip --strip-unneeded $(SO_NAME)
	@echo "[*] Сжатие и обфускация PE секций (UPX)..."
	upx --best $(APP_NAME)
	upx --best $(SO_NAME)
	@echo "[*] УСПЕШНО: Комплекс защиты применен!"

# Команда очистки: `make clean`
clean:
	@echo "[*] Очистка бинарников..."
	rm -f $(APP_NAME) $(SO_NAME)