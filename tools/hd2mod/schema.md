# The schema

`hd2mod schema` prints, as JSON, what the tables in `data/tables` can have: every key with its type and limits. It is for programs that edit
tables, such as the [mod editor](https://github.com/RellHaiser/OpenHD2_ModEditor). It needs no game, and has no values of the original game.

It is made from the same lists that the game checks the files with, so a new value in such a list is in the schema too. `test_hd2mod_schema` writes what
the schema allows, and what it does not, into a mod, and compares that with what `hd2mod check` says.

**Not every table is in it yet.** It has `items`, `materials` and the 13 tables with a `ForEach` (`src/game/table_fields.h`): `ai`, `films`,
`formations`, `multiplayer`, `music`, `options`, `planes`, `shots`, `soldiers`, `squad`, `supplies`, `text_styles` and `vehicles`. The others are
listed in `MISSING` in the test.

**It does not say everything.** Rules between two values, such as that a new item needs a `record`, are not in it. `hd2mod check` has the last word.

## The whole

| Key | |
|---|---|
| `interface` | 1. It goes up when a program that knows the last one could not read this one. New keys alone do not change it |
| `openhd2` | `version`: the version of OpenHD2 it is from |
| `kinds` | What has numbers, and can have names like `"my_mod:rifle"`: `item`, `sound`, `effect`, `car_effect`, `material` |
| `tables` | The tables by their names, without `.toml` |

A kind has its `table`, the `section` there (none: every section), the key `new_by` that a new entry must have, the largest number `max`, and
`first_named`, the first number that names get.

## A table

| Key | |
|---|---|
| `original` | The original's files that `hd2mod convert` makes this table of |
| `entries` | The sections whose entries have numbers or names: the `path`, then `names` or the largest number `max`. `ref`: these are the numbers of a kind. `new_by`: there can be new ones, with this key |
| `nodes` | The keys, by the tables that have them |

A node has the `paths` of all tables with the same `fields`; `*` in a path is any entry. Several nodes can have the same path. With `when`, its keys
are only for entries whose key there is the value, or has it in its list: `{"components": "firearm"}`.

## A field

| Key | |
|---|---|
| `key` | |
| `type` | `flag`, `whole` (32 bits), `number`, `text`, `name` (one of `names`), `color` (`0xAARRGGBB`), or `item_text`: a text's number, a name, or a table of names by language |
| `use` | `rule`: the players of a network game need the same value. `look`: they do not |
| `names`, `numbers` | The names. A `whole` with names takes a number or a name; `numbers` has what each name stands for |
| `min`, `max` | The limits, which are allowed themselves. None: any number |
| `min_length`, `max_length`, `plain` | Of a text. `plain`: only the characters from space to `~` |
| `list` | It is a list of such values, `min` to `max` of them (no `max`: any number). `single`: one value without a list is right too. `order`: `not_falling`, `rising`, or `distinct` (none twice) |
| `ref` | It is the number or the name of a kind; a list has them in each place. The game also takes the numbers that stand for none |
| `original` | Where the original's record has it: the `offset` in the node's part, and `as` what (`int32`, `float32`, `bool32`, `text8`, `text20`, `text32`). Without it, the value is OpenHD2's own and an original file cannot hold it |
| `default` | What a new entry has, for those with `original` |

The node's own `original` says which part the offsets are from: `record` is the whole record, `component` the item's component of that `number`,
with its `size`, and `type` what an item has for its type of record.
