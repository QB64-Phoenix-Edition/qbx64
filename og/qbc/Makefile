VERSION=0.7.0

include Makefile.sets

VPATH += src

all: qbc

MACRO_FILES=\
	$(wildcard macro/*.hh)


LANGUAGE_FILES=\
	$(wildcard language/*.hh)


ARCHFILES=\
	src/main.cc \
	src/printf.cc src/printf.hh \
	src/parser.cc src/parser.hh \
	src/parser_lexiterator.hh \
	 src/parser_framework.hh \
	 src/parser_meat.hh \
	 src/parser_operators.hh \
	 src/parser_clike.hh \
	  src/parser_clike_if.hh \
	  src/parser_clike_case.hh \
	  src/parser_clike_repeat.hh \
	  src/parser_clike_doforwhile.hh \
	 src/parser_lambda.hh \
	 src/parser_nonterminal.hh \
	src/binding.cc src/binding.hh \
	src/symtables.hh \
	src/lexer.cc src/lexer.hh src/lexer.cc.re \
	src/tokens.cc src/tokens.hh \
	src/types.cc src/types.hh \
	src/util.cc src/util.hh \
	\
	src/expr.cc src/expr.hh \
	src/compile.cc src/compile.hh \
	src/typenameof.hh \
	src/stmt.cc src/stmt.hh \
	src/dprintf.cc src/dprintf.hh \
	src/tristate src/blocksetting \
	src/gunzip.hh \
	\
	data/stmt_parser.hh data/func_parser.hh \
	data/lexlist.inc data/lexpairs.inc \
	data/lexnames.inc data/lextokens.inc \
	data/libpieces.cc data/libpieces.hh \
	data/nonstatements.hh \
	src/parse_language_base.cc \
	$(MACRO_FILES) $(LANGUAGE_FILES) \
	\
	lib/zopfli/blocksplitter.c lib/zopfli/blocksplitter.h \
	lib/zopfli/cache.c lib/zopfli/cache.h \
	lib/zopfli/deflate.c lib/zopfli/deflate.h \
	lib/zopfli/hash.c lib/zopfli/hash.h \
	lib/zopfli/katajainen.c lib/zopfli/katajainen.h \
	lib/zopfli/lz77.c lib/zopfli/lz77.h \
	lib/zopfli/squeeze.c lib/zopfli/squeeze.h \
	lib/zopfli/tree.c lib/zopfli/tree.h \
	lib/zopfli/util.c lib/zopfli/util.h \
	lib/zopfli/zlib_container.c lib/zopfli/zlib_container.h \
	lib/zopfli/zopfli.h \
	\
	doc/Statements.txt \
	doc/ToFigureOut.txt \
	doc/ArrayTypes.txt \
	doc/VarTypes.txt \
	doc/PrintAndUsing.txt \
	doc/DataAndRead.txt \
	doc/SourceLayout.txt \
	doc/Gosub.txt \
	doc/Error.txt \
	doc/Parser.txt \
	doc/VarNames.txt \
	doc/Streams.txt \
	doc/Consoles.txt \
	doc/ViewAndWindow.txt \
	doc/LanguagePattern.txt \
	obsolete/parser-spirit.cc \
	obsolete/parser-custom.cc \
	obsolete/qb.y \
	obsolete/qb.l \
	\
	Makefile.sets \
	COPYING

ARCHDIR=archives/
ARCHNAME=qbc-$(VERSION)

CPPFLAGS += -fPIC

SDL_CONFIG ?= sdl-config
PKG_CONFIG ?= pkg-config

SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags 2>/dev/null || $(PKG_CONFIG) sdl --cflags 2>/dev/null)
SDL_LIBS   ?= $(shell $(SDL_CONFIG) --libs   2>/dev/null || $(PKG_CONFIG) sdl --libs   2>/dev/null)

CPPFLAGS   += $(SDL_CFLAGS)
CPPFLAGS   += -I.
LIB_LDLIBS += $(SDL_LIBS) -lslang

CXXFLAGS += -g
CXXFLAGS += -std=gnu++20
CXXFLAGS += -ffunction-sections

DEPFLAGS ?= -MMD -MP
CPPFLAGS += $(DEPFLAGS)

AR = ar

OBJS = \
	lexer.o parser.o expr.o binding.o \
	tokens.o stmt.o compile.o \
	dprintf.o types.o main.o util.o printf.o \
	libpieces.o

ZOPFLI_OBJS=lib/zopfli/cache.o lib/zopfli/blocksplitter.o \
            lib/zopfli/deflate.o \
            lib/zopfli/hash.o lib/zopfli/katajainen.o \
            lib/zopfli/lz77.o lib/zopfli/squeeze.o \
            lib/zopfli/tree.o lib/zopfli/util.o \
            lib/zopfli/zlib_container.o

DEPS = $(OBJS:.o=.d) $(ZOPFLI_OBJS:.o=.d)
-include $(DEPS)

qbc: $(OBJS)
	$(CXX) $(CPPDEBUG) -o $@ $^                   $(LDFLAGS) $(LDLIBS)

RE2C ?= re2c

# `src/lexer.cc` is checked into the repo.
# Regenerating it requires re2c and is only done when explicitly requested.
regen-lexer: src/lexer.cc.re
	$(RE2C) -d -o "src/lexer.cc".tmp "$<"
	sed "s|src/lexer.cc.tmp|src/lexer.cc|g" "src/lexer.cc".tmp > "src/lexer.cc".tmp2 && mv -f "src/lexer.cc".tmp2 "src/lexer.cc".tmp
	- rm -f "src/lexer.cc"
	mv -f "src/lexer.cc".tmp "src/lexer.cc"
	chmod -w "src/lexer.cc"

regen-lexer-dot: src/lexer.cc.re
	$(RE2C) -D -o "src/lexer.dot" "$<"

libpieces.o: data/libpieces.cc data/libpieces.hh src/gunzip.hh
	$(CXX) -c -o $@ $< $(CXXFLAGS) $(CPPFLAGS) $(CPPDEBUG)

parse_language_base: src/parse_language_base.cc printf.o $(ZOPFLI_OBJS)
	$(CXX) $(CPPDEBUG) -o $@ $^ $(CXXFLAGS) $(filter-out -MMD -MP,$(CPPFLAGS))

remake_data: parse_language_base $(MACRO_FILES) $(LANGUAGE_FILES)
	./"$<" $(MACRO_FILES) $(LANGUAGE_FILES)

clean:
	rm -f $(OBJS) $(DEPS)
	rm -f $(LIBOBJS)
distclean: clean
	rm -f *~ core
realclean: distclean

FORCE: ;

QBC ?= ./qbc
TEST_CATEGORY ?=
TEST_PATTERN ?= *.bas
FILE ?=

test: test-compile

test-compile: qbc
	./tests/assert.sh ./tests/compile_tests.sh "$(QBC)" "$(TEST_CATEGORY)" "$(TEST_PATTERN)"

test-qbasic: qbc
	./tests/assert.sh ./tests/qbasic_tests.sh "$(QBC)"

test-one: qbc
	./tests/assert.sh ./tests/compile_tests.sh "$(QBC)" --file "$(FILE)"

.PHONY: clean distclean realclean test test-compile test-qbasic test-one regen-lexer regen-lexer-dot FORCE
