# State

The state is one block in bank 2, 0xB700 to 0xBFFF. The bytes from 0xB800 on are the start values of a new game as they are in the file, and exactly these 2048 bytes are a saved game. The bytes below 0xB800 keep their values from one game to the next.

Fields of the records are in [objects](objects.md) and [islands](islands.md). The pictures at 0xB765 to 0xB7C4 and 0xBAC0 to 0xBAFF are constants in the middle of the block. Gaps in the table are zeros that nothing uses.

## Input, camera, pointer, page

| Address | Bytes | Name | Meaning |
|---|---|---|---|
| 0xB700 | 16 | `pointer_under` | the display under the pointer: 8 bytes when its x is a multiple of 8, else 8 pairs |
| 0xB710 | 8 | `key_pairs` | port high byte and bit mask for left, right, down and up. Start: O, P, A, Q |
| 0xB718 | 2 | `key_fire` | the same pair for fire. Start: SPACE |
| 0xB71A | 2 | `key_control` | for the second button. Start: C |
| 0xB71C | 2 | `key_faster` | Start: Z |
| 0xB71E | 2 | `key_slower` | Start: X |
| 0xB720 | 2 | `key_stop` | Start: S |
| 0xB722 | 1 | `sort_count` | nodes in the sort tree of the view, 24 at most |
| 0xB723 | 1 | `camera_flags` | the camera is the first 14 bytes of a record. Bit 3: pitch and roll are used |
| 0xB724 | 3 | `camera_x` | signed, world units |
| 0xB727 | 2 | `camera_height` | signed. From a carrier 120 more than the record |
| 0xB729 | 3 | `camera_y` | signed |
| 0xB72C | 1 | `camera_pitch` | signed, positive is nose down. The stick changes it |
| 0xB72D | 2 | `camera_heading` | 65536 to a circle |
| 0xB72F | 1 | `camera_turn` | signed roll, which is also the rate of turn. The stick changes it |
| 0xB730 | 1 | `camera_type` | type of the object that the camera is on |
| 0xB731 | 1 | `click_x` | pointer at the last click |
| 0xB732 | 1 | `click_y` |  |
| 0xB733 | 1 | `pointer_x` | 8 to 247 |
| 0xB734 | 1 | `pointer_y` | 8 to 175 |
| 0xB735 | 2 | `near_plane` | 96, never changed |
| 0xB737 | 1 | `shot_power` | damage of the next laser bolt |
| 0xB738 | 1 | `pod_number` | kind of the next pod: 1 F, 2 D, 3 R |
| 0xB739 | 2 | `range_limit` | limit for the range test |
| 0xB73B | 8 | `save_name` | name for the disk directory, filled with 0 |
| 0xB743 | 1 | `stick_x` | signed speed of the pointer or the stick in this tick |
| 0xB744 | 1 | `stick_y` | the same, positive is down |
| 0xB745 | 1 | `drag_x` | pointer when CONTROL was pressed on a map |
| 0xB746 | 1 | `drag_y` |  |
| 0xB747 | 1 | `box_angle` | angle of the wire model that is drawn |
| 0xB748 | 1 | `device` | 0 Sinclair joystick, 1 cursor keys, 2 Kempston mouse, 3 Kempston joystick, 4 defined keys |
| 0xB749 | 1 | `stick_last` | directions of the last tick |
| 0xB74A | 1 | `stick_x_wait` | ticks to the next step of the speed, 4 to 1 |
| 0xB74B | 1 | `stick_y_wait` |  |
| 0xB74C | 1 | `model_pitch` | of the object that is drawn |
| 0xB74D | 2 | `model_heading` |  |
| 0xB74F | 1 | `model_roll` |  |
| 0xB750 | 1 | `last_icon` | number of the last icon. Nothing reads it |
| 0xB751 | 1 | `fire_state` | bit 0 a click waits, bit 2 the button repeats |
| 0xB752 | 1 | `control_state` | bit 0 the button is down, bit 1 a click with CONTROL on a map waits |
| 0xB753 | 1 | `view` | 0 system, 1 carrier, 2 turret, 3 Walrus, 4 Manta. 255 between the title and the first page |
| 0xB754 | 1 | `sub_page` | 0 to 4 |
| 0xB755 | 1 | `page` | 5 * view + sub_page. 255 on the title |
| 0xB756 | 1 | `picture_wanted` | 1: the next tick copies the window to the display and clears this |
| 0xB757 | 1 | `view_ready` | 0: no 3D picture in this pass |
| 0xB758 | 1 | `control_hides` | CONTROL shows and hides the pointer |
| 0xB759 | 2 | `map_dx` | map drawing: an island from the middle, pixels |
| 0xB75B | 2 | `map_dy` |  |
| 0xB75D | 2 | `edge_table` | address in the wire model that is drawn |
| 0xB75F | 2 | `pointer_address` | display address of the pointer |
| 0xB761 | 1 | `mouse_last_x` | counter of the last tick, doubled |
| 0xB762 | 1 | `mouse_last_y` | counter of the last tick, complemented |
| 0xB763 | 1 | not used | set to 0 on page 3, never read |
| 0xB764 | 1 | `disk_step` | page 3: 0 asks, 1 waits for a key, 2 done |
| 0xB7C5 | 1 | `laser_flash` | 2 after a laser shot, then 3, then 0 |
| 0xB7C6 | 1 | `end_count` | passes left of the end display, from 30 |
| 0xB7C7 | 1 | `sub_page_system` | last sub-page of view 0, set to 2 each time that the view opens |

