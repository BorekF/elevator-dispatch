# Elevator dispatch

A simulator of a group of elevators in an office building, written in C++, plus a few
dispatching algorithms and a fair way to compare them.

When you call an elevator in a big building, you don't pick which one comes. A computer
does. I wanted to know how much that choice matters, so I built a small building, filled it
with simulated people and let different algorithms run the same day.

Short answer: a lot. With 12 people calling an elevator every minute, they wait 62 s on
average with the simplest algorithm and 15 s with the best one I have so far. 

## Results

Setup: 10 floors, 2 elevators, 6 people can fit in the elevator, 1.5 seconds elevator moves one floor up/down, doors open for 5 s.
People show up at random (Poisson arrivals), on a random floor, going to a random floor.
Each simulated day is 3 hours long, and every point on the charts is an average of 30 days.

### How long people wait

Left: the average wait. Right: the wait that 95% of people don't exceed, so you can see the
unlucky ones too. The chart stops at 12 people per minute, because above that the simplest
algorithm can't keep up anymore (see the next chart). The shaded areas show the best and the
worst of the 30 days. From 2 people per minute up, ETA's worst day is better than Nearest's
best one, so the ranking isn't luck.

![Waiting time in normal traffic](docs/waiting.png)

### How much traffic the elevators can handle

Each line shows how many people per minute the elevators actually delivered, for a given
number of people arriving per minute. While a line stays on the gray diagonal, the elevators
keep up. Where it drops below, queues start growing and never shrink.

A colored dashed line ending in a hollow point means that on some of the 30 days the queue
got so long that it didn't empty even an hour after people stopped arriving. Those days have
no result, so the hollow point averages only the days that finished, and the reality is a
bit worse than it shows.

![How much traffic can 2 elevators handle](docs/capacity.png)

## The algorithms

- **Nearest:** sends the closest elevator and serves people in the order they called. Simple
  and fair, but the elevator drives past people on its way.
- **Collective:** same choice of elevator as Nearest, but the elevator picks people up on the
  way (keeps going in one direction while there are stops ahead, then turns around).
- **ETA:** for every new person, takes a copy of each elevator, simulates its movement until it would pick up our current request, and picks the elevator that would arrive first. Stops
  are ordered like in Collective, so the difference to Collective is purely the assignment.

## How the simulation works

- **Destination dispatch.** Like in many modern office towers, each person types their floor
  in the lobby and is told which elevator to take right away. The assignment is final.
- **The simulator owns the rules, the algorithm only decides.** Travel times, doors,
  capacity and who gets in are the same for everyone. An algorithm only answers two
  questions: "which elevator takes this person?" and "where should this elevator go next?".
  It gets a read-only view of the building and doesn't see future people.
- **Time jumps from event to event.** Each elevator commits to one floor ahead, so the loop
  always jumps straight to the next thing that happens: a person showing up, an elevator
  reaching a floor, or doors closing. Times are integer milliseconds, so runs are exactly
  reproducible.
- **A broken algorithm is a result, not a crash.** If someone never arrives, or the
  elevators keep moving without ever finishing, the run ends with a status (`STARVATION` or
  `TIME_LIMIT`) instead of producing nonsense numbers.

To keep the comparison fair, all people for a day are generated up front from a seed, so
every algorithm gets exactly the same people at the same times. Every run is saved to a CSV
file and the charts are drawn from it, so the data can be looked at in new ways without
running the simulation again.

## What's next

- Morning and evening rush traffic.
- Parking: where idle elevators should wait, depending on the time of day.
- A bigger building, e.g. 30 floors and 6 elevators.

## Running it

Requires CMake 3.20+ and a C++20 compiler. Charts need Python 3 with pandas and matplotlib.

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release

./build/release/scenarios    # hand-checked test scenarios
./build/release/simulate     # one day, all algorithms, results in the console
./build/release/compare      # every load x 30 days x every algorithm -> results/compare.csv

pip install pandas matplotlib
python3 scripts/plot_load_curve.py   # -> results/capacity.png, results/waiting.png
```

`compare` takes about two minutes, mostly because of ETA at very high traffic.
