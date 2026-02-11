CC = gcc
LDLIBS += $(shell pkg-config --libs gstreamer-1.0)
CFLAGS += $(shell pkg-config --cflags gstreamer-1.0) \
	-Wall -O2 \
	-I ./include \

all: build/main.out build/test.out

install-deps:
	apt-get update && apt-get install -y libgstreamer1.0-dev gstreamer1.0-tools gstreamer1.0-plugins-base gstreamer1.0-plugins-good

build:
	mkdir -p build/

build/main.out: src/main.c include/*.h | build
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

build/test.out: src/test.c include/*.h | build
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -rf build/
