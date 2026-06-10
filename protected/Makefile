CXX = g++

CXXFLAGS = -std=c++17 -Wall -O3 -fomit-frame-pointer -D_FORTIFY_SOURCE=2 -fstack-protector-all

SO_FLAGS = -shared -fPIC -fvisibility=hidden

LIBS = -lcrypto -lssl

OBF_FLAGS = -Dis_registered=__sys_core_check_x64 -Dis_trial_valid=__hw_context_verify -Dinternal_hmac_check=vsyscall_thunk_crypto -Dis_debugged_env=__sys_kabi_verify_flags

SO_NAME = liblicense.so
APP_NAME = my_app

all: $(SO_NAME) $(APP_NAME) protect

$(SO_NAME): license.cpp
	@echo "[*] Сборка скрытой библиотеки .so..."
	$(CXX) $(CXXFLAGS) $(SO_FLAGS) $(OBF_FLAGS) license.cpp -o $(SO_NAME) $(LIBS)

$(APP_NAME): main.cpp encryptor.cpp
	@echo "[*] Сборка ядра программы..."
	# Линкуем через -L. -llicense.
	# RPATH=. заставляет ОС искать .so библиотеку прямо в текущей папке без sudo
	$(CXX) $(CXXFLAGS) $(OBF_FLAGS) main.cpp encryptor.cpp -o $(APP_NAME) -L. -llicense -Wl,-rpath,'.' $(LIBS)

protect: $(APP_NAME) $(SO_NAME)
	strip --strip-all $(APP_NAME)
	strip --strip-unneeded $(SO_NAME)
	upx --best $(APP_NAME)
	upx --best $(SO_NAME)

clean:
	@echo "[*] Очистка бинарников..."
	rm -f $(APP_NAME) $(SO_NAME)