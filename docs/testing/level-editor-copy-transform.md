# Level Editor transform copying (#133)

Status: live maintainer acceptance pending. Build and automated checks do not prove this UI interaction. Record actual results on #133 before closing it.

## Build and launch

Run `scripts/build-windows-level-editor.ps1`. Use the resulting `artifacts/Release/LevelEditor.exe` with an Amnesia installation's assets, DLLs, and working directory. Close or preserve any already-running editor deliberately; an older running process will not contain this change. Save any existing map before testing. Use a disposable map.

## Fixture

Create a map named `copy-transform-133.map` containing one entity, static object, area, particle system, sound, box light, point light, spot light, and a compound of two separated static objects. Use available installed assets and record their Asset Paths on the issue. Put the objects apart initially so every target can be picked unambiguously.

Give one ordinary destination position `(1.125, 2.25, 3.375)`, rotation in degrees `(10, 20, 30)`, and nonuniform scale `(1, 2, 3)`. Give an ordinary target position `(-4.125, 5.25, 6.375)` and rotation `(15, -25, 45)`. Record their names and IDs. Enable grid snapping at 1 and angle snapping at 15 degrees. Use saved map XML to compare stored WorldPos and Rotation values when display rounding hides precision. For the precision check, also load a target with WorldPos `-4.123456 5.234567 6.345678` and Rotation `0.123456 -0.234567 0.345678` in the disposable map XML (radians), keeping a backup before editing it outside the editor.

## Acceptance checklist

For each row, record pass/fail, object pair, and observed values. Undo between cases where needed.

| Action | Expected |
| --- | --- |
| Select an entity; inspect Position and Rotation | Crosshair controls and nearby Both button are legible, with explanatory tooltips; numeric fields remain usable. |
| Click Position crosshair; hover another object | Instruction names position; eligible candidate is highlighted and its name is visible. Destination remains selected. |
| Left-click target | Destination WorldPos exactly matches target; rotation and scale remain unchanged; picker ends. |
| Repeat with Rotation | Stored rotation matches target exactly; position and scale remain unchanged. |
| Repeat with Both | Position and rotation match; scale remains unchanged; one Undo restores both, and one Redo reapplies both. |
| Repeat entity -> static object, static object -> area, area -> particle, particle -> entity | Each relevant exposed transform works across types. |
| Copy with snapping enabled and the precision target loaded | Stored copied values match target XML, without snapping or three-decimal rounding. Alignment uses origins rather than geometry bounds. |
| Use a sound as destination; use sound or box light as target | Position works; no Rotation/Both controls for position-only destinations; those objects cannot complete Rotation/Both target picking. Point and spot lights support rotation. |
| Copy onto a compound; copy from a compound | Compound origin/rotation is sampled; children retain their relative arrangement when destination moves/rotates. Normal compound picking and explicit type-filter behavior are preserved. |
| Put two eligible targets under the same ray | Nearest eligible candidate is highlighted and sampled. Ineligible foreground candidates are skipped. |
| Hide a target; disable its selection filter | Excluded target is not highlighted or sampled. Restore filters afterward. |
| Activate picker then immediately click without a hover frame | Fresh click position supplies the target, with no stale candidate from earlier interaction. |
| Click empty space; then click destination itself (including with a target behind it) | Nothing changes; picker remains active. |
| Cancel separately using Escape, viewport right-click, and active picker button | Nothing changes; normal selection/transform behavior returns; Escape does not open Exit confirmation. |
| Switch Position -> Rotation -> Both while picking | Operation/instruction changes; destination stays selected; next valid click uses latest operation. |
| Change selection through object search; leave selection mode; open another map | Each route cancels picking; no operation carries into a different selection or map. |
| Copy identical values | Picker ends; no new Undo entry. Test with a known preceding edit so the next Undo reverses that edit. |
| Undo and Redo Position and Rotation separately | Each is one step, restores exact old/new affected values, and leaves unrelated values unchanged. Transform handles track the resulting values. |
| Change the target after a copy, then undo the target edit and copy; redo the copy | Copy redo uses the originally sampled values. Also confirm actions still affect the original destination after selecting another object. |
| Click normally after success and each cancellation route | Normal selection and transform handles work; no stale highlight or pending operation remains. |

## Result record

- Build/commit tested:
- Installation and map path:
- Asset Paths and fixture object names/IDs:
- Each checklist row: pending
- Saved XML comparisons / screenshots:
- Maintainer and date:
