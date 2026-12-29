# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := sounds front pages2 rules2 pages rules panel rules3 panel2 view keep title1 title2 title3
SP_BANK_sounds := 38
SP_BANK_front := 37
SP_BANK_pages2 := 35
SP_BANK_rules2 := 32
SP_BANK_pages := 34
SP_BANK_rules := 31
SP_BANK_panel := 36
SP_BANK_rules3 := 33
SP_BANK_panel2 := 44
SP_BANK_view := 22
SP_BANK_keep := 13
SP_BANK_title1 := 45
SP_BANK_title2 := 46
SP_BANK_title3 := 47
SP_PAGE_NAMES := boot disk fill seen
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_fill := 46
SP_PAGE_seen := 47

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000 -pragma-define:CRT_ORG_BANK_23_L=0xC000 -pragma-define:CRT_ORG_BANK_23_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_sounds := 
SP_ASSETS_front := 
SP_ASSETS_pages2 := 
SP_ASSETS_rules2 := 
SP_ASSETS_pages := 
SP_ASSETS_rules := 
SP_ASSETS_panel := 
SP_ASSETS_rules3 := 
SP_ASSETS_panel2 := src/panel/console0.zx7 src/panel/console1.zx7 src/panel/console2.zx7 src/panel/radar.bin
SP_ASSETS_view := 
SP_ASSETS_keep := 
SP_ASSETS_title1 := data/title1.bin
SP_ASSETS_title2 := data/title2.bin
SP_ASSETS_title3 := data/title3.bin
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_fill := 
SP_ASSETS_seen := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank sounds: 16K bank 38, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_sounds)),$(TMP_DIR)/bank_sounds.o)
$(TMP_DIR)/bank_sounds.o: $(call sp_lst_files,src/sounds/sounds.lst) $(SP_ASSETS_sounds) $(DEPS) | dirs
	$(SAY) "  CC    bank sounds (src/sounds/sounds.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_38 --constsegBANK_38 \
		--datasegBANK_38 --bsssegBANK_38 \
		$(SP_SRCS_sounds) -o$@

# Bank front: 16K bank 37, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_front)),$(TMP_DIR)/bank_front.o)
$(TMP_DIR)/bank_front.o: $(call sp_lst_files,src/front/front.lst) $(SP_ASSETS_front) $(DEPS) | dirs
	$(SAY) "  CC    bank front (src/front/front.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_37 --constsegBANK_37 \
		--datasegBANK_37 --bsssegBANK_37 \
		$(SP_SRCS_front) -o$@

# Bank pages2: 16K bank 35, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_pages2)),$(TMP_DIR)/bank_pages2.o)
$(TMP_DIR)/bank_pages2.o: $(call sp_lst_files,src/pages2/pages2.lst) $(SP_ASSETS_pages2) $(DEPS) | dirs
	$(SAY) "  CC    bank pages2 (src/pages2/pages2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_35 --constsegBANK_35 \
		--datasegBANK_35 --bsssegBANK_35 \
		$(SP_SRCS_pages2) -o$@

# Bank rules2: 16K bank 32, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules2)),$(TMP_DIR)/bank_rules2.o)
$(TMP_DIR)/bank_rules2.o: $(call sp_lst_files,src/rules2/rules2.lst) $(SP_ASSETS_rules2) $(DEPS) | dirs
	$(SAY) "  CC    bank rules2 (src/rules2/rules2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_32 --constsegBANK_32 \
		--datasegBANK_32 --bsssegBANK_32 \
		$(SP_SRCS_rules2) -o$@

# Bank pages: 16K bank 34, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_pages)),$(TMP_DIR)/bank_pages.o)
$(TMP_DIR)/bank_pages.o: $(call sp_lst_files,src/pages/pages.lst) $(SP_ASSETS_pages) $(DEPS) | dirs
	$(SAY) "  CC    bank pages (src/pages/pages.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_34 --constsegBANK_34 \
		--datasegBANK_34 --bsssegBANK_34 \
		$(SP_SRCS_pages) -o$@

# Bank rules: 16K bank 31, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_31 --constsegBANK_31 \
		--datasegBANK_31 --bsssegBANK_31 \
		$(SP_SRCS_rules) -o$@

