CC = gcc
CFLAGS = -Wall -g -Iinclude
LDFLAGS =

all: folders controller runner

controller: bin/controller
	@ln -sf bin/controller controller

runner: bin/runner
	@ln -sf bin/runner runner

folders:
	@mkdir -p src include obj bin tmp

bin/controller: obj/controller.o obj/funcoes_auxiliares.o
	$(CC) $(LDFLAGS) $^ -o $@

bin/runner: obj/runner.o obj/funcoes_auxiliares.o
	$(CC) $(LDFLAGS) $^ -o $@

obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj bin tmp log.txt controller runner