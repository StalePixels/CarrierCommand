; sp.py asset: data/title1.bin
; symbol: title1_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove title1_bin title1
; title1_bin is the first byte of data/title1.bin. No length is stored after the data.

SECTION BANK_45

PUBLIC _title1_bin

_title1_bin:
    BINARY "../../data/title1.bin"
