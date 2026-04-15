CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall
LDFLAGS  = -lpthread
TARGET   = cliente

.PHONY: all clean

all: httplib.h $(TARGET)

# Baixa a biblioteca httplib (header-only) se ainda não existir
httplib.h:
	@echo "Baixando cpp-httplib..."
	curl -sSL https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h -o httplib.h
	@echo "httplib.h baixado com sucesso."

$(TARGET): main.cpp httplib.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp $(LDFLAGS)
	@echo "Compilado: ./$(TARGET)"

clean:
	rm -f $(TARGET) httplib.h
