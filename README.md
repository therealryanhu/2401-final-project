# Final Project: Simulating the Hunt

TODO: Ryan Hu 101370711

Partner: Justin Young Pow - 101388069, Collaborating Partner (Worked on it together).

Justin: Wrote ghost.c, room.c, the helper hunter function in main.c and a lot of the main loop in main.c.
Added extra definitions and declarations in defs.h.

Ryan: Wrote trail.c, hunter.c, part of main.c, building.c
Added extra definitions and declarations in defs.h.

This program simulates a ghost hunt where a set number of hunters explore a building where one ghost 
spawns randomly in one of it's rooms, with the goal of the hunters being to find evidence to identify the real ghost.
The program features randomized ghost and hunter movement, as well as randomized ghost types, and evidence plants, etc.

## Building and Running

TODO: The commands that build, run, test, and clean up the program, and what you should expect to see.
Build: `make`
Run: `./hunt <building.bldg> <crew.crew> [--threaded] [--seed N] [--tick USEC] [--fear N] [--watch]`
Test: `./tester <building.bldg> [--threaded]` or `./test_bldg <building.bldg>`
Clean: `make clean`

## Design

TODO: Anything a reader wouldn't guess from the specification: what each of your files holds, and any
choices that change how the drill plays out. If you hard-coded the building, say so here.

## Questions

1. About how long did the project take you (in hours)?
   Together, it took us around 20 hours each to finish this project.

2. What did you find most difficult, frustrating, or confusing?
   I found the room searching to be the most confusing to write. - Justin
   I found the hunter functionality to be the most difficult by far since it has many interconnected parts. - Ryan

3. What did you find most interesting?
   I found making the ghost_turn function to be the most interesting as I got to configure the weight of each potential action the ghost could take. - Justin
   I found `hunter_turn` to be the most interesting. - Ryan

## Design Questions

Pick at least three of the open questions from the specification, or of your own. For each one, copy the
question, then answer it in a few sentences: what you chose, and why.

1. How likely is each of the ghost’s actions? How does it choose which evidence to leave, and where to move?
   For the ghost's actions, there is a 10% chance that the ghost will stay idle, a 35% chance that the ghost will
   drop evidence, and a 55% chance that the ghost will move. I represented these by using a if/else if/else statement where
   if the random number generated from 0 to 100 is bigger than or equal to 90, the ghost will stay idle, then repeated this 
   logic for the other two options. To choose which evidence to leave, a random index is rolled again and is turned into a bit
   and then is compared to a potential bit of evidence of that type of ghost. To move, its another random spin of numbers 
   that ranges from 0 to the amount of connections from the room that the ghost is currently in. From there, its just a matter 
   of switching around pointers. I chose to answer this question because it seemed like a question I believed I could answer well.

2. How large is the turn budget (e.g., 200 turns)? Most runs should end some other way before it runs out.
   The turn budget is 200 turns. I made the turn budget pretty high because I (Justin) wanted to have variation in succesful runs and failed runs for the program. I tested different turn budgets until I found a perfect one. I chose to answer this question because it was important to the outcome of the program.

3. Which device does a hunter take, and what does it do when the one it wants isn’t free?
   The hunter takes the first available device of a random type of device. When it picks a device type that does not have an available item, it picks a random device type again and sees if there are any available. A possible analogy is that all the devices are sorted in boxes; the hunter picks a random box, opens it and takes a device if possible. Otherwise, it picks a different random box.

## Bonus Tasks

I provided fuller documentation in every file. - Justin

## Credits

None.

## Certification

I/we did not use AI to generate any of the code for this project, and did not give any part of the
specification or provided code to an AI system or post it online (yes/no): yes