## Vehicles in the ship, stores, orders (from here on a new game sets it, and a saved game holds it)

| Address | Bytes | Name | Meaning |
|---|---|---|---|
| 0xB800 | 12 | `walrus_loads` | 4 bytes for each Walrus: three places (load number, 255 empty), mass in 10 kg |
| 0xB80C | 12 | `manta_loads` | 4 bytes for each Manta. Load number 0 to 3 |
| 0xB818 | 19 | `stockpile` | stock of each item on the stockpile island, 0 to 99 |
| 0xB82B | 19 | `production` | wanted number of each item, 0 to 99 |
| 0xB83E | 19 | `priority` | 2 high, 1 medium, 0 low, for each item |
| 0xB851 | 19 | `in_production` | made and not yet at the stockpile |
| 0xB864 | 2 | `production_at` | pointer into production for the search in turn |
| 0xB866 | 2 | `priority_at` | pointer into priority |
| 0xB868 | 2 | `in_production_at` | pointer into in_production |
| 0xB86A | 2 | `stockpile_at_item` | pointer into stockpile |
| 0xB86C | 7 | `order_carrier` | 0 none, 1 hold, 2 go to the point; then x and y, 3 bytes each |
| 0xB873 | 21 | `order_walrus` | 7 bytes for each Walrus. 0 follow the carrier, 1 hold, 2 go to the point |
| 0xB888 | 21 | `order_manta` | 7 bytes for each Manta |
| 0xB89D | 7 | `destination_carrier` | the mark on the map: 0 none, 1 set; then x and y. 49 bytes after the order |
| 0xB8A4 | 21 | `destination_walrus` | 7 bytes for each Walrus |
| 0xB8B9 | 21 | `destination_manta` | 7 bytes for each Manta |
| 0xB8CE | 2 | `repair_at` | pointer into systems |
| 0xB8D0 | 2 | `repair_rate_at` | pointer into repair_rates |
| 0xB8D2 | 3 | `walrus_fuel_load` | fuel of each Walrus in the ship, 0 to 32 |
| 0xB8D5 | 3 | `manta_fuel_load` | fuel of each Manta in the ship, 0 to 32 |
| 0xB8D8 | 4 | `last_sub_page` | of the views 1 to 4 |
| 0xB8DC | 1 | `stores_list` | 0 on board, 1 stockpile, 2 priority, 3 production, 4 transfer |
| 0xB8DD | 6 | `manta_height_order` | a word for each Manta. Start: 1000, 1250, 1500 |
| 0xB8E3 | 3 | `manta_speed_order` | for the autopilot. Start: 100 |
| 0xB8E6 | 3 | `walrus_speed_order` | for the autopilot. Start: 20 |
| 0xB8E9 | 1 | `production_island` | last island of the production step |
| 0xB8EA | 1 | `building` | 1: an island of the player took a building step, so nothing is produced |
| 0xB8EB | 1 | `dispatch_island` | last island that a drone was looked for |
| 0xB8EC | 1 | not used |  |
| 0xB8ED | 1 | `supply_drone` | last supply drone that moved, 0 to 15 |
| 0xB8EE | 1 | `production_item_at` | item of the search in turn, 0 to 18 |
| 0xB8EF | 1 | `carrier_speed_order` | for the autopilot. Start: 40 |
| 0xB8F0 | 1 | `laser_heat` | 0 to 32 |
| 0xB8F1 | 1 | `bank` | bank at 0xC000 |
| 0xB8F2 | 6 | `random` | three words. Start: 0x5A4A, 0x0248, 0xB753 |
| 0xB8F9 | 2 | `live` | address of the record that the player sees from and steers |
| 0xB8FB | 1 | `turret_turn` | rate of turn of the turret, signed, -27 to 27 |
| 0xB8FC | 1 | `click_colour` | colour of the cell that was clicked |
| 0xB8FD | 2 | not used |  |
| 0xB8FF | 1 | `magnification` | 0 to 3: 1, 2, 4 or 8 times |
| 0xB900 | 1 | `radar_range` | 1: 256 units to a pixel, 0: 512 |
| 0xB901 | 1 | `dock_door` | low 4 bits: how far the doors are closed. Bit 7: they open |
| 0xB902 | 1 | `island_in_view` | 1 when the plate of the island passes its cull |
| 0xB903 | 1 | not used | written by the zoom icons, never read |
| 0xB904 | 1 | `launch_follow` | 1: the camera follows a launched vehicle |
| 0xB905 | 1 | `launch_angle` | direction of the launch camera from the bow |
| 0xB906 | 1 | `island_under_cross` | island in the picture of the map at zoom 5 to 7. 255 none |
| 0xB907 | 1 | `map_island` | island that the map draws now |
| 0xB908 | 1 | `near_island` | number of the nearest island: that of the records 0, 2 and 3 |
| 0xB909 | 2 | `map_cell` | column and row of island_under_cross |
| 0xB90B | 1 | `gauges` | a bit for each gauge: 0 speed, 1 fuel, 2 laser heat, 3 island distance, 4 height, 5 ordered height, 6 ordered speed |
| 0xB90C | 1 | `fire_ticks` | ticks since the press or the last repeat |
| 0xB90D | 1 | `weight_limit` | 200 or 75. Never read: the fitting has its own limits |
| 0xB90E | 2 | `load_at` | address of the loads of the vehicle on the fitting page |
| 0xB910 | 1 | not used |  |
| 0xB911 | 2 | `message` | address of the text on the status line |
| 0xB913 | 1 | `message_time` | passes left. 0: the score is shown |
| 0xB914 | 16 | `score_text` | label, 8 digits, 0 |
| 0xB924 | 5 | `score_high_digits` |  |
| 0xB929 | 1 | `score_changed` | bit 0 |
| 0xB92A | 1 | `score_high_changed` | bit 0 |
| 0xB92B | 2 | `score_high` | score / 10000 |
| 0xB92D | 2 | `score_low` | score modulo 10000 |
| 0xB92F | 1 | `readout_step` | 15 to 0, one step a pass: 0 bearing, 10 y, 5 x |
| 0xB930 | 2 | `pitch_sine_cosine` | of the object that moves |
| 0xB932 | 2 | `heading_sine_cosine` |  |
| 0xB936 | 1 | `clicks_off` | 1: no clicks, and the pointer stands |
| 0xB937 | 1 | `define_step` | 0 options, 1 question, 2 reads the keys |
| 0xB938 | 1 | `damage_flash` | goes up by 2 a pass. Bit 0: the repair systems are chosen |
| 0xB939 | 1 | `damage_system` | 0 to 7, 255 none |
| 0xB93A | 1 | `repair_list` | 0 drawing, 1 repair rates |
| 0xB93B | 1 | `ticks_in_pass` | each pass clears it |
| 0xB93C | 1 | `ticks` | free counter. Bit 4 blinks the text cursor |
| 0xB93D | 1 | `drone_pattern` | 0 to 3 |
| 0xB93E | 1 | `surrendered` | 1 after S on page 2 |
| 0xB93F | 2 | `click_list` | address of the click list of the page |
| 0xB941 | 1 | `map_island_size` | size of an island on the map, pixels |
| 0xB942 | 1 | `map_step` | 2^(7 - zoom) |
| 0xB943 | 1 | `unit_index` | number of a vehicle less 1, for the shared routines |
| 0xB944 | 1 | `map_zoom` | 0 to 7, copy of the map in use |
| 0xB945 | 2 | `map_x` | middle of the map. The map page shifts it to pixels |
| 0xB947 | 2 | `map_y` |  |
| 0xB949 | 1 | `sound_on` | 1 on |
| 0xB94A | 2 | `rotate_sine` | 16384 = 1 |
| 0xB94C | 2 | `rotate_cosine` |  |
| 0xB94E | 1 | `box_radius` | of the wire model that is drawn |
| 0xB94F | 1 | `box_length` |  |
| 0xB950 | 1 | `key_state` | bit 0 a key event, bit 1 a key is down |
| 0xB951 | 1 | `last_key` | code of the last key, never cleared in a game |
| 0xB952 | 2 | `last_key_place` | port high byte, bit mask |
| 0xB954 | 1 | `name_step` | pages 0 and 1: 0 types the name, 1 checks it, 2 waits for a key, 3 disk, 4 done |
| 0xB955 | 1 | `repeat_key` |  |
| 0xB956 | 1 | `repeat_wait` | ticks, 25 and then 15 |
| 0xB959 | 1 | `angles_written` | 1: the camera angles are in the record for this pass |
| 0xB95A | 2 | `near_island_at` | address of the record of the nearest island. It changes before near_island does, while the carrier is far |
| 0xB95C | 2 | `nearest_at` | address of the island that the last search found |
| 0xB95E | 3 | `island_x` | place of the nearest island |
| 0xB963 | 3 | `island_y` |  |
| 0xB966 | 1 | `radar_used` | the radar picture has something in it |
| 0xB967 | 4 | `drone_places` | pattern on the page: across and along for drone 1 and 2, signed |
| 0xB96B | 4 | not used | addresses of the drone records, never read |
| 0xB96F | 1 | `camera_low` | 1: the camera was below 96 when a carrier was last placed |
| 0xB970 | 1 | `production_item` | chosen item of the production list, 0 to 18 |
| 0xB971 | 1 | `island_distance` | 0 to 31 |
| 0xB972 | 2 | `drone_state` | drone 1 and 2: 0 aboard, 1 out, 2 coming back |
| 0xB974 | 1 | `drone_launch` | 1: the carrier makes the record of a drone |
| 0xB975 | 4 | `drone_position` | across and along now, drone 1 and 2 |
| 0xB979 | 4 | `drone_order` | the programmed places |
| 0xB97D | 1 | `drones_out` |  |
| 0xB97E | 1 | `walrus_noise` | bit n - 1: Walrus n is near the limit of its range |
| 0xB97F | 1 | `manta_noise` | the same for the Mantas |
| 0xB980 | 12 | `return_point` | copy of the first bytes of the carrier's record, moved to where a vehicle steers |
| 0xB98C | 1 | `mark_near` | bit 7: points before near_plane are marked |
| 0xB98D | 1 | `supply_timer` | 3 to 1 passes to the next step of a supply drone |
| 0xB98E | 1 | `time_lapse` | extra steps of the objects, 25 from the clock icon |
| 0xB98F | 1 | `fuel_warned` | bit 0 |
| 0xB990 | 1 | `game_over` | 1: the last message stays and the end display starts |
| 0xB991 | 2 | not used |  |
| 0xB993 | 3 | `walrus_strength` | percent of each Walrus in the ship |
| 0xB996 | 3 | `manta_strength` |  |

