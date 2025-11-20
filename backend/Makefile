CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=2
LDFLAGS = -lcgic

# Detectar sistema operativo
UNAME_S := $(shell uname -s)

# Flags específicos para Linux
ifeq ($(UNAME_S), Linux)
    CFLAGS += -fstack-protector-strong -D_FORTIFY_SOURCE=2
    LDFLAGS += -z noexecstack -z relro -z now
endif

# Flags específicos para macOS
ifeq ($(UNAME_S), Darwin)
    CFLAGS += -fstack-protector
endif

SRC = search.c
OBJ = $(SRC:.c=.o)
TARGET = search.cgi

.PHONY: all clean install security-test

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)
	@echo "✅ $(TARGET) compilado exitosamente"
	@echo "🔒 Binario compilado con protecciones de seguridad"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
	@echo "🧹 Archivos de compilación eliminados"

install: $(TARGET)
	cp $(TARGET) /usr/lib/cgi-bin/ || echo "⚠️  Ajusta la ruta de instalación según tu servidor"
	chmod 755 /usr/lib/cgi-bin/$(TARGET)
	@echo "📦 $(TARGET) instalado en /usr/lib/cgi-bin/"

security-test: $(TARGET)
	@echo "🔍 Ejecutando pruebas de seguridad básicas..."
	@echo "1. Probando entrada normal..."
	curl -s "http://localhost/cgi-bin/$(TARGET)?q=pikachu&type=pokemon"
	@echo ""
	@echo "2. Probando entrada con caracteres especiales..."
	curl -s "http://localhost/cgi-bin/$(TARGET)?q=<script>alert('xss')</script>&type=pokemon"
	@echo ""
	@echo "3. Probando entrada muy larga..."
	curl -s "http://localhost/cgi-bin/$(TARGET)?q=$(shell python3 -c "print('A'*200)")&type=pokemon"
	@echo ""
	@echo "✅ Pruebas de seguridad completadas"

# Compilar versión para testing
test: CFLAGS += -DTEST_STANDALONE
test: LDFLAGS = 
test:
	$(CC) $(CFLAGS) -o test_search $(SRC) $(LDFLAGS)
	@echo "🧪 Binario de testing creado: ./test_search"

.PHONY: help
help:
	@echo "Targets disponibles:"
	@echo "  all          - Compila el CGI (default)"
	@echo "  clean        - Limpia archivos de compilación"
	@echo "  install      - Instala en directorio CGI (ajustar ruta)"
	@echo "  security-test- Ejecuta pruebas de seguridad básicas"
	@echo "  test         - Compila versión para testing"