# Mix window: success rate and price from the server

The mix window (the Chaos Machine and the other NPCs that combine items) shows
the mix the items in its box make, the success rate and the price. A server
that works these out itself sends them; the window then shows the server's
numbers instead of its own calculation from the client's recipes.

## Where the numbers come from

OpenMU sends `ItemCraftingPreviewExtended` (C1, code 0x88) to clients that
announce Season 6 Episode 3 or later. It sends one after every item that moves
into, out of or within the mix box, and after every mix:

- **mix**: the number of the mix the items make, which the window sends back
  when you combine; 0 when the items make no mix;
- **success rate**: in percent, with the character's bonuses already in it;
- **price**: in zen, before the chaos machine's tax.

The window keeps one state per opening:

| State | When | What the window shows and allows |
|---|---|---|
| no answer yet | the window opened and the server sent nothing yet | its own recipes, as without the server |
| waiting | the box changed after an answer | no mix: no rate, no price, combining refused |
| no match | the server answered mix 0 | no mix, even when the client's recipes would match |
| match | the server answered a mix | the server's mix, rate and price |

Only "no answer yet" falls back to the client's recipes. A server that never
sends the packet leaves the window in that state, so it works as before.

With the server's numbers:

- the window adds no bonus of its own to the rate: the Crywolf bonus, which
  the window shows as a separate "+ n%", shows only with the client's own rate;
- the chaos machine's tax is added to the server's price, as it is to the
  client's own;
- the recipe name, description, required level and inventory room come from
  the client's recipe only when the client's recipes find the same mix number.
  Several of the server's mixes can share a number, so the client does not
  look a recipe up by the number alone; without a matching recipe the name
  stays empty and the server checks level and room when you combine.

## Answers and box changes

The packet has no revision number. The window takes an answer as the answer
for the box it shows when the answer arrives: the server sends it after the
move or mix result that changed the box, on the same ordered connection, so
the window has applied that change by then. It reads the box again just
before it applies the answer.

When the box changes after an answer, the window waits for the next one. When
the box returns to the items of the last answer, for example an item picked
up and put back where it was without a move reaching the server, that answer
applies again. An answer that arrives while no mix window is open is ignored,
and each opening starts without an answer.
