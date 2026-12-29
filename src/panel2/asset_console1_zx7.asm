; sp.py asset: src/panel/console1.zx7
; symbol: console1_zx7
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove console1_zx7 panel2
; console1_zx7 is the first byte of src/panel/console1.zx7. No length is stored after the data.

SECTION BANK_44

PUBLIC _console1_zx7

_console1_zx7:
    BINARY "../panel/console1.zx7"
