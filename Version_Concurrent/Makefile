CC = gcc
LD = gcc
CFLAGS = -g -O3 -pg -Wall -pedantic -pthread -c
LDFLAGS = -O3 -pg -pthread -o

# libraries
LIBS = -L. -lm
INCLUDES = -I.

# Treat NT and non-NT windows the same
ifeq ($(OS),Windows_NT)
	OS = Windows
endif

ifeq ($(OS),Windows)
	EXE = .exe
	DEL = del
else	#assume Linux/Unix
	EXE =
	DEL = rm
endif

all:	AntTspCon$(EXE)

OBJ = AntTspCon.o Ant.o Tsp.o
AntTspCon$(EXE):        $(OBJ)
		$(LD) $(OBJ) $(LIBS) $(LDFLAGS) $@

%.o: 	%.c %.h
		$(CC) $(INCLUDES) $(CFLAGS) $<

clean:
		$(DEL) *.o
		$(DEL) AntTspCon$(EXE)