# Bank panel: 16K bank 36, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_panel)),$(TMP_DIR)/bank_panel.o)
$(TMP_DIR)/bank_panel.o: $(call sp_lst_files,src/panel/panel.lst) $(SP_ASSETS_panel) $(DEPS) | dirs
	$(SAY) "  CC    bank panel (src/panel/panel.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_36 --constsegBANK_36 \
		--datasegBANK_36 --bsssegBANK_36 \
		$(SP_SRCS_panel) -o$@

# Bank rules3: 16K bank 33, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules3)),$(TMP_DIR)/bank_rules3.o)
$(TMP_DIR)/bank_rules3.o: $(call sp_lst_files,src/rules3/rules3.lst) $(SP_ASSETS_rules3) $(DEPS) | dirs
	$(SAY) "  CC    bank rules3 (src/rules3/rules3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_33 --constsegBANK_33 \
		--datasegBANK_33 --bsssegBANK_33 \
		$(SP_SRCS_rules3) -o$@

# Bank panel2: 16K bank 44, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_panel2)),$(TMP_DIR)/bank_panel2.o)
$(TMP_DIR)/bank_panel2.o: $(call sp_lst_files,src/panel2/panel2.lst) $(SP_ASSETS_panel2) $(DEPS) | dirs
	$(SAY) "  CC    bank panel2 (src/panel2/panel2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_44 --constsegBANK_44 \
		--datasegBANK_44 --bsssegBANK_44 \
		$(SP_SRCS_panel2) -o$@

# Bank view: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_view) -o$@

# Bank keep: 16K bank 13, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_keep)),$(TMP_DIR)/bank_keep.o)
$(TMP_DIR)/bank_keep.o: $(call sp_lst_files,src/keep/keep.lst) $(SP_ASSETS_keep) $(DEPS) | dirs
	$(SAY) "  CC    bank keep (src/keep/keep.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_13 --constsegBANK_13 \
		--datasegBANK_13 --bsssegBANK_13 \
		$(SP_SRCS_keep) -o$@

# Bank title1: 16K bank 45, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_title1)),$(TMP_DIR)/bank_title1.o)
$(TMP_DIR)/bank_title1.o: $(call sp_lst_files,src/title1/title1.lst) $(SP_ASSETS_title1) $(DEPS) | dirs
	$(SAY) "  CC    bank title1 (src/title1/title1.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_45 --constsegBANK_45 \
		--datasegBANK_45 --bsssegBANK_45 \
		$(SP_SRCS_title1) -o$@

# Bank title2: 16K bank 46, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_title2)),$(TMP_DIR)/bank_title2.o)
$(TMP_DIR)/bank_title2.o: $(call sp_lst_files,src/title2/title2.lst) $(SP_ASSETS_title2) $(DEPS) | dirs
	$(SAY) "  CC    bank title2 (src/title2/title2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_46 --constsegBANK_46 \
		--datasegBANK_46 --bsssegBANK_46 \
		$(SP_SRCS_title2) -o$@

# Bank title3: 16K bank 47, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_title3)),$(TMP_DIR)/bank_title3.o)
$(TMP_DIR)/bank_title3.o: $(call sp_lst_files,src/title3/title3.lst) $(SP_ASSETS_title3) $(DEPS) | dirs
	$(SAY) "  CC    bank title3 (src/title3/title3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_47 --constsegBANK_47 \
		--datasegBANK_47 --bsssegBANK_47 \
		$(SP_SRCS_title3) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page fill: 8K page 46 (first half of 16K bank 23), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fill)),$(TMP_DIR)/page_fill.o)
$(TMP_DIR)/page_fill.o: $(call sp_lst_files,src/fill/fill.lst) $(SP_ASSETS_fill) $(DEPS) | dirs
	$(SAY) "  CC    page fill (src/fill/fill.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23_L --constsegBANK_23_L \
		--datasegBANK_23_L --bsssegBANK_23_L \
		$(SP_SRCS_fill) -o$@

# Page seen: 8K page 47 (second half of 16K bank 23), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_seen)),$(TMP_DIR)/page_seen.o)
$(TMP_DIR)/page_seen.o: $(call sp_lst_files,src/seen/seen.lst) $(SP_ASSETS_seen) $(DEPS) | dirs
	$(SAY) "  CC    page seen (src/seen/seen.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23_H --constsegBANK_23_H \
		--datasegBANK_23_H --bsssegBANK_23_H \
		$(SP_SRCS_seen) -o$@
