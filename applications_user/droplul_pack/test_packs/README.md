# Test packs for the sound-theme note cap

Two minimal theme packs (only `theme.txt` and `sounds.txt`) to exercise the
`SOUND_THEME_NOTES_MAX = 48` clamp on a real device or in QEMU. They are NOT in
the shipped SD zip, so they never show up in Settings -> Theme for users.

| Folder | Display name | Notes per key | Expected |
|---|---|---|---|
| `zz_clamp48` | Clamp48 | 48 | exactly at the cap: the whole melody plays |
| `zz_clamp60` | Clamp60 | 60 | clamped: the first 48 notes play, the high 3000 Hz tail (notes 49-60) is never heard |

Use: copy both folders to `/ext/dolphin_themes/`, pick the pack in Settings ->
Theme, then use Sounds -> preview / boot preview. Remove the folders afterwards.

The same files are checked on the host by `tests/host/run.sh` (clamp arithmetic
on the real counts) and by `scripts/theme_packs_tool.py check-tests`.
