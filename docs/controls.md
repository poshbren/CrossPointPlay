# Controls

Open **Settings → Controls** to configure buttons and touch input. The available
options depend on the device.

- **Home button gestures** opens the existing gesture assignments.
- **Power button** contains **Short click** and **Double click**.
- **Front buttons** contains remapping, orientation, Back behavior, and the two
  long-press settings at the bottom.
- **Side buttons** contains the reader layout, orientation, and page-turn long press.
  On Metalio E-Ink4-Plus it also contains **Shortcut Button** (Press, Double Press,
  Long Press), which offers the same actions as Home button gestures. By default,
  Press is Confirm and the other two are Ignore.
- **Taps and gestures** contains **Touch controls while reading**, the swipe options, and **Tap Zones**.

On touch devices with a frontlight, **Edge Swipes for Light** in **Taps and
gestures** lets a vertical slide along the left screen edge set the brightness
and, where the light has a warmth control, along the right edge set the warmth.
Start the slide away from the top and bottom of the screen. The slide works only
while reading and while the light is on, and it never turns the light on or off.
The setting is off by default.

On OnePage, the front buttons are Back, Left, Right, and Confirm from left to
right. The remapping preview follows this order.

**Page turn long press** is shared by Front buttons and Side buttons. Changing it
in either group changes the same setting.

**Double click** offers the same actions as **Short click**, plus **Frontlight**
to toggle the light on devices that have one. It is not offered where the power
button is also Confirm. It defaults to Frontlight on X4 Pro and EEGO A4 and to
Ignore elsewhere. With a double-click action enabled, a single
click waits up to half a second before its action runs. A double click runs only
its assigned action. Set Double click to **Ignore** to remove this wait.
Reader actions such as page turn and footnotes apply while reading. Sleep,
screen refresh, Confirm, and the frontlight retain their usual behavior.

On X4 Pro, set **Home button gestures → Tap → Browse Files** to return from
a reading page to the folder containing the current book. You can also assign
Browse Files to Double Tap or Long Press. These assignments apply while reading;
the default Tap action remains Home. Set Double Tap to Ignore if you want a
single tap to act without waiting for a possible second tap.

## Games on Home

Games has its own Home entry, even when Plugins or OPDS Browser is visible.
On themes with icons, select the pair of dice to open Games.

## Blackjack on the EEGOREAD A4

Open **Games → Blackjack** in portrait mode. Each visit starts with $100 in
play money. Tap **+$5** or **+$10** to build a bet. **Clear** resets the bet.
Tap **Deal** to start a hand with a freshly shuffled deck.

Tap **Hit** to draw or **Stand** to let the dealer play. Aces count as 1 or 11.
The dealer stands on all 17s. Wins pay even money, including blackjack.
A tie returns your bet. **Next Hand** keeps your previous bet up to the
remaining balance. At $0 after settlement, tap **New Game** to restart.
**Back** ends the session.

## Sudoku on the EEGOREAD A4

In portrait orientation, open **Games → Sudoku**. Choose Easy, Medium, or Hard.
Tap an empty cell and then a number. Bold clues stay fixed. Tap **Notes** to
toggle pencil mode, then tap numbers to add or remove candidates. Entering a
digit clears matching notes from its row, column, and box. **Erase** clears
the selected entry or notes. **Undo** restores up to 64 edits, including notes.

Edits save automatically. Reopen Sudoku to resume. **New Game** opens the
difficulty picker. Choosing a level replaces the saved puzzle. Tap **Cancel**
to keep playing the current puzzle.

## Solitaire on the EEGOREAD A4 simulator

In portrait orientation, open **Games → Solitaire**. Click a face-up card
to select it and the cards below it. Click the same card to cancel, or click
another column to move the selection. An invalid move keeps the selection.
Move a single exposed card to its matching foundation by clicking the suit
at the top. You can also move a foundation card back to a column.

Click the face-down stock at the top left to draw one card. The number at
the top right shows how many remain. Click the empty stock to recycle the
waste, then click again to draw.

**Undo** reverses the last successful action, including drawing, recycling
or turning up a card as part of a move. Up to eight actions are available.
Winning ends the round and disables Undo, including for the last move.
**New Deal → Confirm** starts a shuffled game and clears undo history.
**Cancel** or **Back** closes the prompt without changing the game.

The game saves after each move. **Back** leaves the board. Reopen Solitaire
to resume, including the score and undo history. If saving fails, Back retries
the save and asks before leaving without it. The two alternating files in
`/.crosspoint/` are named `solitaire-v1-a.bin` and `solitaire-v1-b.bin`.
If neither save can be read, back them up before confirming a replacement.
Replacing them also resets the high score.

Each card on a foundation is worth 10 points. Each revealed face-down card
is worth 5 points. Subtract one point per successful action, including draws
and recycling. The display stops at zero. Returning a card from a foundation
removes its 10 points. Undo restores the previous score.

When all seven columns have no face-down cards, **Auto Complete?** appears.
**Yes** plays the remaining cards to the foundations. Each move, draw and
recycle costs the same as in manual play. **No** or **Back** keeps you in
control. The prompt returns if you reopen an eligible game or undo the
last flip and reveal the card again. **High Score** tracks your best
completed game. **New Deal** starts a shuffled game after a win.

Solitaire uses **Settings → Display → Refresh Frequency** for e-ink cleanup.
The page count means screen updates in Solitaire, including the opening
board, selections and dialogs. The counter starts over on entering Solitaire.
The default is 15 updates. **Never** disables periodic cleanup. This setting
also controls book reading. No cleanup timer runs while the board is idle.
