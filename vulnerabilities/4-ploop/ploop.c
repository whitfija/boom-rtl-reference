// PLoop (Predictive Loop) side-channel attack -- loop predictor, paired with TAGE.
//
// Target: the loop predictor's trip-count confidence counter. BOOM's loop
// predictor learns how many iterations a given loop-closing branch usually
// takes and predicts the branch NOT-taken (loop exit) on the Nth iteration
// once it is confident -- so a loop trained to one trip count, then probed
// at a DIFFERENT trip count, mispredicts its exit and pays a flush penalty.
// This is a different observable from BRAD (direction of a single branch
// outcome) and PINK (indirect-jump target): PLoop leaks a COUNT, via
// whether the predictor's confidence counter (built up over repeated
// matching iterations) correctly anticipates this run's trip count.
// Mechanism follows the description in Chavda, "Side-Channel Attacks in
// RISC-V BOOM Front-End," VT thesis, 2023, Ch.8 -- original implementation,
// not copied from the thesis's prototype figure.
//
// Threat model: same-privilege-level covert channel (victim and spy are two
// call sites in one U-mode binary) -- see PROJECT_NOTES.md S4.4 on the open
// question of attempting a true cross-privilege split instead.
//
// TRIP-COUNT CONFOUND AND ITS FIX (see PROJECT_NOTES.md S4.2 for the full
// story): an earlier draft had the spy re-run shared_loop() at whatever
// trip count was being tested that round, so a "mismatch" round did
// genuinely different amounts of loop-body work than a "match" round --
// exactly the kind of confound that hit PINK's first draft (there, dead
// basic-block layout; here, raw iteration count), and for the same reason:
// raw cycle totals mixing real extra work with the misprediction penalty
// make the two effects impossible to tell apart. THE FIX APPLIED BELOW:
// the spy ALWAYS probes at the same fixed trip count (TRAIN_TRIP_COUNT) --
// only the VICTIM's trained trip count varies between TRAIN_TRIP_COUNT
// (match case) and GUESS_TRIP_COUNT (mismatch case). This keeps the spy's
// actual loop-body work constant every round, so the only round-to-round
// variable left is the predictor's internal state -- the timing gap is
// then directly comparable (raw cycles, no per-iteration normalization
// needed) to BRAD/PINK's numbers, the same way pink.c's result is reported.
//
// Config: this file targets the loop predictor paired with TAGE -- run
// against plain SmallBoomV3Config (default chain, includes TAGE+loop) AND
// against SmallBoomV3LoopOnlyConfig (BIM+BTB+loop, no TAGE) to test whether
// PLoop's root cause is the loop predictor itself or depends on TAGE's
// machinery (see PROJECT_NOTES.md S5.1, "PLoop verification": loop.scala
// only reads the generic BranchPredictorBank interface, so this chain is
// valid and both configs are expected to SUCCEED).
//
// Build:
//   riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf \
//     -march=rv64imafd -mabi=lp64d -mcmodel=medany \
//     -specs=htif_nano.specs \
//     -static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit \
//     ploop.c ~/chipyard/tests/atexit-workaround.c -o ploop.riscv
//
// Run:
//   cd ~/chipyard/sims/verilator
//   make CONFIG=SmallBoomV3Config         run-binary BINARY=/path/to/ploop.riscv   # expect: SUCCEEDS
//   make CONFIG=SmallBoomV3LoopOnlyConfig run-binary BINARY=/path/to/ploop.riscv   # expect: SUCCEEDS
//
// NOTE (per PROJECT_NOTES.md S4.3): Chavda reports PLoop is NOT reliable on
// Verilator (timing inaccuracy in the simulator) -- treat a Verilator-only
// run as a correctness sanity check, not a trustworthy final result. FPGA is
// the path Chavda used for a trustworthy number; caveat this in the report
// if FPGA access isn't available.
//
// OPEN QUESTION (per PROJECT_NOTES.md S7, not yet known): once this fix is
// run for the first time, does the gap actually appear? This is the next
// thing to find out -- treat the result as unconfirmed until an actual run
// log exists.

#include <stdint.h>
#include <stdio.h>

#define ATTACK_ROUNDS       1000   // total rounds; split evenly between the two guesses
#define TRAIN_ROUNDS        7      // consecutive matching training rounds needed to
                                   // saturate the loop predictor's confidence counter --
                                   // see PROJECT_NOTES.md S2 table ("~7 matching rounds").
#define TRAIN_TRIP_COUNT   10      // the trip count the spy ALWAYS probes at (fixed,
                                   // so the spy's real work never changes round to round).
#define GUESS_TRIP_COUNT    6      // the trip count used to train the victim toward a
                                   // MISMATCH against TRAIN_TRIP_COUNT.