## Enemy carrier, missiles, sound

| Address | Bytes | Name | Meaning |
|---|---|---|---|
| 0xB999 | 1 | `enemy_island` | island where the enemy carrier is or was last |
| 0xB99A | 6 | `enemy_goal_place` | x and y of enemy_goal, 3 bytes each |
| 0xB9A0 | 6 | `enemy_start_place` | x and y of enemy_island |
| 0xB9A6 | 1 | `enemy_visits` | islands since it last turned round |
| 0xB9A7 | 1 | `enemy_goal` | island that it goes to |
| 0xB9A8 | 6 | `enemy_candidates` | three pairs: flags of the island, its number. 255 none |
| 0xB9AE | 4 | `enemy_islands` | its islands of kind 0, 1, 2 and 3 |
| 0xB9B2 | 1 | `enemy_material_count` | units of 5 passes to the next delivery of material |
| 0xB9B3 | 1 | `enemy_material_island` | where the next search starts |
| 0xB9B4 | 1 | `enemy_material_wait` | 5 to 1 passes |
| 0xB9B5 | 1 | `fighter_wait` | passes to the next fighter |
| 0xB9B6 | 1 | `fighters` | fighters in the air, 3 at most |
| 0xB9B7 | 1 | `followed_unit` | vehicle of the launch camera, bit 7 for a Manta |
| 0xB9B8 | 1 | `follow_passes` | from 65 to 0 |
| 0xB9B9 | 1 | `missile_lock` | passes left of a lock, from 12. 255: the player steers a missile |
| 0xB9BA | 1 | `lock_page` | page of the lock |
| 0xB9BB | 2 | `sight_x` | middle of the sight in the window |
| 0xB9BD | 2 | `sight_y` | positive is down |
| 0xB9BF | 2 | `target` | address of the object in the sight |
| 0xB9C1 | 1 | `target_type` |  |
| 0xB9C2 | 8 | `aim_height` | words for the types 3 to 6: 80, 80, 150, 50 |
| 0xB9CA | 2 | `guided_missile` | address of the missile that the player steers |
| 0xB9D4 | 3 | `walrus_shots` | laser shots of each Walrus, 40 from the dock |
| 0xB9D7 | 10 | `name_text` | name on the disk pages, cursor, 0 |
| 0xB9E1 | 2 | `name_cursor` | address of the cursor |
| 0xB9E3 | 1 | `noise_picture` | not 0: the view of a destroyed vehicle |
| 0xB9E4 | 14 | `sound_registers` | registers 0 to 13 for the next tick |
| 0xB9F2 | 1 | `sound_click` | ticks left. The same for the nine below |
| 0xB9F3 | 1 | `sound_hit` |  |
| 0xB9F4 | 1 | `sound_explosion` |  |
| 0xB9F5 | 1 | `sound_lock` |  |
| 0xB9F6 | 1 | `sound_missile` |  |
| 0xB9F7 | 1 | `sound_noise_level` | loudest user of the noise in this tick, not a time |
| 0xB9F8 | 1 | `sound_stopped` | not 0: the sound routine does nothing |
| 0xB9F9 | 1 | `sound_falling` |  |
| 0xB9FA | 1 | `sound_thud` |  |
| 0xB9FB | 1 | `sound_scrape` |  |
| 0xB9FC | 1 | `sound_laser` |  |
| 0xB9FD | 1 | `sound_alarm` |  |
| 0xB9FE | 2 | `last_heading` | heading of the pass before, for the sea |

