# ju -- 30-Dez-26 -- Makefile
# GNU Make 3.81 oder neuer. "make lernen" startet CAN-01.
CC       ?= cc
CXX      ?= c++
C_STD    ?= c17
CXX_STD  ?= c++17
SANITIZE ?=
EXTRA_WARN ?= -Werror
WARN := -Wall -Wextra -Wpedantic -Wconversion $(EXTRA_WARN)
CPPFLAGS += -Iinclude
SDKROOT := $(shell xcrun --show-sdk-path 2>/dev/null)
ifneq ($(SDKROOT),)
CPPFLAGS += -isysroot $(SDKROOT)
endif

# Der Grundstand behält die bekannten Pfade bin/array usw.
# Andere Sprachstände und instrumentierte Programme dürfen ihn nicht überschreiben.
PROFILE := $(C_STD)-$(CXX_STD)
ifneq ($(SANITIZE),)
PROFILE := $(PROFILE)-$(SANITIZE)
SAN := -fsanitize=$(SANITIZE) -fno-sanitize-recover=all -fno-omit-frame-pointer
endif
BIN := $(if $(filter c17-c++17,$(PROFILE)),bin,bin/$(PROFILE))
CFLAGS   += -std=$(C_STD) $(WARN) -g -O0 $(SAN)
CXXFLAGS += -std=$(CXX_STD) $(WARN) -g -O0 $(SAN)

