COMPFLAGS     =

CFLAGS	      = $(COMPFLAGS)
PFLAGS	      = $(COMPFLAGS)
FFLAGS	      = $(COMPFLAGS)
CCFLAGS       = $(COMPFLAGS)
CXXFLAGS      = $(COMPFLAGS)

DEST	      = /usr/games

# Uncomment this if you want system header files to be expanded
#
# SYSHDRS       =

EXTHDRS	      =

HDRS	      = rogue.h

INSTALL	      = install

LD	      = cc

LDFLAGS	      = $(COMPFLAGS)

LIBS	      = -lcurses

LINTLIBS      =

LINTFLAGS     = -u $(CFLAGS)

MAKEFILE      = Makefile

OBJS	      = armor.o \
		artifact.o \
		bag.o \
		chase.o \
		command.o \
		daemon.o \
		daemons.o \
		encumb.o \
		fight.o \
		getplay.o \
		ident.o \
		init.o \
		io.o \
		list.o \
		magic.o \
		main.o \
		maze.o \
		misc.o \
		monsdata.o \
		monsters.o \
		move.o \
		newlvl.o \
		options.o \
		pack.o \
		passages.o \
		player.o \
		potions.o \
		random.o \
		rings.o \
		rg.o \
		rip.o \
		rogue.o \
		rooms.o \
		save.o \
		scrolls.o \
		status.o \
		sticks.o \
		things.o \
		trader.o \
		vers.o \
		weapons.o \
		wizard.o

PRINT	      = pr

PRINTFLAGS    =

LP	      = lp

LPFLAGS       = 

PROGRAM       = a.out

SHELL	      = /bin/sh

SRCS	      = armor.c \
		artifact.c \
		bag.c \
		chase.c \
		command.c \
		daemon.c \
		daemons.c \
		encumb.c \
		fight.c \
		getplay.c \
		ident.c \
		init.c \
		io.c \
		list.c \
		magic.c \
		main.c \
		maze.c \
		misc.c \
		monsdata.c \
		monsters.c \
		move.c \
		newlvl.c \
		options.c \
		pack.c \
		passages.c \
		player.c \
		potions.c \
		random.c \
		rings.c \
		rg.c \
		rip.c \
		rogue.c \
		rooms.c \
		save.c \
		scrolls.c \
		status.c \
		sticks.c \
		things.c \
		trader.c \
		vers.c \
		weapons.c \
		wizard.c

all:		$(PROGRAM)

$(PROGRAM):     $(OBJS) $(LIBS) $(MAKEFILE)
		@echo "Linking $(PROGRAM) ..."
		@$(LD) $(LDFLAGS) $(OBJS) $(LIBS) -o $(PROGRAM)
		@echo "done"

clean:;		@rm -f $(OBJS) core

clobber:;	@rm -f $(OBJS) $(PROGRAM) core tags

depend:;	@mkmf -f $(MAKEFILE) ROOT=$(ROOT)

echo:;		@echo $(HDRS) $(SRCS)

-1:;		@ctags -wx $(HDRS) $(SRCS)

install:	$(PROGRAM)
		@echo Installing $(PROGRAM) in $(DEST)
		@-strip $(PROGRAM)
		@if [ $(DEST) != . ]; then \
		(rm -f $(DEST)/$(PROGRAM); $(INSTALL) -d $(DEST); $(INSTALL) $(PROGRAM) $(DEST)); fi

lint:		$(LINTLIBS) $(SRCS) $(HDRS) $(EXTHDRS)
		lint $(LINTFLAGS) $(LINTLIBS) $(SRCS)

print:;		@$(PRINT) $(PRINTFLAGS) $(HDRS) $(SRCS) | $(LP) $(LPFLAGS)

tags:           $(HDRS) $(SRCS); @ctags $(HDRS) $(SRCS)

update:		$(DEST)/$(PROGRAM)

touch:;		@touch $(SRCS) $(HDRS)

$(DEST)/$(PROGRAM): $(SRCS) $(LIBS) $(HDRS) $(EXTHDRS)
		@$(MAKE) -f $(MAKEFILE) ROOT=$(ROOT) DEST=$(DEST) install
###
armor.o: rogue.h
artifact.o: rogue.h
bag.o: rogue.h
chase.o: rogue.h
command.o: rogue.h
daemon.o: rogue.h
daemons.o: rogue.h
encumb.o: rogue.h
fight.o: rogue.h
getplay.o: rogue.h
ident.o: rogue.h
init.o: rogue.h
io.o: rogue.h
list.o: rogue.h
magic.o: rogue.h
main.o: rogue.h
maze.o: rogue.h
misc.o: rogue.h
monsdata.o: rogue.h
monsters.o: rogue.h
move.o: rogue.h
newlvl.o: rogue.h
options.o: rogue.h
pack.o: rogue.h
passages.o: rogue.h
player.o: rogue.h
potions.o: rogue.h
random.o: rogue.h
rings.o: rogue.h
rip.o: rogue.h
rogue.o: rogue.h
rooms.o: rogue.h
save.o: rogue.h
scrolls.o: rogue.h
status.o: rogue.h
sticks.o: rogue.h
things.o: rogue.h
trader.o: rogue.h
weapons.o: rogue.h
wizard.o: rogue.h