## Islands, supply, carrier

| Address | Bytes | Name | Meaning |
|---|---|---|---|
| 0xBA00 | 128 | `works` | 4 bytes for each island, see [islands](islands.md) |
| 0xBA80 | 64 | `supply_drones` | 16 records of 4 bytes |
| 0xBB00 | 8 | `systems` | percent: superstructure, radar, turret, laser cannon, surface missiles, lift, engine, repair systems |
| 0xBB08 | 8 | `repair_rates` | 2 high, 1 medium, 0 low, in the same order |
| 0xBB10 | 32 | `event_timers` | bits 0 to 6 from 120 to 0, bit 7 is a mark of the messages page |
| 0xBB30 | 1 | `hammerheads` | surface missiles |
| 0xBB31 | 1 | `drones_in_stores` |  |
| 0xBB32 | 1 | `manta_spares` |  |
| 0xBB33 | 1 | `walrus_spares` |  |
| 0xBB34 | 1 | `walrus_fuel` | high byte of the stock, the low byte is 3 further |
| 0xBB35 | 1 | `manta_fuel` |  |
| 0xBB36 | 1 | `carrier_fuel` |  |
| 0xBB37 | 3 | `fuel_low` | low bytes of the three |
| 0xBB3A | 1 | `name_length` | 0 to 8 |
| 0xBB3B | 2 | `stockpile_at` | address of the record of the stockpile island |
| 0xBB3D | 1 | `stockpile_island` | number |
| 0xBB3E | 14 | `depths` | depth of the sort place of the types 1 to 6, and of the enemy carrier |
| 0xBB4C | 1 | `vehicle_live` | 1: live is an object that can be steered |
| 0xBB4D | 1 | `map_walrus` | unit of page 16, 1 to 3 |
| 0xBB4E | 1 | `map_manta` | unit of page 21 |
| 0xBB4F | 2 | `laser_heading` | direction of the turret from the bow |
| 0xBB51 | 1 | `launch_manta` | unit of page 23 |
| 0xBB52 | 1 | `launch_walrus` | unit of page 18 |
| 0xBB53 | 1 | `drone` | 1 or 2 |
| 0xBB54 | 5 | `map_carrier` | zoom, middle x and y as words |
| 0xBB59 | 2 | `map_in_use` | address of the map place in use |
| 0xBB5B | 1 | `fit_manta_item` | 0 to 3 |
| 0xBB5C | 1 | `fit_walrus_item` | 0 to 7 |
| 0xBB5D | 1 | `resource_map` | 0 strategy, 1 resource |
| 0xBB5E | 5 | `map_place_walrus` | as map_carrier |
| 0xBB63 | 5 | `map_place_manta` |  |
| 0xBB68 | 1 | `vehicles_in_use` | channels, 4 at most |
| 0xBB69 | 6 | `walrus_records` | addresses |
| 0xBB6F | 1 | `view_walrus` | unit of page 15 |
| 0xBB70 | 6 | `manta_records` | addresses |
| 0xBB76 | 1 | `view_manta` | unit of page 20 |
| 0xBB77 | 3 | `walrus_states` | 0 in the dock, launching or docking, 1 repair, 2 out, 3 destroyed, 4 in fitting |
| 0xBB7A | 3 | `manta_states` | the same, 0 is on the deck |
| 0xBB7D | 24 | `load_stock` | 12 pairs: stock, mass in 10 kg |
| 0xBB95 | 1 | `fit_walrus` | unit of page 17 |
| 0xBB96 | 1 | `fit_manta` | unit of page 22 |
| 0xBB97 | 2 | `enemy_make_wait` | 1000, never counts down |
| 0xBB99 | 1 | `enemy_missiles` | 10 |
| 0xBB9A | 1 | `enemy_mantas` | 6 |
| 0xBB9B | 1 | `enemy_launch_wait` | passes to its next shot or launch |
| 0xBB9C | 1 | `enemy_mantas_out` | 3 at most |
| 0xBB9D | 1 | `enemy_heal_wait` | 10 to 1 |
| 0xBB9E | 8 | `disk_mark` | start of the directory of a disk for saved games |
| 0xBBA6 | 1 | `enemy_deck_shut` | 1: its Mantas do not land now |
| 0xBBB7 | 7 | `enemy_near_place` | a spare byte, then x and y of the nearest island |
| 0xBBBE | 1 | `enemy_retreat_step` |  |
| 0xBBBF | 1 | `enemy_near_island` | nearest island when that step began |
| 0xBC00 | 256 | `islands` | 32 records of 8 bytes |
| 0xBD00 | 768 | `objects` | 24 records of 32 bytes |

