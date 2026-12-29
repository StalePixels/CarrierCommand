; sp.py asset: data/title3.bin
; symbol: title3_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove title3_bin title3
; title3_bin is the first byte of data/title3.bin. No length is stored after the data.

SECTION BANK_47

PUBLIC _title3_bin

_title3_bin:
    BINARY "../../data/title3.bin"
