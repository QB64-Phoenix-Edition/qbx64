# -*- mode:makefile -*-
#
# GNU Makefile for clamp
#
# Copyright (c) 2002, 2003 Raoul M. Gough
#
# This material is provided "as is", with absolutely no warranty expressed
# or implied. Any use is at your own risk.
#
# Permission to use or copy this software for any purpose is hereby granted 
# without fee, provided the above notices are retained on all copies.
# Permission to modify the code and to distribute modified code is granted,
# provided the above notices are retained, and a notice that the code was
# modified is included with the above copyright notice.
#
# History
# =======
# 2002/ 2/ 6	rmg	File creation
#
# version: $Id: Makefile,v 1.16.1.4 2003/09/30 22:10:19 Raoul Exp $
#

all: clamp test eg curry

#
# You might have to uncomment and adjust some of the following bits and
# pieces, depending on your set-up: CXX, CC, LEX and -I ...boost...
#

CXX = g++
CC = gcc
LEX = flex -Cem
YACC.y = bison -dv

CXXFLAGS = -g -Wall -Wno-unused -I /usr/include/boost -O2
# Use -Wno-unused because lex.yy.c contains some unused labels and functions

LFLAGS = 
YFLAGS = -v -d

LDLIBS = -lstdc++

#clamp.tab.h: clamp.cc
#	mv y.tab.h clamp.tab.h

lex.yy.cc: clamplex.lex clamp.tab.h
	$(LEX) -o$@ $(LFLAGS) clamplex.lex

clamplex.o: lex.yy.cc clamp.tab.h clamp_support.hh
	$(COMPILE.cc) lex.yy.cc -o clamplex.o

clamp_support.o: clamp_support.cc clamp_support.hh

clamplex: clamplex.o
	$(LINK.c) -o clamplex $?

clamp.cc: clamp.y
	$(YACC.y) $?
	mv -f clamp.tab.c clamp.cc

clamp.o: clamp.cc clamp_support.hh clamplex.h CodeGen.hh

clamp: LDLIBS := $(LDLIBS) -static
clamp: clamp.o clamplex.o clamp_support.o CodeGen.o

clean: 
	-rm *.o *.exe clamp.cc y.output clamp.tab.h lex.yy.cc lambda*.clamp_h

.PRECIOUS: %.cc

%.cc: %.clamp clamp
	./clamp "$<" "$@"
