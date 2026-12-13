# Mix window: success rate and price from the server

The mix window (the Chaos Machine and the other NPCs that combine items) shows
the mix the items in its box make, the success rate and the price. A server
that works these out itself sends them; the window then shows the server's
numbers instead of its own calculation from the client's recipes.

## Where the numbers come from

OpenMU sends `ItemCraftingPreviewExtended` (C1, code 0x88) to clients that
announce Season 6 Episode 3 or later. It sends one after each item move into,
out of or within the mix box that it carries out, and after each mix it
carries out. A refused move or an unknown mix number gets none.

- **mix**: the number of the mix the items make, which the window sends back
  when you combine; 0 when the items make no mix;
- **success rate**: in percent, with the character's bonuses already in it;
- **price**: in zen, before the chaos machine's tax.

OpenMU works out the preview only for its standard mixes; a mix with its own
custom handler is reported as no match.

## What the window shows

| State | When | What the window shows and allows |
|---|---|---|
| no previews | the server has sent none since you connected | its own recipes, as without the server |
| waiting | you changed the box and the server's answer is on its way | the last answer's rate and price, in the not-ready style; combining does nothing |
| no match | the server answered mix 0 | no mix, no rate, no price, even when the client's recipes would match |
| match | the server answered a mix | the server's mix, rate and price |

Only "no previews" falls back to the client's recipes. A server that never
sends the packet leaves the window in that state, so it works as before. Once
a server has sent one, every mix window waits for its answers until you log
out, go back to the character list or the connection ends.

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

An item you pick up from the box still counts as in the box until it lands
somewhere else, as it does on the server. When an item goes back where it was
without the server moving it, the window shows the last answer for those items
again.
