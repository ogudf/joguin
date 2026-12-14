# Linux:    make
# Windows:  make windows   (compilação cruzada com MinGW-w64)
# Web:      make web       (Emscripten, WebGL 2)
CXX ?= g++
WINCXX ?= x86_64-w64-mingw32-g++
GLSLC ?= glslc
EMXX ?= $(shell command -v em++ || echo /usr/lib/emscripten/em++)
CXXFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= $(HOME)/.local
WINSDL ?= deps/SDL3-windows/x86_64-w64-mingw32

SRC = $(wildcard src/core/*.cpp src/gfx/*.cpp src/app/*.cpp)
SHADERS = $(sort $(wildcard src/gfx/shaders/*.vert src/gfx/shaders/*.frag))
GEN = build/gen/glsl_embed.h build/gen/spirv_embed.h
COMMON = -std=c++17 -MMD -MP -Ibuild/gen

OBJ = $(SRC:src/%.cpp=build/linux/%.o)
WINOBJ = $(SRC:src/%.cpp=build/windows/%.o)
BIN = trilhos
WINDIR = build/windows/dist

.DEFAULT_GOAL := all
all: $(BIN) ## compila para Linux

$(BIN): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDFLAGS) $(shell pkg-config --libs sdl3)

build/linux/%.o: src/%.cpp | $(GEN)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(COMMON) $(shell pkg-config --cflags sdl3) -c $< -o $@

build/gen/glsl_embed.h: $(SHADERS) tools/embed.sh
	@mkdir -p $(@D)
	tools/embed.sh glsl $@ $(SHADERS)

build/gen/spirv_embed.h: $(SHADERS) tools/embed.sh
	@mkdir -p $(@D)
	GLSLC=$(GLSLC) tools/embed.sh spirv $@ $(SHADERS)

windows: $(WINDIR)/trilhos.exe ## compila para Windows em build/windows/dist

$(WINDIR)/trilhos.exe: $(WINOBJ)
	@mkdir -p $(@D)
	$(WINCXX) $(WINOBJ) -o $@ -static $(WINSDL)/lib/libSDL3.dll.a
	cp $(WINSDL)/bin/SDL3.dll $(@D)/

build/windows/%.o: src/%.cpp | $(GEN) $(WINSDL)
	@mkdir -p $(@D)
	$(WINCXX) $(CXXFLAGS) $(COMMON) -I$(WINSDL)/include -c $< -o $@

$(WINSDL):
	tools/get-sdl3-windows.sh

-include $(OBJ:.o=.d) $(WINOBJ:.o=.d)

# A versão web usa o mesmo núcleo e o backend OpenGL; SDL_GPU não existe no navegador.
WEBSRC = $(filter-out src/gfx/gfx_gpu.cpp,$(SRC))
WEBFLAGS = -O2 -std=c++17 -Ibuild/gen --use-port=sdl3
WASM = web/src/wasm/trilhos.mjs

wasm: $(WASM) ## compila o C++ para WebAssembly

$(WASM): $(WEBSRC) $(wildcard src/core/*.h src/gfx/*.h src/app/*.h) build/gen/glsl_embed.h
	@mkdir -p $(@D)
	$(EMXX) $(WEBFLAGS) $(WEBSRC) -o $@ -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web \
		-sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH -sASYNCIFY

web/node_modules: web/package.json
	npm --prefix web install
	@touch $@

web: $(WASM) web/node_modules ## gera o site em build/web com o Vite
	npm --prefix web exec -- vite build web

serve: $(WASM) web/node_modules ## servidor de desenvolvimento do Vite
	npm --prefix web exec -- vite web

run: $(BIN) ## compila e joga
	./$(BIN)

demo: $(BIN) ## o jogo joga sozinho
	./$(BIN) --demo

test: $(BIN) ## testes sem janela
	./$(BIN) --test --seed 1

debug: ## recompila com sanitizadores
	$(MAKE) clean
	$(MAKE) CXXFLAGS="-O0 -g -Wall -Wextra -fsanitize=address,undefined" LDFLAGS="-fsanitize=address,undefined"

install: $(BIN) ## instala em PREFIX (padrão: ~/.local)
	install -Dm755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(BIN)

uninstall: ## remove a instalação
	rm -f $(DESTDIR)$(PREFIX)/bin/$(BIN)

clean: ## apaga o que foi compilado
	rm -rf build $(BIN) web/src/wasm

help: ## lista os alvos
	@grep -E "^[a-z]+:.*##" Makefile | sed "s/:.*## /\t/"

.PHONY: all windows wasm web serve run demo test debug install uninstall clean help
