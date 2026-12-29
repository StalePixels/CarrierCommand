; sp.py asset: src/panel/radar.bin
; symbol: radar_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove radar_bin panel2
; radar_bin is the first byte of src/panel/radar.bin. No length is stored after the data.

SECTION BANK_44

PUBLIC _radar_bin

_radar_bin:
    BINARY "../panel/radar.bin"
