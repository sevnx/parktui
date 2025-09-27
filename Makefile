TARGET ?= parking-simulator

SRC_DIR ?= src
RESOURCES_DIR ?= src/resources
BUILD_DIR ?= build
OBJDIR := objdir

# Compiler
CC = gcc
CC_CFLAGS = -Wall
CC_LFLAGS =
CC_LDLIBS = -lncurses

SOURCES := \
	main.c

# https://www.gnu.org/software/make/manual/html_node/Text-Functions.html
# https://www.gnu.org/software/make/manual/html_node/File-Name-Functions.html
SOURCES := $(addprefix ${SRC_DIR}/,${SOURCES})
OBJECTS := $(patsubst ${SRC_DIR}/%.c,${BUILD_DIR}/${OBJDIR}/%.o,${SOURCES})

PHONY := all

all: compile
	@echo ${OBJECTS}

PHONY += compile
compile: ${OBJECTS}
	${CC} ${CC_CFLAGS} -o ${BUILD_DIR}/${TARGET} ${OBJECTS} ${CC_LDLIBS}

# https://www.gnu.org/software/make/manual/html_node/Automatic-Variables.html
# https://www.gnu.org/software/make/manual/html_node/Prerequisite-Types.html
${BUILD_DIR}/${OBJDIR}/%.o: ${SRC_DIR}/%.c | ${BUILD_DIR}
	mkdir -p $(dir $@)
	${CC} ${CC_CFLAGS} --embed-dir=${RESOURCES_DIR} -c -o $@ $<

${OBJDIR}: | ${BUILD_DIR}
	mkdir -p ${OBJDIR}

${BUILD_DIR}:
	mkdir -p ${BUILD_DIR}

PHONY += clean
clean:
	rm -dr ${BUILD_DIR}

# ---
#  Dev utils
# ---
PHONY += reload
reload: clean compile
	./${BUILD_DIR}/${TARGET}

.PHONY: ${PHONY}
