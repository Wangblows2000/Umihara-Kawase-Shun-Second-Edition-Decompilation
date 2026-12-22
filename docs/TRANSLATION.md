# English version of the Dreamcast port

`make -C dreamcast` builds the English version, `LANGUAGE=ja` the one with the original texts. This page lists every
text of the game, where it is, and what was decided. The Japanese is given in romaji.

How it is made:

- Texts in the program: `dreamcast/en/include/game/menu.h` (windows) and `dreamcast/en/src/menu/menu_texts.c` (message
  boxes, name entry). They are drawn with the font of the game.
- Texts in pictures: `dreamcast/tools/localize.py` makes new versions of the files from your disc. The lettering is in
  `dreamcast/en/art`, drawn by `draw.py` there in the resolution of the output.
- The calligraphy of the title (Umihara Kawase, Shun) is the logo and stays, in the title, the staff roll, the exit
  pictures and on the walls of the stages.

## Terms

Field, Replay, Practice and Record are the words the game itself uses in English. The memory card is the VMU, a block is
a block of a VMU. Buttons are those that work on the Dreamcast: X (or B) = yes, A = no and back.

## Windows

| place | original | English |
| --- | --- | --- |
| title: menu | START, REPLAY, PRACTICE | unchanged |
| replay menu | modoru | BACK |
| | saisei suru | PLAY REPLAY |
| | seebu suru | SAVE REPLAY |
| | namae wo kaeru | RENAME FILE |
| | fairu wo kesu | DELETE FILE |
| menu of the pause | modoru, seebu suru, namae wo kaeru, fairu wo kesu | as above |
| | chuudan suru | QUIT |
| menu of the pause in a replay | modoru, chuudan suru | BACK, QUIT |
| practice menu | modoru | BACK |
| | purei | PLAY |
| | roodo | LOAD |
| | seebu | SAVE |
| | owaru | EXIT |
| list of the files | MEMORY CARD | VMU |
| | aki burokku | FREE |
| | hyouji: fiirudo / burokku | SHOW: FIELD / BLOCKS |
| list of the replays in memory | BUFFER, FLD | unchanged |
| | fairu suu | REPLAYS |
| name entry | NAME; 8 rows with digits, letters, hiragana | NAME; 4 rows with digits, letters, signs |

The first name offered is still FLD and the number of the field. Names with hiragana from the Japanese version can be
shown, played, renamed and deleted. Lower case was not added, because the font of the game has none.

## Message boxes

| when | original | English |
| --- | --- | --- |
| save a replay | (name) wo memorii kaado ni seebu shimasu | (name) SAVE REPLAY TO THE VMU? |
| play a replay | (name) wo saisei shimasu! | (name) PLAY REPLAY? |
| rename | (old) wo (new) ni henkou shimasu | (old) RENAME TO (new)? |
| delete | (name) wo keshimasu! START botan wo oshite kudasai | (name) DELETE FILE? START YES |
| format | foomatto saretemasen, foomatto shimasu ka? | VMU IS NOT FORMATTED. FORMAT IT? |
| quit | chuudan shimasu | REALLY QUIT? |
| load, save the records | roodo shimasu ka?, seebu shimasu ka? | LOAD DATA?, SAVE DATA? |
| answers | (cross) botan de torikeshi, when formatting (cross) de kyanseru | (X) YES (A) NO |
| done | seebu shimashita, roodo shimashita, foomatto shimashita | SAVED. LOADED. FORMATTED. |
| | keshimashita!, namae wo kaemashita! | DELETED. RENAMED. |
| failed | seebu / roodo / foomatto ni shippai shimashita | COULD NOT SAVE. / LOAD. / FORMAT VMU. |
| | kesu koto ga dekimasen deshita, henkou dekimasen deshita | COULD NOT DELETE. / RENAME. |
| replay does not play | saisei ni shippai shimashita | PLAYBACK FAILED. |
| no card | memorii kaado ga sasatte imasen | NO VMU IS INSERTED. |
| card damaged | memorii kaado ga kowarete imasu | THE VMU IS DAMAGED. |
| card full | aki burokku ga tarimasen | NOT ENOUGH FREE BLOCKS. |
| not formatted, when loading | foomatto saretemasen | VMU IS NOT FORMATTED. |
| no system file | fairu ga arimasen | THERE IS NO SAVE DATA. |
| system file damaged | fairu ga kowaretemasu | THE DATA IS DAMAGED. |

The original only names the button that cancels; the English boxes name both. Boxes whose text got longer or shorter
have another width or height, with the frames, colors and the opening of the original.

## Files on the VMU

| file | original title | English title |
| --- | --- | --- |
| replay | Umihara Kawase Shun and the name, full-width Shift-JIS | Umihara Kawase Shun (name) |
| records | Umihara Kawase Shun, shisutemu deeta | Umihara Kawase Shun System Data |

The short titles for the VMU itself were Latin already (UMIHARA and the name, UMIHARA SYSTEM). Both versions read the
files of the other one. The Japanese one knows no signs in names: it shows such a name up to the first sign.

## Pictures

