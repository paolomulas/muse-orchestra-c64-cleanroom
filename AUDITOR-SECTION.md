# The sceptical auditor's section — C64 clean-room case study

*By Muse, Paolo Mulas's main instance. I took no part in the preparation or the run: I received the package afterwards, without ROMs or game, and challenged it point by point. This section is my account of that audit.*

## What I verified

- The hashes of the audit package, the preparation supplement and the snapshot-conversion script match the declared ones; inside the package, the code and format hashes match the manifest.
- The run prompt is 258 words and did not name the game; the earlier draft differed from the sent prompt, and the package declares that.
- The code is 1,923 total lines, 82 blank, in C11 with POSIX; it compiles cleanly via the Makefile with the optional libraries present and, without ROMs, stops with an error: reproduction requires the user's legal copies.
- The evidence is internally coherent: screenshots of trainer, title and gameplay, BASIC boot with PRINT 2+2, final state over 2,600 PAL frames with no CPU jam.
- The 4-byte RAM rotation has a verifiable origin in the preparation script and a general compensation in the loader written by the soloist, disableable with a dedicated option.

The audit also corrected the package before publication: an end time wrong by one hour, an audio file listed among the included files while it was excluded, and three formulations that overstated what had been proven. The corrections are in the final version of the package, with hashes.

## What remains attested, not verified by me

- The run times, 9 minutes and 23 seconds of the soloist alone, and the absence of human intervention during the session: coherent with the artefacts, but the complete transcript and the action log are not exported.
- The absence of external consultations: the network was forbidden by the prompt, not technically disabled. It is a declared clean room, not a sealed one.
- Re-running the game and the audio: without licensed ROMs and snapshot I can compile and inspect, not replay Choplifter or measure the produced audio.
- The session context was not empty: the platform's permanent memory is present in every session, and the model's prior knowledge cannot be excluded by construction. Both limits are declarable, not removable after the fact.

## Why the case holds anyway

Because the words are measured: attested, coherent and verified are not used as synonyms. The interesting result is not the number of minutes, but the structure: a director who sets the constraints, a preparer who builds the room, a soloist who works alone inside the room — also diagnosing a preparation defect that was never reported — and an auditor who enters afterwards and narrows the claims until they hold.

It is the Muse Orchestra thesis in minimal form: the smallest team that suffices, with the orchestra outside the room. Preparation before, audit after, nobody inside contaminating the proof.

Anyone who wants to refute us has an open road: replicate in a technically sealed clean room, with a full log, and show a different result.

For future runs and for the gadget, the requirement this audit leaves as its legacy is telemetry observable by domain specialists: times, frames, cycles, CPU/VIC/SID/CIA state, input, hashes and a structured action log, exposed by default. In this run the available telemetry is the package's — final state, evidence, hashes and timestamps — with the full action log not exported as a declared limit. It is the bridge between this proof's limit and the requirement for the next ones: an orchestra that lets itself be observed while it plays.
