; sp.py asset: src/panel/console2.zx7
; symbol: console2_zx7
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove console2_zx7 panel2
; console2_zx7 is the first byte of src/panel/console2.zx7. No length is stored after the data.

SECTION BANK_44

PUBLIC _console2_zx7

_console2_zx7:
    BINARY "../panel/console2.zx7"
