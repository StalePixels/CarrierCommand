# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := view keep
SP_BANK_view := 22
SP_BANK_keep := 13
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
SP_ASSETS_view := 
SP_ASSETS_keep := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_fill := 
SP_ASSETS_seen := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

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
