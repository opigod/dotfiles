PLUGIN  = zoom-xbrz
OUT     = $(PLUGIN).so
SRC     = src/plugin.cpp
HDR     = src/shader_data.hpp
SHADER  = shaders/kineticwe_upscaler.frag
INSTALL = $(HOME)/.config/hypr/plugins/$(PLUGIN)/$(OUT)

CXX      ?= g++
CXXFLAGS ?= -O2
CXXFLAGS += -shared -fPIC -std=c++23 -fno-gnu-unique -fstack-protector-strong -Wall -Wextra
CXXFLAGS += $(shell pkg-config --cflags hyprland pixman-1 libdrm)
LDFLAGS  += -Wl,-z,relro,-z,now
LIBS      = $(shell pkg-config --libs hyprland pixman-1 libdrm glesv2)
INCLUDES  = -I/usr/include/hyprland

all: $(OUT)

$(HDR): $(SHADER) tools/embed_shader.py
	python3 tools/embed_shader.py

$(OUT): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRC) -o $(OUT) $(LDFLAGS) $(LIBS)

install: $(OUT)
	install -Dm755 $(OUT) $(INSTALL)

uninstall:
	rm -f $(INSTALL)

clean:
	rm -f $(OUT) $(HDR)

.PHONY: all install uninstall clean
