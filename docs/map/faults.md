# Faults that a player can see

These are faults of the original. The rules behind them are on the pages that are linked.

## The game ends or gets lost

- **S ends the game by accident.** The surrender page tests the last key pressed, and nothing clears it. After a start with S, or a stop with the S key, the first click on the system icon ends the game when no other key came between. In the same way Z, the "faster" key, answers the first question on the page that clears a disk. ([start](start.md))
- **The enemy carrier sails off the map for good** after a retreat. ([strategy](strategy.md#states))
- **A Manta under the ground.** The test for the ground has no sign. A dive with a fall larger than its height takes it below 0. It is not destroyed, and it cannot come up again, because every climb then gives a height above 2000 and is refused. ([objects](objects.md#movement))
- **An automatic landing that never ends.** From a start that is too high, such as 400, the Manta reaches height 50 only after its point. Then it circles until the fuel is gone. From 350 or lower it lands. ([objects](objects.md#states-of-a-manta))
- **A parked Manta is destroyed** when the nearest island changes to one with no runway while it rolls to its stand or starts from it. ([objects](objects.md#states-of-a-manta))
- With all free records in use, the object in record 21 disappears, and a shot of the player becomes a thing of that object's type. ([objects](objects.md#the-records))

## Rules that do not do what they should

- **The enemy never gets new missiles or Mantas.** ([strategy](strategy.md#each-step))
- Its retreat works out where the player is and does not use it. ([strategy](strategy.md#states))
- It never builds a first defence island. ([strategy](strategy.md#states))
- When it builds on the island next to the player, the works of another island start. ([strategy](strategy.md#states))
- At island 31, after three visits, it does not turn back but stays. ([strategy](strategy.md#states))
- When it looks for a random target it can miss vehicles that are in range. ([strategy](strategy.md#weapons))
- Its next island is never island 0 when that is second or third in the draw. ([strategy](strategy.md#states))
- Its Mantas start with a speed that depends on the distance to the camera. ([strategy](strategy.md#its-mantas-type-11-0xc786))
- **The autopilot does not correct small errors to the left** when it goes straight. Vehicles and missiles settle on one side. ([objects](objects.md#movement))
- A building step on any island of the player stops all production for 15 steps. ([islands](islands.md#building-0xc410))
- Only eight islands of the player build in one update, and none while an item with high priority is below its number. ([islands](islands.md#building-0xc410))
- A new stockpile island destroys the stock. ([panel](panel.md#42-to-44-54-55-63-to-65-maps-pages-6-16-21))
- A supply drone that must fetch goods can throw away its material. ([islands](islands.md#supply-drones))
- The missiles of turrets have no target, and those of fighters mostly lose it at once. They fly straight on. ([objects](objects.md#turrets-type-15))
- A fighter that lands takes the turn from another object, or sets back the building of the next island. ([objects](objects.md#defence-building-type-4-and-fighters-type-20))
- What hits the enemy carrier can hit one more thing after it is gone. ([objects](objects.md#collisions-0xf4d5))
- A shot from a vehicle that goes backwards starts further ahead. ([objects](objects.md#firing))
- The stick turns one unit further to one side than to the other. ([input](input.md#steering-3d9cf))
- New missiles of a turret can take some 2560 steps. ([objects](objects.md#turrets-type-15))
- The age of a pod starts with what was left in its record. So its first steps near its own vehicle are not always safe. ([objects](objects.md#shots))
- The game ends when the turret is at 0, as well as with the superstructure. ([objects](objects.md#with-a-carrier))
- A drone that touches the command centre of an enemy island from the east takes the island. ([objects](objects.md#with-a-building))
- A press of the laser during its flash uses heat or a shot and fires nothing. ([objects](objects.md#firing))
- A missile can change its target when a new object of the same type takes the record. ([objects](objects.md#the-records))

## Clicks and icons

- **Fitting works outside its page.** With the pointer shown on the pages 15, 18, 20 and 23, a click at the places of the fitting page changes the loads and the fuel of the unit chosen last for fitting. A Manta in flight can get new weapons so. ([pages](pages.md#clicks-in-the-window))
- Repair rates change on the pages 5, 7 and 9 after they were opened once. ([pages](pages.md#clicks-in-the-window))
- A second click on "launch" while the vehicle rolls starts the launch again.
- The lift is tested for the way down and for a replacement, and not for the way up.
- With the resource map on page 6, "clear" does nothing on the maps of the vehicles either, with no message. "Program" for a unit in fitting copies the destination with no message.
- After the stockpile island is lost, "find" on the resource map goes to island 0.
- A Walrus far away can be "in the docking cone". ([panel](panel.md#52-53-launch-and-return-pages-18-23-columns-13-14-rows-17-18-and-20-21))
- A stock can go above 99 when loads come back from a vehicle, and fuel is lost when its stock would pass 25599.
- A weapon icon that is lit cannot be switched off.
- The keys 1 to 3 do nothing while a Walrus gets a speed key, or while a speed key is at its end. ([input](input.md#speed-keys-and-unit-keys-2905f))

## Picture and texts

- **A stray line in a frame.** The test for the first end of a line reads a wrong register. When that point is at depth 96 or less, a line crosses the window to its left side. It happens close to an unfinished building or a resource mast.
- **Wire models fold up at close range**, because their points are not cut in depth.
- A wire model hides nothing: other wire models and the scenery show through.
- The plate of the island is always below everything else, even when it is nearer than a carrier.
- Shapes tremble by a pixel or more, from the small sines and the logarithms.
- **Dashes near a steep horizon.** With a roll of 33 or more a row can have an empty run that starts at a byte limit, and the fill then draws a dash. For a run start at byte k, the byte k is FF, k + 1 does not change, and k + 2 to k + 7 are FE. There is one for each 8 pixels that the horizon moves sideways.
- A vehicle on the deck of the carrier can be drawn in the wrong order with it. ([view](view.md#order-of-drawing))
- With magnification the area of the sight does not grow with the picture. ([view](view.md#the-object-in-the-sight-0xc62c))
- The pointer flickers over the window, once a pass.
- Positions from 10000 on show without their first digit, and the score from 100 million on.
- The score in the box at the end is up to 6 pixels off the middle.
- The events show the time that is left and not their age, and always the last island of their kind.
- The message for a stockpile island that is chosen again has no second word.
- The game itself is slower in a full scene. ([time](time.md#how-long-a-pass-is))