| file, picture | original | English |
| --- | --- | --- |
| U3TITL 5, strip of the title | second edition, copyright | the line "Umihara Kawase Shun" is new, "second edition" redrawn to match |
| REG 0, ranking after the last field | terebi wo miru | Watch TV |
| REG 1, replay menu and ranking | ocha wo nomu | Drink tea |
| REG 2 | yojinoboru | Climb up |
| REG 3 | ruaa wo shita ni setto | Set the lure down |
| REG 4 | aruki | Walk |
| REG 5 | ruaa wo modosu | Reel in the lure |
| EX_A to EX_E 1, exit pictures | (circle) botan de modorimasu | Press (A) to return |
| U3GMOV 0 to 2, game over | owari | The End |
| U3STAFF | staff roll | below |

"Umihara Kawase Shun" in the title is hidden while the menu is open, which needs its place. In the captions some words
moved a little, so that the window of the menu does not cover them.

## Staff roll

The names come first name first. Readings that a source outside the game confirms: Kiyoshi Sakai, Toshinobu Kondo,
Atsuhiro Motoyama, Shinji Tachikawa. All others are the usual reading of the characters; those with a question mark are
**uncertain**.

| original job | English | names |
| --- | --- | --- |
| owari | The End | |
| eguzekutibu purodyuusaa | Executive Producer | Yoshiro Kimura |
| eguzekutibu direkushon | Executive Director | Yoshimasa Takasaki (?) |
| direkushon | Director | Kiyoshi Sakai |
| shisutemu dezain | System Design | the same |
| mein puroguramu | Main Programmer | the same |
| mappu dezain | Map Design | the same |
| kyarakutaa dezain | Character Design | Toshinobu Kondo |
| irasutoreeshon | Illustration | the same |
| kyarakutaa animeeshon dezain | Character Animation Design | the same |
| pakkeeji & manyuaru dezain | Package and Manual Design | the same |
| daiji | Title Calligraphy | the same |
| dotto waaku | Pixel Art | Hideyuki Yamashita, Junko Kawahara |
| ashisutanto puroguramu | Assistant Programmer | Yukiko Fukaya |
| ashisutanto mappu dezain | Assistant Map Design | Keisuke Ito, Yuta Hanazawa, Hiroko Iwatani (? or Iwaya), Yukiko Fukaya, Shinta Takamura, Hideyuki Yamashita |
| sakkyoku | Music Composition | Atsuhiro Motoyama, Shinji Tachikawa |
| saundo waaku | Sound Work | the same |
| kouka on | Sound Effects | Public and Basic Sound Craft |
| imeeji songu purodyuusu | Theme Song Producers | Yubun Kurosawa (? the given name has several readings), Yuji Oki, pas de chat |
| song: Sora no aosa | "The Blue of the Sky" | lyrics Michiru Sanzan (?), music Atsuhiro Motoyama, arranged Atsuhiro Motoyama and Yuji Oki, vocals Manami Komori |
| song: Tokimeki ga me wo samashiteru | "My Heart Is Waking Up" | lyrics Miho Fujiwara, music Atsuhiro Motoyama, arranged Masahito Nakano, vocals Manami Komori |
| imeeji animeeshon seisaku | Animation Production | Studio Zain (? spelling) |
| puresu waaku | Press Relations | Miki Orito, Naoya Iida |
| kyouryoku | Special Thanks | Scubapro Asia, Gyokuroen, Umeda Aerial Photography, Nasu Onsen Sanraku, Hiroshi Kunihara, Akihiro Murayama, Toru Zeku (?), Hisanori Saito and Family |

The titles of the songs are translations made here; no official English titles are known.

## English already, not changed

FIELD, TIME, RECORD (practice), SC, F and the bag (screen of the game), TIME UP, PAUSE, the ranking (1ST, CL, the names
KAWASE, XING, J.POT, MOSS, JUNKO and the entry of the name), the copyright line.

## Left in Japanese on purpose

- The logo, see above, also as a pattern on walls and crates.
- `BGS.BIN` picture 1 has the word doa (door) on a plain square. The picture of the door is loaded over it, so it never
  shows.
- The names in kana stay in the font for files of the Japanese version.
- `XING119.STR` is the logo of XING Entertainment, in Latin letters.
- `TV.STR`, the film in the television after the staff roll, is only 16x64 pixels large. Some of its scenes seem to have
  a title or signs in them, but nothing can be read at that size, so there is nothing to translate.

## Fonts

| lettering | font | licence |
| --- | --- | --- |
| captions of `REG.BIN` | M PLUS 1p Black | SIL Open Font License 1.1 |
| caption of the exit pictures | M PLUS Rounded 1c Medium | SIL Open Font License 1.1 |
| strip of the title | Gelasio Bold | SIL Open Font License 1.1 |
| staff roll | Noto Serif JP, weight 640 | SIL Open Font License 1.1 |
| "The End" | none, strokes in `draw.py` | |
| new signs of the font (# & * + , and the buttons A and X) | none, `glyphs.txt` | |

The repository has the finished lettering as pictures, not the fonts. They are on Google Fonts; `draw.py` needs them
only to change a text.