## State in other places

A new game does not reset these, and a saved game does not hold them. They shift some events by some passes and do no more.

| Address | Bytes | Meaning |
|---|---|---|
| 2:A331 | 2 | what the camera added to the heading of the carrier, taken off again when the angles go back |
| 2:A6AC | 1 | 16: text for the lower third goes to the buffer at 0x6000. Otherwise 0 |
| 2:A770 | 1 | not 0: the pointer covers two bytes in each row |
| 2:A771 | 1 | bit 0: the pointer is on the display |
| 2:A980 | 1 | ticks to the next count of the event timers, 49 to 1 |
| 2:89E6 | 1 | turns of the title model to the next tune, from 4 |
| 0:C20B | 1 | range byte of the island |
| 0:E2E8 | 1 | sea: passes to the next change of the phase. In the file 4 |
| 0:E3C7 | 1 | sea: phase, 0 to 3. In the file 2. Copies at 0:E425, 0:E450 and 0:E4AA |
| 0:E4E9 | 1 | sea: byte with the dots. In the file 0x11 |
| 3:C4F8 | 1 | passes to the next building step, 15 to 1 |
| 3:D9CE | 1 | passes to the next repair of the carrier, 50 to 1. In the file 10 |
| 6:C834 | 1 | number of the object in the step |
| 6:CAFB | 1 | steps to the next use of the carrier's fuel, from 5 |
| 6:D5C1 | 6 | landing point on the runway, x and y |
| 6:D7DC | 1 | counts the damage on a broken runway |
| 6:FBEE | 1 | pieces of debris of a carrier, 12. It never changes |
| 7:CB2E | 1 | steps to the next repair of the vehicles, 20 to 1. In the file 1 |
| 4:C084, 4:D0BC | 1, 4 | the tune: calls to the next tick, and to the end |

## Work area of the 3D view

These are in bank 5 and hold nothing from one pass to the next.

| Address | Bytes | Meaning |
|---|---|---|
| 0x7800 | 252 | 42 points of x, y and z as words, or projected points of x and y |
| 0x78CC | 48 | eight corners of a hull. From 0x78E4 on also the four corners of the plate |
| 0x7900 | 144 | sort tree: 24 nodes of key, two links, address of the record |
| 0x7996 | 30 | up, A, B, -A and -B of the island |
| 0x79B4 | 6 | place of the island from the camera |
| 0x79BA | 1 | pattern of the fill |
| 0x79BC | 1 | count of points |
| 0x79BF | 6 | place of the object from the camera |
| 0x79C5 | 6 | sine and cosine bytes of -pitch, -heading and -roll of the camera |
| 0x79CD | 2 | the same for the docking code |
| 0x79CF | 4 | the same for the pitch of the object, and for its heading less that of the camera |
| 0x79D3 | 12 | sine and cosine words of -pitch, -heading and -roll of the camera |
