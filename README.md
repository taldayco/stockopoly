# stockopoly

Section 1: Game Rules.

Hello from Thomas
Hello from Aaron
Hello from Aldousari !
- Reference a standard monopoly boards for the board.
- Turns: roll two dice, move, collect 200$ when passing GO, etc. Look at the monopoly rulebook for how turns work if unsure.
- Debt: a player who can't pay sells shares or houses until covered, or goes bankrupt. We can say "liquidated" in our version to go along with the stock theme.
- Game end: This is up for discussion but there doesn't have to be a definite game end to start with. We can decide if its the first to 100k or last player standing type situation.

------------
Aaron Notes:
2:00om 11/30/26
I will most likely assume each space on the board has it's own "location," or ID. For example, GO! will be assigned 0,
the space after will be 1, after that will be 2, etc. This will make it very easy to have every space represented on a BST 
for lookup. For example, if I landed on, say, space 5, the program would search for 5, lookup the space on the BST, and find that
it's a property costing $200. It would then prompt if I want to buy it, and if not, it would be put up for auction.

As for stuff like landing on the community chest, we can make a static vector later and it could be just accessed
randomly for the deck shuffling, or something, we'll see when I get to it.

8:00pm 11/30/26
I realized I don't need a BST, since I'll be tracking the spaces and have all their data represented that way, so I can just have
a const vector or something, which makes it really easy.

I used the following references:
Chance/Community Chest-https://www.monopolyland.com/list-monopoly-chance-community-chest-cards/
Board image-https://www.worldofmonopoly.com/northamerica/usa/gamehistory/images/board-2024.jpg
Property card images-https://www.teacherspayteachers.com/Product/Monopoly-Property-Cards-Fully-Editable-10171084
------------------
Section 1 will need to communicate with section 2 for randomness, money, the market's status, portfolios, decks, etc.



Section 2: Stock Market and Cards.

- Money type, formatting, and the randomness.
- How the stock market starts each match and what the delta cards are in the deck.
- Player stock portfolios, should be the reference point for a players net worth.
- Two decks with the standard 16 chance and 16 community cards, plus anything else that might be fun to add. Drawing reshuffles the discards when empty. 

Section 3: Networking & server

- server messages, most likely JSON text, create or join a room, start, player action, leave, etc.

- Server itself should be a loop that reads message, and has a five character join code. The room should hold up to four seats with at least 2. Optional: Market open event should be implemented here. When a player lands on a specific "market open square" the market gui will open for all players and the market will tick ever 0.3 seconds for 30 seconds. 

- Per action: find the players seat, broadcast the snapshot and events to the room, or send a refusal to the sending player if their action is invalid, ie trying to buy stocks without the required funds.

- should handle connecting, create room or join room, start, send an action, and a check for new messages.

- Pick the networking library.

  Talks to seciton 1 on starting a game, applying an action, snapshots and events. Also from 2 for randomness, codes seeds, etc. Talks to section 4 for the session, loby state, and stream of events.

Section 4: Graphics and Interface:

- The gui, and assets, board background, tokens for character sprites, dice faces if we want to implement rolling dice as an animation, card backs (optional), house markers, fonts, logo, sounds.

this section will be larger than you might expect. It will accept a stream from section 3, and the snapshot from section 1, and the money/formatting from section 2.



An example of how the sections will communicate:

For buying a square, section 4 will show the pop-up buy menu, the player clicks buy, section 4 sends the action through section 3, and the server finds the player and asks section 1 to apply it to them. Section 1 checks the action, takes the money, records the new owner, and notes the event and reports a success. Seciton 3 broadcasts the new snapshot and events, section 4 redraws and logs the purchase. If Section 1 refused, Section 3 tells the player why.