C_BINS   := $(patsubst src/c/%.c,$(BIN)/%,$(wildcard src/c/*.c))
CPP_BINS := $(patsubst src/cpp/%.cpp,$(BIN)/%,$(wildcard src/cpp/*.cpp))
C_TESTS  := $(addprefix $(BIN)/,test_can01 test_can_decode test_ring_buffer test_median_filter \
  test_pid test_kinematics test_forward test_drive_loop)
CPP_TESTS := $(BIN)/test_odometry $(BIN)/test_motion $(BIN)/test_trajectory $(BIN)/test_drive_path
BINS     := $(C_BINS) $(CPP_BINS) $(C_TESTS) $(CPP_TESTS)
ifneq ($(words $(BINS)),$(words $(sort $(BINS))))
$(error Gleicher Programmname in mehreren Quellen. Bitte eindeutige Dateinamen wählen)
endif

all: $(BINS)

$(BIN):
	mkdir -p "$@"

# Nur die Programme mit gemeinsamem Code bekommen die jeweiligen Module.
$(BIN)/rekursion $(BIN)/test-bibliothek: src/funktionen.c include/funktionen.h
$(BIN)/verkettete-liste $(BIN)/test-speicher: src/liste.c include/liste.h
$(BIN)/can01_demo $(BIN)/test_can01: src/can01.c include/can01.h
$(BIN)/test_ring_buffer: src/ring_buffer.c include/ring_buffer.h
$(BIN)/test_can_decode: src/can01.c include/can01.h
$(BIN)/sensor_demo $(BIN)/test_median_filter: src/can01.c include/can01.h \
  src/ring_buffer.c include/ring_buffer.h src/median_filter.c include/median_filter.h
$(BIN)/odometry_demo $(BIN)/test_odometry $(BIN)/test_motion $(BIN)/test_trajectory $(BIN)/test_drive_path: \
  src/odometry.cpp include/odometry.hpp include/drive_calibration.h include/can_decode.h include/can01.h
# Auch die C++-Fahrversuche verwenden die einmal als C übersetzten Regler und Modelle.
LOOP_BINS := $(addprefix $(BIN)/,drive_loop_demo test_drive_loop test_drive_path)
CONTROL_BINS := $(addprefix $(BIN)/,pid_demo test_pid test_kinematics test_forward) $(LOOP_BINS)
DRIVE_HEADERS := include/diff_drive.h include/drive_calibration.h include/can_decode.h include/can01.h
CONTROL_HEADERS := include/wheel_pid.h include/wheel_control.h $(DRIVE_HEADERS)
DRIVE_OBJECTS := $(addprefix $(BIN)/,drive_loop.o motor_model.o wheel_control.o wheel_pid.o diff_drive.o)

$(LOOP_BINS): $(BIN)/drive_loop.o include/drive_loop.h
$(BIN)/drive_loop_demo $(BIN)/test_drive_loop: src/can01.c
$(BIN)/pid_demo $(LOOP_BINS): $(BIN)/motor_model.o include/motor_model.h
$(CONTROL_BINS): $(BIN)/wheel_pid.o $(BIN)/wheel_control.o $(CONTROL_HEADERS)
$(BIN)/test_pid: src/can01.c
$(BIN)/kinematics_demo $(BIN)/test_motion $(BIN)/forward_demo $(BIN)/test_trajectory \
$(CONTROL_BINS): $(BIN)/diff_drive.o $(DRIVE_HEADERS)

$(DRIVE_OBJECTS): $(BIN)/%.o: src/%.c $(CONTROL_HEADERS) Makefile | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o "$@"
$(BIN)/drive_loop.o: include/drive_loop.h
$(BIN)/motor_model.o: include/motor_model.h

# REG-01 · Der Simulator teilt sich den gesamten C-Versuch mit der Konsole.
$(BIN)/drive_loop_demo: $(BIN)/drive_experiment.o include/drive_experiment.h
$(BIN)/drive_experiment.o: src/drive_experiment.c include/drive_experiment.h include/drive_loop.h \
  include/motor_model.h $(CONTROL_HEADERS) Makefile | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o "$@"
$(BIN)/can01.o: src/can01.c include/can01.h Makefile | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o "$@"
$(BIN)/fahrspuren: scripts/fahrspuren.cpp src/odometry.cpp include/odometry.hpp \
  $(BIN)/drive_experiment.o $(BIN)/can01.o $(BIN)/can_decode.o $(DRIVE_OBJECTS) Makefile | $(BIN)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp %.o,$^) -o "$@"

# Der C++-Build nutzt den gleichen, als C übersetzten Decoder wie die C-Programme.
$(BIN)/sensor_demo $(BIN)/odometry_demo $(BIN)/test_can_decode $(BIN)/forward_demo \
$(BIN)/test_forward $(BIN)/test_trajectory $(BIN)/drive_loop_demo \
$(BIN)/test_median_filter $(BIN)/test_odometry: $(BIN)/can_decode.o include/can_decode.h include/can01.h
$(BIN)/can_decode.o: src/can_decode.c include/can_decode.h include/can01.h Makefile | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o "$@"

$(C_BINS): $(BIN)/%: src/c/%.c
$(CPP_BINS): $(BIN)/%: src/cpp/%.cpp
$(C_TESTS): $(BIN)/%: tests/%.c
$(CPP_TESTS): $(BIN)/%: tests/%.cpp
$(filter-out $(BIN)/test_can01,$(C_TESTS)) $(CPP_TESTS): tests/cases.h

$(C_BINS) $(C_TESTS): Makefile | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(filter %.c %.o,$^) -lm -o "$@"

$(CPP_BINS) $(CPP_TESTS): Makefile | $(BIN)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp %.o,$^) -o "$@"

run-%: $(BIN)/%
	./$<

debug-%: $(BIN)/%
	lldb --batch -o run -k 'bt all' -k quit ./$<

run-can01: run-can01_demo
run-sensoren: run-sensor_demo
run-odometrie: run-odometry_demo
run-kinematik: run-kinematics_demo
run-vorwaertskinematik: run-forward_demo
run-regelkreis: run-drive_loop_demo
regelkreis-csv: $(BIN)/drive_loop_demo
	@./$< --csv
regelkreis-diagramm: $(BIN)/drive_loop_demo
	@./$< --csv | python3 scripts/regelkreis_diagramm.py
simulator: $(BIN)/fahrspuren
	@./$< > "$(BIN)/reg01.js" && mv "$(BIN)/reg01.js" docs/amr/reg01.js
	@echo "Fahrspuren erneuert. Öffne docs/amr-fahrsimulator.html im Browser."
test-simulator: $(BIN)/fahrspuren
	@./$< > "$(BIN)/reg01-check.js"
	@cmp "$(BIN)/reg01-check.js" docs/amr/reg01.js || { \
	  echo "Abweichende Fahrspuren. Simulation prüfen und mit make simulator erneuern." >&2; exit 1; }
	@echo "Beide REG-01-Fahrten stimmen mit der C/C++-Simulation überein."
run-pid: run-pid_demo
run-pid-d: $(BIN)/pid_demo
	@./$< --with-d
pid-csv: $(BIN)/pid_demo
	@./$< --csv
pid-diagramm: $(BIN)/pid_demo
	@./$< --csv | python3 scripts/pid_diagramm.py

# Nur dieser optionale Vergleich bindet die lokale AMR-Firmware ein.
AMR_PROJEKT ?= ../../projekts/amr-fahrzeuglabor/amr-autonomy-lab
AMR_DRIVE_INCLUDE = $(AMR_PROJEKT)/amr/mcu_firmware/drive_node/include
# Die externe Kinematik enthält auch ESP32-Odometrie. Nur dort den Header als
# Systemheader einbinden, für die eigenen Quellen bleibt -Werror aktiv.
amr-abgleich:
	@set -eu; test -f "$(AMR_DRIVE_INCLUDE)/pid_controller.hpp" || { \
	  echo "Fahrknoten fehlt. Verwende make amr-abgleich AMR_PROJEKT=/Pfad/zu/amr-autonomy-lab" >&2; exit 1; }; \
	  tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	  $(CC) $(CPPFLAGS) $(CFLAGS) -c src/wheel_pid.c -o "$$tmp/pid.o"; \
	  $(CC) $(CPPFLAGS) $(CFLAGS) -c src/wheel_control.c -o "$$tmp/control.o"; \
	  $(CC) $(CPPFLAGS) $(CFLAGS) -c src/diff_drive.c -o "$$tmp/drive.o"; \
	  $(CXX) $(CPPFLAGS) $(CXXFLAGS) -I"$(AMR_DRIVE_INCLUDE)" tests/pid_reference.cpp \
	    "$$tmp/pid.o" "$$tmp/control.o" "$$tmp/drive.o" -o "$$tmp/abgleich"; \
	  "$$tmp/abgleich"; \
	  $(CXX) $(CPPFLAGS) $(CXXFLAGS) -isystem "$(AMR_DRIVE_INCLUDE)" tests/kinematics_reference.cpp \
	    "$$tmp/drive.o" -o "$$tmp/kinematik"; \
	  "$$tmp/kinematik"; \
	  $(CC) $(CPPFLAGS) $(CFLAGS) -c src/drive_loop.c -o "$$tmp/loop.o"; \
	  $(CC) $(CPPFLAGS) $(CFLAGS) -c src/motor_model.c -o "$$tmp/model.o"; \
	  $(CXX) $(CPPFLAGS) $(CXXFLAGS) -isystem "$(AMR_DRIVE_INCLUDE)" tests/loop_reference.cpp \
	    "$$tmp/loop.o" "$$tmp/model.o" "$$tmp/drive.o" "$$tmp/control.o" "$$tmp/pid.o" -o "$$tmp/regelkreis"; \
	  "$$tmp/regelkreis"

lernen: test-can01
export FALL
test-can01: $(BIN)/test_can01
	@echo "CAN-01 ($(C_STD))"
	@"./$<" $(if $(FALL),"$$FALL")

test-can-decode: $(BIN)/test_can_decode
test-ringpuffer: $(BIN)/test_ring_buffer
test-median: $(BIN)/test_median_filter
test-odometrie: $(BIN)/test_odometry
TESTS2 := test-can-decode test-ringpuffer test-median test-odometrie
lernen3: test-pid
test-pid: $(BIN)/test_pid
test-kinematik: $(BIN)/test_kinematics
test-bewegung: $(BIN)/test_motion
TESTS4 := test-kinematik test-bewegung
test-vorwaertskinematik: $(BIN)/test_forward
test-bahn: $(BIN)/test_trajectory
TESTS5 := test-vorwaertskinematik test-bahn
test-regelkreis: $(BIN)/test_drive_loop
test-fahrversuch: $(BIN)/test_drive_path
TESTS6 := test-regelkreis test-fahrversuch
$(TESTS2) test-pid $(TESTS4) $(TESTS5) $(TESTS6):
	@"./$<" $(if $(FALL),"$$FALL")

# Bei einem Einzelfall nur das zugehörige Prüfprogramm aufrufen.
ifeq ($(strip $(FALL)),)
lernen6: $(TESTS6)
else ifneq ($(filter L%,$(FALL)),)
lernen6: test-regelkreis
else ifneq ($(filter S%,$(FALL)),)
lernen6: test-fahrversuch
else
lernen6:
	@echo "Unbekannter Testfall. Erlaubt sind L und S mit Fallnummer." >&2; exit 2
endif

ifeq ($(strip $(FALL)),)
lernen5: $(TESTS5)
else ifneq ($(filter F%,$(FALL)),)
lernen5: test-vorwaertskinematik
else ifneq ($(filter B%,$(FALL)),)
lernen5: test-bahn
else
lernen5:
	@echo "Unbekannter Testfall. Erlaubt sind F und B mit Fallnummer." >&2; exit 2
endif

ifeq ($(strip $(FALL)),)
lernen4: $(TESTS4)
else ifneq ($(filter K%,$(FALL)),)
lernen4: test-kinematik
else ifneq ($(filter V%,$(FALL)),)
lernen4: test-bewegung
else
lernen4:
	@echo "Unbekannter Testfall. Erlaubt sind K und V mit Fallnummer." >&2; exit 2
endif

ifeq ($(strip $(FALL)),)
lernen2: $(TESTS2)
else ifneq ($(filter D%,$(FALL)),)
lernen2: test-can-decode
else ifneq ($(filter R%,$(FALL)),)
lernen2: test-ringpuffer
else ifneq ($(filter M%,$(FALL)),)
lernen2: test-median
else ifneq ($(filter O%,$(FALL)),)
lernen2: test-odometrie
else
lernen2:
	@echo "Unbekannter Testfall. Erlaubt sind D, R, M und O mit Fallnummer." >&2; exit 2
endif

# Die Gesamtprüfung führt die neuen Gruppen immer vollständig aus.
test-c: test-can01 $(C_TESTS) $(BIN)/test-bibliothek $(BIN)/test-speicher $(BIN)/datei-io \
  $(BIN)/kinematics_demo $(BIN)/forward_demo $(BIN)/drive_loop_demo
	@./$(BIN)/test_can_decode
	@./$(BIN)/test_ring_buffer
	@./$(BIN)/test_median_filter
	@./$(BIN)/test_pid
	@./$(BIN)/test_kinematics
	@./$(BIN)/test_forward
	@./$(BIN)/test_drive_loop
	@sh tests/test_drive_loop_cli.sh "$(CURDIR)/$(BIN)/drive_loop_demo"
	@sh tests/test_kinematics_cli.sh "$(CURDIR)/$(BIN)/kinematics_demo"
	@sh tests/test_forward_cli.sh "$(CURDIR)/$(BIN)/forward_demo"
	@./$(BIN)/test-bibliothek
	@./$(BIN)/test-speicher
	@sh tests/test_datei.sh "$(CURDIR)/$(BIN)/datei-io"

test-cpp: $(CPP_TESTS) $(BIN)/class-person-v02 $(BIN)/vererbung
	@./$(BIN)/test_odometry
	@./$(BIN)/test_motion
	@./$(BIN)/test_trajectory
	@./$(BIN)/test_drive_path
	@sh tests/test_datei.sh "$(CURDIR)/$(BIN)/class-person-v02"
	@./$(BIN)/vererbung

test: test-c test-cpp
	@echo "Selbsttests und Dateiprüfungen bestanden."

# Je Sollausgabe ein eigener temporärer Ordner, auch bei parallelem Make.
SOLL := $(basename $(notdir $(wildcard tests/erwartet/*.txt)))
vergleich: $(addprefix vergleich-,$(SOLL))
	@echo "Soll-Ist-Vergleich bestanden ($(words $(SOLL)) Programme)."

vergleich-%: $(BIN)/% tests/erwartet/%.txt
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	  (cd "$$tmp" && "$(CURDIR)/$<" </dev/null >ausgabe); \
	  diff -u "tests/erwartet/$*.txt" "$$tmp/ausgabe"

erwartet-%: $(BIN)/%
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	  (cd "$$tmp" && "$(CURDIR)/$<" </dev/null >ausgabe); \
	  cp "$$tmp/ausgabe" "tests/erwartet/$*.txt"; \
	  echo "tests/erwartet/$*.txt geschrieben. Inhalt von Hand prüfen."

# Programme ohne Sollausgabe und ohne eigenen Test ebenfalls starten.
REST := $(filter-out $(addprefix $(BIN)/,$(SOLL) test-bibliothek test-speicher class-person-v02) $(C_TESTS) $(CPP_TESTS),$(BINS))
check: all test vergleich test-simulator
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	  cd "$$tmp"; for prog in $(REST); do "$(CURDIR)/$$prog" </dev/null >/dev/null; done
	@echo "$(words $(BINS)) Programme erfolgreich gestartet ($(PROFILE))."

matrix:
	$(MAKE) check C_STD=c17 CXX_STD=c++17
	$(MAKE) check C_STD=c23 CXX_STD=c++20
	$(MAKE) check C_STD=c23 CXX_STD=c++23

asan:
	$(MAKE) check SANITIZE=address,undefined

FORMAT_FILES := $(wildcard include/*.h include/*.hpp src/*.c src/*.cpp \
  src/c/*.c src/cpp/*.cpp tests/*.h tests/*.c tests/*.cpp scripts/fahrspuren.cpp)
CLANG_TIDY ?= $(or $(shell command -v clang-tidy),$(firstword $(wildcard /opt/homebrew/opt/llvm/bin/clang-tidy /usr/local/opt/llvm/bin/clang-tidy)),clang-tidy)

format-check:
	clang-format --dry-run --Werror $(FORMAT_FILES)

namen:
	$(CLANG_TIDY) --config-file=tests/konventionen/namen.yaml \
	  src/can01.c src/can_decode.c src/ring_buffer.c src/median_filter.c src/liste.c \
	  src/wheel_pid.c src/wheel_control.c src/c/pid_demo.c \
	  src/drive_loop.c src/motor_model.c src/drive_experiment.c src/c/drive_loop_demo.c \
	  src/diff_drive.c src/c/kinematics_demo.c src/c/forward_demo.c \
	  src/c/can01_demo.c src/c/sensor_demo.c tests/test_*.c -- -std=c17 $(CPPFLAGS)
	$(CLANG_TIDY) --config-file=tests/konventionen/namen.yaml \
	  src/odometry.cpp scripts/fahrspuren.cpp src/cpp/odometry_demo.cpp tests/test_odometry.cpp tests/test_motion.cpp \
	  tests/test_trajectory.cpp tests/test_drive_path.cpp -- -std=c++17 $(CPPFLAGS)

doku:
	@mkdir -p bin/doxygen
	doxygen tests/konventionen/Doxyfile

# Der PDF-Bau verwendet die separate Vorlage, ohne die C-/C++-Ziele zu erweitern.
SCHREIBEN_MD_PDF ?= $(firstword $(wildcard ../schreiben_md_pdf ../schreiben_md_pdf_github ../../latex/schreiben_md_pdf_github))
pdf lernuebersicht:
	@sh scripts/handbuecher.sh "$(SCHREIBEN_MD_PDF)" "$@"

konventionen: format-check namen doku

clean:
	rm -rf bin

.PHONY: all clean run-can01 lernen test-can01 test-c test-cpp test vergleich check matrix asan
.PHONY: lernen2 $(TESTS2) run-sensoren run-odometrie
.PHONY: lernen3 test-pid run-pid run-pid-d pid-csv pid-diagramm amr-abgleich
.PHONY: lernen4 $(TESTS4) run-kinematik
.PHONY: lernen5 $(TESTS5) run-vorwaertskinematik
.PHONY: lernen6 $(TESTS6) run-regelkreis regelkreis-csv regelkreis-diagramm
.PHONY: simulator test-simulator
.PHONY: format-check namen doku pdf lernuebersicht konventionen