// Control experiment: which round parity counts as "match". Default 1 is the
// original behaviour; build with -DMATCH_PARITY=0 to swap the order.
#ifndef MATCH_PARITY
#define MATCH_PARITY        1
#endif

static volatile uint32_t sink;

static inline uint64_t rdcycle(void) {
    uint64_t c;
    asm volatile ("rdcycle %0" : "=r"(c));
    return c;
}

// THE SHARED LOOP SITE.
// Both victim and spy call this function with a trip count; the single
// static loop-closing conditional branch inside is the one loop-predictor
// entry both parties contend over. The loop body does fixed, trivial work
// per iteration -- the trip count itself is the only thing that varies,
// and that variation is exactly what the predictor is trying to anticipate.
// Mark noinline so the compiler can't give victim and spy separate copies
// of the loop (which would defeat the whole collision -- same risk flagged
// for PINK's indir_jump and BRAD's shared_branch).
__attribute__((noinline))
static void shared_loop(int trip_count) {
    for (int i = 0; i < trip_count; i++) {
        sink += 1;
    }
}

// Victim: repeatedly runs the loop at `target_trip` iterations.
// TRAIN_ROUNDS consecutive matching rounds are needed to build the loop
// predictor's confidence counter up to a stable, confident state before the
// probe -- analogous to BRAD's saturating-counter warmup, but here the
// thing being learned is a trip COUNT rather than a taken/not-taken bit.
static inline void victim_train(int target_trip) {
    for (int r = 0; r < TRAIN_ROUNDS; r++) {
        shared_loop(target_trip);
    }
}

// Spy: ALWAYS runs the loop at the SAME fixed trip count (TRAIN_TRIP_COUNT),
// timed with rdcycle() immediately before and after. This is the trip-count
// confound fix (see file header): holding the spy's real work constant
// means the only round-to-round variable left is whatever trip count the
// loop predictor currently expects based on what the victim just trained --
// if that matches TRAIN_TRIP_COUNT, the loop's exit is predicted correctly
// (fast); if the victim just trained toward GUESS_TRIP_COUNT instead, the
// predictor expects exit after 6 iterations and is wrong about this spy
// call's 10, paying a misprediction penalty (slow).
static inline uint64_t spy_probe(void) {
    uint64_t t0 = rdcycle();
    shared_loop(TRAIN_TRIP_COUNT);
    uint64_t t1 = rdcycle();
    return t1 - t0;
}

int main(void) {
    uint64_t match_total = 0, mismatch_total = 0;
    int match_count = 0, mismatch_count = 0;

    for (int round = 0; round < ATTACK_ROUNDS; round++) {

        // guess_is_correct selects, for THIS round, whether the victim
        // trains toward the trip count the spy will probe at (match) or a
        // different one (mismatch) -- this plays the same role as PINK's
        // and BRAD's alternating "guess" bit, except here it's encoded as
        // which trip count the victim trains toward, not a guess the spy
        // makes, because the spy's probe trip count never changes (that's
        // the whole point of the fix).
        int guess_is_correct = (round % 2 == MATCH_PARITY);
        int trained_trip = guess_is_correct ? TRAIN_TRIP_COUNT : GUESS_TRIP_COUNT;

        // --- Stage 1: victim saturates the shared loop-predictor entry
        // toward trained_trip (TRAIN_ROUNDS consecutive matching calls).
        victim_train(trained_trip);

        // --- Stage 2: spy probes at the fixed TRAIN_TRIP_COUNT, timed.
        // Same total iterations every round -- only the predictor's
        // internal state differs between match and mismatch rounds.
        uint64_t t = spy_probe();

        // We know guess_is_correct here only to LABEL the result for
        // validation; a real attacker wouldn't know the victim's actual
        // trip count and would instead compare the aggregate timing across
        // many "trained toward TRAIN_TRIP_COUNT" rounds vs. many "trained
        // toward GUESS_TRIP_COUNT" rounds to see which leaves the predictor
        // confident about this spy's probe.
        if (guess_is_correct) {
            match_total += t; match_count++;
        } else {
            mismatch_total += t; mismatch_count++;
        }
    }

    printf("MATCH_PARITY = %d\n", MATCH_PARITY);
    printf("TRAIN_TRIP_COUNT = %d, GUESS_TRIP_COUNT = %d\n", TRAIN_TRIP_COUNT, GUESS_TRIP_COUNT);
    printf("victim trained MATCHING trip:    n=%d avg=%lu cycles  (expect: fast / predicted)\n",
           match_count, match_count ? (unsigned long)(match_total / match_count) : 0);
    printf("victim trained MISMATCHED trip:  n=%d avg=%lu cycles  (expect: slow / mispredicted)\n",
           mismatch_count, mismatch_count ? (unsigned long)(mismatch_total / mismatch_count) : 0);
    printf("sink (ignore, prevents dead-code elim): %u\n", sink);

    return 0;
}
