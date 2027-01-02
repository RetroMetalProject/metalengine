# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# pce: build with `tools/rpi build pce`. A standard-library kernel on
# components/emu_platform: retro-go's PCE-GO (third_party/pce-go, retro-go 4ced120, unchanged) and our glue
# (machine/pce.c, from the ESP32 version's firmware/pce at 65c9815).

COMPONENTS = rmlink rmfiles rmsettings rmapps rmui rmlook rmbrowse rminput rminputui rmvideo rmsound rmnet rmnetui emu_platform filecmd rmboot

include ../../mk/circle-stdlib.mk

PCEGO	= third_party/pce-go
PCEOBJS	= $(PCEGO)/gfx.o $(PCEGO)/h6280.o $(PCEGO)/pce.o $(PCEGO)/pce-go.o $(PCEGO)/psg.o

OBJS	= main.o machine/pce.o $(PCEOBJS) \
	  emu_kernel.o rmfan.o rmsplash.o rmsplashdraw.o emu_screens.o emu_states.o rmui.o rmlink.o rmsettings.o rmclock.o rmnet.o udpconnection.o rmnetui.o rmnetui_pi.o rmfileserver.o qrcodegen.o rmfiles.o rmapps.o rminput.o rmpadmap.o rmvideo.o \
	  rmsound.o usbdevicefactory.o usbgamepadxboxone.o \
	  emu_outer.o rminputui.o rminputui_pi.o emu_card.o emu_files.o rmlook.o rmlookvideo.o rmbrowse.o rmimage.o rmimagedevice.o fm.o fmscreen.o fmkeys.o fmhost.o machine/pce_outer.o

C_STANDARD = -std=gnu17

# the core as retro-go builds it (RETRO_GO: its log and CRC-32 through machine/rg_system.h; -O3, as its
# CMakeLists.txt); upstream's warnings are upstream's
DEFINE	+= -DRETRO_GO
EXTRAINCLUDE += -Imachine -I$(PCEGO) -I$(RASPMETAL)/components/emu_platform/compat
$(PCEOBJS) $(PCEOBJS:.o=.d): CFLAGS += -O3 -w

# rmnet (the cable or Wi-Fi, as the launcher) and NETWORK (rmnetui), the Wi-Fi libraries before
# circle-stdlib's own list; the DHCP fix (patches/circle/0002) through udpconnection.o
DEFINE	+= -DEMU_RMNET
EXTRALIBS = $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a \
	    $(CIRCLEHOME)/lib/sound/libsound.a

EXTRACLEAN = machine/*.o machine/*.d $(PCEGO)/*.o $(PCEGO)/*.d

include $(CIRCLEHOME)/Rules.mk
include ../../mk/circle-stdlib-end.mk

-include $(DEPS)
