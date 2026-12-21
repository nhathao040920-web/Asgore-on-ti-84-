# ----------------------------
# TI-84 Plus CE CEdev Makefile
# Builds ASGORE.8xp natively for eZ80
# ----------------------------

NAME = ASGORE
ICON =
DESCRIPTION = "Undertale Asgore Boss Fight"
COMPRESSED = NO
ARCHIVED = NO

CFLAGS = -Wall -Wextra -Oz
CXXFLAGS = -Wall -Wextra -Oz

include $(shell cedev-config --makefile)
