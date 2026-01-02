TARGET ?= parktui
VERSION ?= latest

SRC_DIR ?= src
RESOURCES_DIR ?= src/resources
BUILD_DIR ?= build
OBJDIR := objdir

# Compiler
# https://www.gnu.org/software/make/manual/html_node/Implicit-Variables.html
CC ?= gcc
CFLAGS ?= -Wall \
		 -Wextra \
		 -Wfloat-equal \
		 -Wundef \
		 -Wshadow \
		 -Wpointer-arith \
		 -Wcast-align \
		 -Wstrict-prototypes \
		 -Wstrict-overflow=5 \
		 -Wwrite-strings \
		 -Wcast-qual \
		 -Wswitch-enum \
		 -Wconversion \
		 -Wunreachable-code \
		 -I${SRC_DIR} \
		 -D_XOPEN_SOURCE_EXTENDED \
		 -D_XOPEN_SOURCE=700 \
		 -std=c23
LDFLAGS ?=
LDLIBS ?= -lncursesw

BUILD_MODE ?= debug
ifeq ($(BUILD_MODE),debug)
    CFLAGS += -DDEBUG -g -O0
else ifeq ($(BUILD_MODE),release)
    CFLAGS += -DNDEBUG -O2
else
    $(error BUILD_MODE must be either 'debug' or 'release')
endif

# https://www.gnu.org/software/make/manual/html_node/Text-Functions.html
# https://www.gnu.org/software/make/manual/html_node/File-Name-Functions.html
SOURCES := \
	main.c \
	lib/logger/logger.c \
	lib/alloc/arena.c \
	lib/ui/terminal.c \
	lib/ui/window.c \
	lib/ui/layout_utils.c \
	lib/ui/text.c \
	lib/time/instant.c \
	lib/error/unwrap.c \
	lib/random/random.c \
	core/game/game.c \
	core/game/session.c \
	core/game/parking.c \
	core/game/session_state.c \
	core/game/session_time.c \
	core/game/vehicle/vehicle.c \
	core/game/vehicle/manager.c \
	core/fsm/fsm.c \
	core/fsm/dialog.c \
	core/fsm/states/configuring.c \
	core/fsm/states/playing.c \
	core/fsm/states/paused.c \
	core/fsm/states/finished.c \
	core/fsm/states/upgrade.c \
	core/event/event.c \
	core/event/list.c \
	core/event/manager.c \
	core/config/level.c \
	core/config/game_config.c \
	core/config/session_config.c \
	core/ui/view.c \
	core/ui/view_stack.c \
	core/ui/ui_handler.c \
	core/ui/views/welcome.c \
	core/ui/views/session.c \
	core/ui/views/error.c \
	core/ui/views/pause.c \
	core/ui/views/dialog.c \
	core/ui/views/map_select.c \
	core/ui/views/game_over.c \
	core/ui/views/upgrade.c \
	core/ui/components/menu_select.c \
	core/ui/components/stat_card.c \
	core/ui/components/upgrade_menu_select.c \
	core/map/map.c \
	core/map/list.c \
	core/map/cell.c \
	core/map/direction.c \
	core/map/slot.c \
	core/map/dirty_tracker.c \
	core/utils/scratch_arena.c \
	core/upgrade/list.c \
	core/upgrade/upgrade.c \
	core/upgrade/manager.c \

SOURCES := $(addprefix ${SRC_DIR}/,${SOURCES})
OBJECTS := $(patsubst ${SRC_DIR}/%.c,${BUILD_DIR}/${OBJDIR}/%.o,${SOURCES})

PHONY := all
all: compile
	@echo ${OBJECTS}

PHONY += compile
compile: ${OBJECTS}
	${CC} ${CFLAGS} -o ${BUILD_DIR}/${TARGET} ${OBJECTS} ${LDFLAGS} ${LDLIBS}

# https://www.gnu.org/software/make/manual/html_node/Automatic-Variables.html
# https://www.gnu.org/software/make/manual/html_node/Prerequisite-Types.html
${BUILD_DIR}/${OBJDIR}/%.o: ${SRC_DIR}/%.c | ${BUILD_DIR}
	mkdir -p $(dir $@)
	${CC} ${CFLAGS} --embed-dir=${RESOURCES_DIR} -c -o $@ $<

${OBJDIR}: | ${BUILD_DIR}
	mkdir -p ${OBJDIR}

${BUILD_DIR}:
	mkdir -p ${BUILD_DIR}

PHONY += clean
clean:
	rm -dr ${BUILD_DIR}


CONTAINER_ENGINE ?= docker
CONTAINER_FILE ?= Containerfile
IMAGE_NAME ?= ${TARGET}:${VERSION}

PHONY += container
container:
	${CONTAINER_ENGINE} build -t ${IMAGE_NAME} -f ${CONTAINER_FILE} .


# Black Magic, use container to build the binary and take out from container.
PHONY += build-static
build-static: container | ${BUILD_DIR}
	${CONTAINER_ENGINE} create --name tmp-${TARGET} ${IMAGE_NAME}
	${CONTAINER_ENGINE} export tmp-${TARGET} | tar -x --to-stdout app > ${BUILD_DIR}/${TARGET}
	${CONTAINER_ENGINE} rm tmp-${TARGET}
	chmod +x ${BUILD_DIR}/${TARGET}

# ---
#  Dev utils
# ---
PHONY += rebuild
rebuild: clean compile

PHONY += reload
reload: rebuild
	./${BUILD_DIR}/${TARGET}

PHONY += bear
bear: clean
	bear -- make compile

PHONY += format
format:
	find src/ -iname '*.c' -o -iname '*.h' | xargs clang-format -i --style=file

PHONY += debug
debug: clean compile
	gdb ./${BUILD_DIR}/${TARGET}

PHONY += release
release: clean
	BUILD_MODE=release make compile

.PHONY: ${PHONY}
