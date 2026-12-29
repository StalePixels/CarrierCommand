; sp.py asset: data/title2.bin
; symbol: title2_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove title2_bin title2
; title2_bin is the first byte of data/title2.bin. No length is stored after the data.

SECTION BANK_46

PUBLIC _title2_bin

_title2_bin:
    BINARY "../../data/title2.bin"
