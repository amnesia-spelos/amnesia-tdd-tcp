# Level Editor Flip Plane manual verification

Issue: https://github.com/amnesia-spelos/amnesia-tdd-tcp/issues/134

Status: pending user verification. Build success does not establish runtime acceptance.

## Disposable fixture

Use `C:/dev/spelos_christmas_heist/LevelEditor.exe`. Create a disposable map (keep production maps backed up). Use a valid asymmetric material such as directional boards or tiles with a recognizable mark; record its path. Create separated plane primitives on the XY, XZ and YZ construction grids. Name them `flip_xy`, `flip_xz`, and `flip_yz`. Use non-square extents, e.g. 2 by 3. Duplicate each for local mapping and Align to World mapping. Use non-default tiling, offsets, texture angle, collision and shadow settings; record these values before each check.

Include an axis-aligned plane and a tilted plane with Position `1.125, 2.25, -3.375`, Rotation `23, 41, 17` degrees, and positive unequal in-plane Scale `2, 3`. Include rotations near and exactly at Y=90 degrees and Y=-90 degrees with nonzero X/Z angles. Place reference objects at the four corners, or keep an untouched duplicate temporarily visible for footprint comparisons. Move the camera to both sides to check which side is visible. Enable grid snapping at 1 and angle snapping at 15 degrees.

Save a baseline copy before flipping. Saved XML Rotation is in radians; compare geometry rather than Euler spelling. Normal-axis scale can canonicalize to 1 after reopening because of the existing plane map format; compare the two occupied dimensions and footprint.

## Checks

Record pass/fail and observations for every row, repeating the geometry rows for each local normal axis, axis-aligned/vertical/tilted orientation, and both mapping modes.

| Action | Expected |
| --- | --- |
| Select exactly one standalone valid plane, open Edit | Flip Plane is enabled and displays Ctrl+Shift+F. |
| Choose Edit > Flip Plane | The same four world-space corners remain occupied; visible side reverses. No offset or snapping. The same object stays selected, with handles at its new corner origin. |
| Inspect dimensions and properties | Scale, name, material, tiling, offsets, texture angle, alignment, collision, shadows, and other unrelated values remain unchanged. Position and Rotation may change. |
| Inspect asymmetric local texture | Mapping turns with the physical surface, consistently using the first local in-plane axis as its turning direction. No UV compensation is applied. |
| Inspect world-aligned texture | The same world points retain their mapped texture coordinates. Settings remain unchanged. |
| Undo once, then Redo once | Both position and rotation restore together in one step; handles and visible side follow. |
| Flip twice | Original footprint and facing return within floating-point tolerance. Equivalent Euler values are acceptable. |
| Repeat using Ctrl+Shift+F | Same result and one-step history as the menu command. F still focuses selection; Ctrl+F still opens search. |
| Focus a text field, then a numeric field, and press Ctrl+Shift+F | No flip and no new undo entry. Check immediately after focusing as well as after waiting a frame. |
| Open a modal dialog (e.g. Save As or confirmation); press Ctrl+Shift+F | No flip and no new undo entry. Cancel the dialog to inspect the plane. |
| Clear selection; select a static object/entity; select two planes; select a mixed set | Flip is disabled, shortcut does nothing, no undo entry. |
| Select a compound containing a plane, then explicitly select its plane member through object search/filter if supported | Both compound and member are ineligible; no flip/history. |
| Set a plane's in-plane scale to zero | Flip is disabled; shortcut does nothing. Restore scale using Undo. If the editor refuses zero, record that and use the XML fixture below. |
| Make a known ordinary edit, then attempt an ineligible flip and Undo | Undo reverses the ordinary edit, proving the rejected flip added no entry. |
| Flip A, select B without changing either object, then Undo and Redo the flip (undo intervening selection actions first if recorded) | History affects A using its recorded transforms; B is untouched and selection handles remain correct. |
| Save after flipping; close/reopen the map | Footprint, reversed facing, occupied dimensions, material and local/world texture behavior survive. Repeat Undo/Redo before saving too. |

For a malformed-data case, close the disposable map and copy its XML. Change one plane's StartCorner to `1 0 0` with a positive nonzero normal coordinate in EndCorner, leaving all three endpoint differences positive (a nonplanar primitive), or make one occupied dimension zero. Reopen only this disposable copy. If the editor can load/select it, Flip must be disabled and must not add history. If the existing loader rejects it first, record that rejection; do not repair legacy data to complete this check.

Existing mesh shading normals can be imperfect for some local orientations. Assess geometric winding/visible side separately and record any shading limitation; this feature does not change normal generation.

## Result record

- Build/commit tested:
- Map path and material path:
- Fixture names/IDs and transform/property values:
- Each checklist row: pending
- Saved XML comparisons / screenshots:
- User and date:
